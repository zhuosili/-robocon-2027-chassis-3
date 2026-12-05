#include "ps2.h"
#include "main.h"

#define PS2_POLL_MS          10U
#define PS2_RETRY_CONFIG_MS  250U
#define PS2_HALF_CLOCK_US    5U
#define PS2_BYTE_GAP_US      20U
#define PS2_ANALOG_MODE      0x73U
#define PS2_DATA_HEADER      0x5AU

static const uint8_t poll_command[] = {0x01, 0x42, 0, 0, 0, 0, 0, 0, 0};
static const uint8_t enter_config[] = {0x01, 0x43, 0, 0x01, 0};
static const uint8_t set_analog[] = {0x01, 0x44, 0, 0x01, 0x03, 0, 0, 0, 0};
static const uint8_t exit_config[] = {0x01, 0x43, 0, 0, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A};

typedef enum
{
  POLL_PAD,
  ENTER_CONFIG,
  SET_ANALOG,
  EXIT_CONFIG
} PS2_Operation;

/* Keil Watch snapshot. Only the main loop writes it. */
static volatile PS2_State ps2_watch;
static PS2_Operation operation;
static uint32_t cycles_per_us;
static uint32_t last_transaction_ms;
static uint32_t last_config_ms;

static void PS2_WaitUs(uint32_t us)
{
  const uint32_t start = DWT->CYCCNT;
  while ((uint32_t)(DWT->CYCCNT - start) < us * cycles_per_us)
  {
  }
}

static void PS2_Transfer(const uint8_t *command, uint8_t *reply, uint32_t length)
{
  HAL_GPIO_WritePin(PS2_ATT_GPIO_Port, PS2_ATT_Pin, GPIO_PIN_RESET);
  PS2_WaitUs(PS2_HALF_CLOCK_US);

  for (uint32_t i = 0; i < length; ++i)
  {
    uint8_t received = 0U;
    for (uint8_t mask = 1U; mask != 0U; mask <<= 1U)
    {
      HAL_GPIO_WritePin(PS2_CMD_GPIO_Port, PS2_CMD_Pin,
                        (command[i] & mask) != 0U ? GPIO_PIN_SET : GPIO_PIN_RESET);
      HAL_GPIO_WritePin(PS2_CLK_GPIO_Port, PS2_CLK_Pin, GPIO_PIN_RESET);
      PS2_WaitUs(PS2_HALF_CLOCK_US);
      if (HAL_GPIO_ReadPin(PS2_DAT_GPIO_Port, PS2_DAT_Pin) == GPIO_PIN_SET)
      {
        received |= mask;
      }
      HAL_GPIO_WritePin(PS2_CLK_GPIO_Port, PS2_CLK_Pin, GPIO_PIN_SET);
      PS2_WaitUs(PS2_HALF_CLOCK_US);
    }
    if (reply != 0)
    {
      reply[i] = received;
    }
    if (i + 1U < length)
    {
      PS2_WaitUs(PS2_BYTE_GAP_US);
    }
  }

  HAL_GPIO_WritePin(PS2_ATT_GPIO_Port, PS2_ATT_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(PS2_CMD_GPIO_Port, PS2_CMD_Pin, GPIO_PIN_SET);
}

void PS2_Init(uint32_t now)
{
  ps2_watch = (PS2_State){.status = PS2_WAITING, .lx = 128U, .ly = 128U,
                          .rx = 128U, .ry = 128U};
  operation = POLL_PAD;
  last_transaction_ms = now - PS2_POLL_MS;
  last_config_ms = now - PS2_RETRY_CONFIG_MS;

  /* Use the Cortex-M3 cycle counter so the motor timers stay dedicated to PWM. */
  cycles_per_us = HAL_RCC_GetHCLKFreq() / 1000000U;
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  const uint32_t start = DWT->CYCCNT;
  __NOP();
  if ((cycles_per_us == 0U) || (DWT->CYCCNT == start))
  {
    ps2_watch.status = PS2_TIMING_UNAVAILABLE;
  }
}

PS2_Event PS2_Poll(uint32_t now)
{
  if ((ps2_watch.status == PS2_TIMING_UNAVAILABLE) ||
      ((uint32_t)(now - last_transaction_ms) < PS2_POLL_MS))
  {
    return PS2_NO_UPDATE;
  }
  last_transaction_ms = now;

  switch (operation)
  {
    case ENTER_CONFIG:
      PS2_Transfer(enter_config, 0, sizeof enter_config);
      operation = SET_ANALOG;
      return PS2_NO_UPDATE;
    case SET_ANALOG:
      PS2_Transfer(set_analog, 0, sizeof set_analog);
      operation = EXIT_CONFIG;
      return PS2_NO_UPDATE;
    case EXIT_CONFIG:
      PS2_Transfer(exit_config, 0, sizeof exit_config);
      operation = POLL_PAD;
      return PS2_NO_UPDATE;
    default:
      break;
  }

  uint8_t reply[sizeof poll_command];
  PS2_Transfer(poll_command, reply, sizeof reply);

  PS2_State sample = {.last_valid_ms = ps2_watch.last_valid_ms, .lx = 128U,
                      .ly = 128U, .rx = 128U, .ry = 128U,
                      .mode = reply[1], .header = reply[2]};
  if ((sample.mode == 0xFFU) && (sample.header == 0xFFU))
  {
    sample.status = PS2_NO_REPLY;
  }
  else if (sample.header != PS2_DATA_HEADER)
  {
    sample.status = PS2_BAD_HEADER;
  }
  else if (sample.mode != PS2_ANALOG_MODE)
  {
    sample.status = PS2_BAD_MODE;
    if ((uint32_t)(now - last_config_ms) >= PS2_RETRY_CONFIG_MS)
    {
      last_config_ms = now;
      operation = ENTER_CONFIG;
    }
  }
  else if ((reply[3] & reply[4] & reply[5] & reply[6] & reply[7] & reply[8]) == 0xFFU)
  {
    /* DAT pulled high throughout the payload can indicate an incomplete reply. */
    sample.status = PS2_BAD_PAYLOAD;
  }
  else
  {
    sample.status = PS2_VALID;
    sample.last_valid_ms = now;
    sample.buttons = (uint16_t)~((uint16_t)reply[3] | ((uint16_t)reply[4] << 8U));
    sample.rx = reply[5];
    sample.ry = reply[6];
    sample.lx = reply[7];
    sample.ly = reply[8];
  }

  ps2_watch = sample;
  return sample.status == PS2_VALID ? PS2_VALID_FRAME : PS2_INVALID_FRAME;
}

PS2_State PS2_GetState(void)
{
  return ps2_watch;
}
