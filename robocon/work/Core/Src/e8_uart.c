#include "e8_uart.h"
#include "e8_log.h"
#include "usart.h"

#include <string.h>

#define RX_QUEUE_SIZE 8U
#define TX_QUEUE_SIZE 4U
#define RX_POLL_BUDGET 4U
#define TX_POLL_BUDGET 2U

typedef struct
{
  char text[E8_LINE_SIZE];
  uint32_t time_ms;
} RxLine;

typedef struct
{
  char text[E8_LINE_SIZE];
  uint16_t length;
  bool is_done;
} TxLine;

static RxLine rx_queue[RX_QUEUE_SIZE];
static TxLine tx_queue[TX_QUEUE_SIZE];
static volatile uint8_t rx_head, rx_tail, tx_head, tx_tail;
static uint8_t rx_byte, rx_length;
static char rx_text[E8_LINE_SIZE];
static volatile bool tx_active, done_ready;
static volatile uint32_t done_at_ms;
/* Counts discarded UART lines and hardware receive errors for Keil Watch. */
static volatile uint32_t rx_errors;

static uint32_t LockIrq(void)
{
  const uint32_t saved = __get_PRIMASK();
  __disable_irq();
  return saved;
}

static void UnlockIrq(uint32_t saved)
{
  __set_PRIMASK(saved);
}

static void ArmReceive(void)
{
  if (huart2.RxState == HAL_UART_STATE_READY)
  {
    (void)HAL_UART_Receive_IT(&huart2, &rx_byte, 1U);
  }
}

void E8Uart_Init(uint32_t now)
{
  E8Log_Init(now);
  ArmReceive();
}

/* Called with the USART interrupt excluded, or from that interrupt. */
static void KickTransmit(void)
{
  if (!tx_active && tx_head != tx_tail && rx_head == rx_tail)
  {
    const TxLine *line = &tx_queue[tx_tail % TX_QUEUE_SIZE];
    tx_active = HAL_UART_Transmit_IT(&huart2, (const uint8_t *)line->text, line->length) == HAL_OK;
  }
}

static bool TxEmpty(void)
{
  return tx_head == tx_tail;
}

static bool TxHasRoom(void)
{
  return (uint8_t)(tx_head - tx_tail) < TX_QUEUE_SIZE;
}

static void QueueTransmit(const char *text, bool is_done, bool status_only)
{
  TxLine *slot = &tx_queue[tx_head % TX_QUEUE_SIZE];
  slot->length = (uint16_t)strlen(text);
  slot->is_done = is_done;
  memcpy(slot->text, text, slot->length);

  const uint32_t saved = LockIrq();
  if (!status_only || (TxEmpty() && rx_head == rx_tail))
  {
    ++tx_head;
    KickTransmit();
  }
  UnlockIrq(saved);
}

static void DiscardQueuedTransmit(void)
{
  if (E8Log_TakeDiscardTx())
  {
    const uint32_t saved = LockIrq();
    if (tx_active)
    {
      /* Finish the current whole line. Ignore its completion for the abandoned round. */
      tx_queue[tx_tail % TX_QUEUE_SIZE].is_done = false;
      tx_head = (uint8_t)(tx_tail + 1U);
    }
    else
    {
      tx_head = tx_tail;
    }
    done_ready = false;
    UnlockIrq(saved);
  }
}

static void HandleSentDone(void)
{
  const uint32_t saved = LockIrq();
  const bool ready = done_ready;
  const uint32_t sent = done_at_ms;
  done_ready = false;
  UnlockIrq(saved);
  if (ready)
  {
    E8Log_DoneSent(sent);
  }
}

void E8Uart_Poll(void)
{
  const uint32_t saved = LockIrq();
  ArmReceive();
  KickTransmit();
  UnlockIrq(saved);

  HandleSentDone();
  for (unsigned i = 0U; i < RX_POLL_BUDGET && rx_tail != rx_head; ++i)
  {
    __DMB();
    const RxLine *line = &rx_queue[rx_tail % RX_QUEUE_SIZE];
    HandleSentDone();
    E8Log_Tick(line->time_ms);
    DiscardQueuedTransmit();
    E8Log_Receive(line->text, line->time_ms);
    __DMB();
    ++rx_tail;
    DiscardQueuedTransmit();
  }

  HandleSentDone();
  const uint32_t now = HAL_GetTick();
  /* If more lines are queued, evaluate deadlines in receive order next poll. */
  if (rx_tail == rx_head)
  {
    E8Log_Tick(now);
    DiscardQueuedTransmit();
  }

  char text[E8_LINE_SIZE];
  for (unsigned i = 0U; i < TX_POLL_BUDGET && TxHasRoom(); ++i)
  {
    bool is_done;
    if (!E8Log_NextRecord(text, &is_done))
    {
      break;
    }
    QueueTransmit(text, is_done, false);
  }
  if (E8Log_NextStatus(now, TxEmpty() && rx_tail == rx_head, text))
  {
    QueueTransmit(text, false, true);
  }
}

static void ReceiveByte(uint8_t byte)
{
  if (byte == '$')
  {
    rx_text[0] = '$';
    rx_length = 1U;
    return;
  }
  if (rx_length == 0U)
  {
    return;
  }

  if (byte == '\r' || byte == '\n')
  {
    if ((uint8_t)(rx_head - rx_tail) < RX_QUEUE_SIZE)
    {
      RxLine *slot = &rx_queue[rx_head % RX_QUEUE_SIZE];
      slot->time_ms = HAL_GetTick();
      memcpy(slot->text, rx_text, rx_length);
      slot->text[rx_length] = '\0';
      __DMB();
      ++rx_head;
    }
    else
    {
      ++rx_errors;
    }
    rx_length = 0U;
  }
  else if (rx_length < E8_LINE_SIZE - 1U && byte >= 0x20U && byte <= 0x7EU)
  {
    rx_text[rx_length++] = (char)byte;
  }
  else
  {
    ++rx_errors;
    rx_length = 0U;
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
  if (uart == &huart2 && uart->ErrorCode == HAL_UART_ERROR_NONE)
  {
    ReceiveByte(rx_byte);
    ArmReceive();
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
  if (uart == &huart2)
  {
    ++rx_errors;
    rx_length = 0U;
    /* The next poll rearms RX if HAL ended it after an overrun. */
  }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *uart)
{
  if (uart == &huart2 && tx_active)
  {
    if (tx_queue[tx_tail % TX_QUEUE_SIZE].is_done)
    {
      done_at_ms = HAL_GetTick();
      done_ready = true;
    }
    ++tx_tail;
    tx_active = false;
    KickTransmit();
  }
}
