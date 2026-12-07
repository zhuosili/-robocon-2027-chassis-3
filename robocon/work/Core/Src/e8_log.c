#include "e8_log.h"

#include <stdio.h>
#include <string.h>

#define LOG_CAPACITY       800U
#define EARLY_BATCH_COUNT  700U
#define LINK_TIMEOUT_MS    300U
#define STARTUP_GRACE_MS   10000U
#define STATUS_PERIOD_MS   500U
#define ACK_TIMEOUT_MS     1000U
#define FINISH_LIMIT_MS    5000U
#define MAX_RETRIES        3U
#define BAD_CHECKSUM_FLAG  0x80U
#define BATCH_END_FLAG     0x80U
#define FIELD_MASK         0x7FU

typedef struct
{
  uint32_t ms;
  uint16_t seq;
  uint8_t cmd;
  uint8_t arg;
} LogRecord;

_Static_assert(sizeof(LogRecord) == 8U, "E8 record must use eight bytes");

typedef enum
{
  WAITING_FOR_N,
  RECORDING,
  SENDING_LOG,
  SENDING_DONE,
  WAITING_FOR_ACK,
  CONFIRMED,
  UNCONFIRMED
} RoundState;

typedef struct
{
  RoundState state;
  uint32_t total;
  uint32_t next_send;
  uint32_t closed_end;
  uint32_t batch_start;
  uint32_t batch_end;
  uint32_t finish_started_ms;
  uint32_t done_sent_ms;
  uint32_t saved_count;
  uint8_t retries;
  char last_cmd;
  bool batch_has_rows;
  bool batch_tail_due;
  bool discard_tx;
} Round;

typedef struct
{
  uint32_t last_cmd_ms;
  uint16_t good;
  uint16_t bad;
  uint16_t drop;
  uint16_t last_seq;
  uint16_t pending_gap;
  uint8_t following;
  bool have_seq;
} Link;

typedef struct
{
  uint16_t seq;
  char cmd;
  uint8_t arg;
  bool checksum_ok;
} Command;

static LogRecord records[LOG_CAPACITY];
static Round round;
static Link link;
static uint32_t boot_ms, last_status_ms, lost_records;
static uint16_t status_seq;
/* Keil Watch: frames without trustworthy fields are not written as REC rows. */
static volatile uint32_t malformed_frames;

static uint16_t Add16(uint16_t count, uint16_t amount)
{
  const uint32_t sum = (uint32_t)count + amount;
  return sum > UINT16_MAX ? UINT16_MAX : (uint16_t)sum;
}

static unsigned Xor(const char *begin, const char *end)
{
  unsigned result = 0U;
  for (const char *p = begin; p != end; ++p)
  {
    result ^= (uint8_t)*p;
  }
  return result;
}

static bool ReadNumber(const char **cursor, uint32_t limit, char end, uint32_t *out)
{
  const char *p = *cursor;
  if (*p < '0' || *p > '9')
  {
    return false;
  }

  uint32_t value = 0;
  while (*p >= '0' && *p <= '9')
  {
    const uint32_t digit = (uint32_t)(*p++ - '0');
    if (value > (limit - digit) / 10U)
    {
      return false;
    }
    value = value * 10U + digit;
  }
  if (*p != end)
  {
    return false;
  }
  *out = value;
  *cursor = p + 1;
  return true;
}

static int HexDigit(char c)
{
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static bool ParseCommand(const char *line, Command *frame)
{
  const char *p = line + 5;
  uint32_t seq, arg;
  if (!ReadNumber(&p, UINT16_MAX, ',', &seq))
  {
    return false;
  }

  const char cmd = *p++;
  if (!cmd || *p++ != ',' || !strchr("FLRSEN", cmd) ||
      !ReadNumber(&p, 100U, '*', &arg) ||
      ((cmd == 'S' || cmd == 'E' || cmd == 'N') && arg != 0U))
  {
    return false;
  }

  if (strlen(p) != 2U)
  {
    return false;
  }
  const int high = HexDigit(p[0]);
  const int low = HexDigit(p[1]);
  *frame = (Command){(uint16_t)seq, cmd, (uint8_t)arg,
                    high >= 0 && low >= 0 && (unsigned)(16 * high + low) == Xor(line + 1, p - 1)};
  return true;
}

static uint32_t OldestRecord(void)
{
  return round.total > LOG_CAPACITY ? round.total - LOG_CAPACITY : 0U;
}

static void CloseBatch(void)
{
  if (round.closed_end < round.total)
  {
    records[(round.total - 1U) % LOG_CAPACITY].arg |= BATCH_END_FLAG;
    round.closed_end = round.total;
  }
}

static void RecordCommand(const Command *cmd, uint32_t now)
{
  if (round.total == UINT32_MAX)
  {
    return;
  }
  LogRecord *entry = &records[round.total % LOG_CAPACITY];
  *entry = (LogRecord){now, cmd->seq,
    (uint8_t)((uint8_t)cmd->cmd | (cmd->checksum_ok ? 0U : BAD_CHECKSUM_FLAG)), cmd->arg};
  ++round.total;
  if (round.total - round.closed_end >= EARLY_BATCH_COUNT)
  {
    CloseBatch();
  }
}

static void StartRound(uint32_t now)
{
  if (round.state != CONFIRMED)
  {
    const uint32_t unconfirmed = round.total - round.saved_count;
    lost_records = unconfirmed > UINT32_MAX - lost_records ? UINT32_MAX : lost_records + unconfirmed;
  }
  round = (Round){.state = RECORDING, .discard_tx = true};
  link = (Link){0};
  last_status_ms = now;
}

/* A large sequence jump is tentative until five further unit steps establish a sender reset. */
static void ObserveSequence(uint16_t seq)
{
  if (link.have_seq)
  {
    const uint16_t distance = (uint16_t)(seq - link.last_seq);
    if (link.pending_gap != 0U)
    {
      if (distance == 1U)
      {
        if (++link.following == 5U)
        {
          link.pending_gap = 0U;
        }
        link.last_seq = seq;
        return;
      }
      link.drop = Add16(link.drop, link.pending_gap);
      link.pending_gap = 0U;
    }
    if (distance > 1000U)
    {
      link.pending_gap = (uint16_t)(distance - 1U);
      link.following = 0U;
    }
    else if (distance > 1U)
    {
      link.drop = Add16(link.drop, (uint16_t)(distance - 1U));
    }
  }
  link.have_seq = true;
  link.last_seq = seq;
}

static void AcceptCommand(const Command *cmd, uint32_t now)
{
  if (!cmd->checksum_ok)
  {
    link.bad = Add16(link.bad, 1U);
    if (round.state == RECORDING)
    {
      RecordCommand(cmd, now);
    }
    return;
  }

  if (cmd->cmd == 'N' ||
      ((round.state == CONFIRMED || round.state == UNCONFIRMED) &&
       strchr("FLR", cmd->cmd)))
  {
    StartRound(now);
  }

  link.good = Add16(link.good, 1U);
  link.last_cmd_ms = now;
  ObserveSequence(cmd->seq);
  if (round.state != RECORDING || cmd->cmd == 'N')
  {
    return;
  }

  if (round.last_cmd && round.last_cmd != cmd->cmd)
  {
    CloseBatch();
  }
  round.last_cmd = cmd->cmd;
  RecordCommand(cmd, now);
  if (cmd->cmd == 'E')
  {
    CloseBatch();
    round.finish_started_ms = now;
    round.state = SENDING_LOG;
  }
}

static void RetryOrFinish(uint32_t now)
{
  if (round.retries >= MAX_RETRIES || now - round.finish_started_ms >= FINISH_LIMIT_MS)
  {
    round.state = UNCONFIRMED;
    round.discard_tx = true;
    return;
  }

  ++round.retries;
  round.next_send = OldestRecord();
  round.batch_has_rows = false;
  round.batch_tail_due = false;
  round.state = SENDING_LOG;
}

static void AcceptAck(const char *p, uint32_t now)
{
  uint32_t got, total;
  if (!ReadNumber(&p, UINT32_MAX, ',', &got) || !ReadNumber(&p, UINT32_MAX, ',', &total) ||
      (strcmp(p, "ok") != 0 && strcmp(p, "bad") != 0))
  {
    ++malformed_frames;
    return;
  }
  if (round.state != WAITING_FOR_ACK || now - round.done_sent_ms >= ACK_TIMEOUT_MS ||
      now - round.finish_started_ms >= FINISH_LIMIT_MS || total != round.total || got > total)
  {
    return;
  }
  if (strcmp(p, "ok") == 0)
  {
    if (got == total)
    {
      round.state = CONFIRMED;
    }
    return;
  }

  round.saved_count = got;
  RetryOrFinish(now);
}

void E8Log_Init(uint32_t now)
{
  round = (Round){.state = WAITING_FOR_N};
  link = (Link){0};
  boot_ms = last_status_ms = now;
  lost_records = malformed_frames = status_seq = 0U;
}

void E8Log_Receive(const char *line, uint32_t received_ms)
{
  if (strncmp(line, "$RECACK,", 8U) == 0)
  {
    AcceptAck(line + 8, received_ms);
  }
  else if (strncmp(line, "$CMD,", 5U) == 0)
  {
    Command frame;
    if (ParseCommand(line, &frame))
    {
      AcceptCommand(&frame, received_ms);
    }
    else
    {
      ++malformed_frames;
    }
  }
}

void E8Log_Tick(uint32_t now)
{
  if ((round.state == SENDING_LOG || round.state == SENDING_DONE || round.state == WAITING_FOR_ACK) &&
      now - round.finish_started_ms >= FINISH_LIMIT_MS)
  {
    round.state = UNCONFIRMED;
    round.discard_tx = true;
  }
  else if (round.state == WAITING_FOR_ACK && (int32_t)(now - round.done_sent_ms) >= (int32_t)ACK_TIMEOUT_MS)
  {
    RetryOrFinish(now);
  }
}

void E8Log_DoneSent(uint32_t sent_ms)
{
  if (round.state == SENDING_DONE)
  {
    round.done_sent_ms = sent_ms;
    round.state = WAITING_FOR_ACK;
  }
}

bool E8Log_TakeDiscardTx(void)
{
  const bool discard = round.discard_tx;
  round.discard_tx = false;
  return discard;
}

static bool NextBatchTail(char line[E8_LINE_SIZE])
{
  (void)snprintf(line, E8_LINE_SIZE, "$RECBATCH,%lu,%lu,%lu\n",
                 (unsigned long)round.batch_start, (unsigned long)round.batch_end,
                 (unsigned long)(round.batch_end - round.batch_start + 1U));
  round.batch_has_rows = false;
  round.batch_tail_due = false;
  return true;
}

bool E8Log_NextRecord(char line[E8_LINE_SIZE], bool *is_done)
{
  *is_done = false;
  if (round.state != RECORDING && round.state != SENDING_LOG)
  {
    return false;
  }

  if (round.batch_tail_due || (round.batch_has_rows && round.next_send < OldestRecord()))
  {
    return NextBatchTail(line);
  }
  if (round.next_send < OldestRecord())
  {
    round.next_send = OldestRecord();
  }
  if (round.next_send < round.closed_end)
  {
    const uint32_t index = round.next_send++;
    const LogRecord *record = &records[index % LOG_CAPACITY];
    (void)snprintf(line, E8_LINE_SIZE, "$REC,%lu,%u,%c,%u,%lu,%s\n",
        (unsigned long)index, (unsigned)record->seq, (char)(record->cmd & FIELD_MASK),
        (unsigned)(record->arg & FIELD_MASK), (unsigned long)record->ms,
        (record->cmd & BAD_CHECKSUM_FLAG) ? "bad" : "ok");
    if (!round.batch_has_rows)
    {
      round.batch_start = index;
      round.batch_has_rows = true;
    }
    round.batch_end = index;
    round.batch_tail_due = (record->arg & BATCH_END_FLAG) != 0U;
    return true;
  }
  if (round.state == SENDING_LOG)
  {
    (void)snprintf(line, E8_LINE_SIZE, "$RECDONE,%lu\n", (unsigned long)round.total);
    round.state = SENDING_DONE;
    *is_done = true;
    return true;
  }
  return false;
}

bool E8Log_NextStatus(uint32_t now, bool tx_idle, char line[E8_LINE_SIZE])
{
  if ((round.state != WAITING_FOR_N && round.state != RECORDING) ||
      now - last_status_ms < STATUS_PERIOD_MS)
  {
    return false;
  }
  last_status_ms = now;
  if (!tx_idle)
  {
    return false;
  }

  const bool online = link.have_seq && now - link.last_cmd_ms < LINK_TIMEOUT_MS;
  const bool timeout = !online && now - boot_ms >= STARTUP_GRACE_MS;
  const int len = snprintf(line, E8_LINE_SIZE, "$STS,%u,%u,%u,%u,%u,%u,%lu",
      (unsigned)status_seq++, online ? 1U : 0U, timeout ? 1U : 0U,
      (unsigned)link.good, (unsigned)link.bad, (unsigned)link.drop, (unsigned long)lost_records);
  const unsigned checksum = Xor(line + 1, line + len);
  (void)snprintf(line + len, E8_LINE_SIZE - (unsigned)len, "*%02X\n", checksum);
  return true;
}
