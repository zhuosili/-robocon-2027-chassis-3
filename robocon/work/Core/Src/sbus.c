#include "sbus.h"
#include "main.h"

#include <stddef.h>

#define SBUS_FRAME_SIZE 25U
#define SBUS_START_BYTE 0x0FU
#define SBUS_CHANNEL_2_INDEX 1U
#define SBUS_LOST_FRAME_MASK 0x04U
#define SBUS_FAILSAFE_MASK 0x08U
#define SBUS_FRAME_TIMEOUT_MS 100U
#define SBUS_INTERBYTE_TIMEOUT_MS 5U

static UART_HandleTypeDef *sbus_uart;
static uint8_t sbus_rx_byte;
static uint8_t sbus_frame[SBUS_FRAME_SIZE];
static uint8_t sbus_frame_length;
static uint32_t sbus_last_byte_tick;
static volatile uint16_t sbus_channel2;
static volatile uint32_t sbus_last_valid_tick;
static volatile uint32_t sbus_frame_sequence;
static volatile uint8_t sbus_frame_valid;

/* S.BUS 通道按 11 位连续打包；channel 从 0 开始编号。 */
static uint16_t SBUS_DecodeChannel(const uint8_t *frame, uint8_t channel)
{
  const uint8_t bit_offset = (uint8_t)(channel * 11U);
  const uint8_t byte_offset = (uint8_t)(1U + bit_offset / 8U);
  const uint8_t bit_shift = (uint8_t)(bit_offset % 8U);
  const uint32_t packed = (uint32_t)frame[byte_offset] |
                          ((uint32_t)frame[byte_offset + 1U] << 8U) |
                          ((uint32_t)frame[byte_offset + 2U] << 16U);

  return (uint16_t)((packed >> bit_shift) & 0x07FFU);
}

static uint8_t SBUS_HasValidFooter(const uint8_t *frame)
{
  const uint8_t footer = frame[SBUS_FRAME_SIZE - 1U];

  return (uint8_t)((footer == 0x00U) || ((footer & 0xCFU) == 0x04U));
}

static void SBUS_ProcessFrame(const uint8_t *frame, uint32_t now)
{
  const uint8_t flags = frame[23U];
  ++sbus_frame_sequence;

  if ((flags & (SBUS_LOST_FRAME_MASK | SBUS_FAILSAFE_MASK)) != 0U)
  {
    sbus_frame_valid = 0U;
    return;
  }

  sbus_channel2 = SBUS_DecodeChannel(frame, SBUS_CHANNEL_2_INDEX);
  sbus_last_valid_tick = now;
  sbus_frame_valid = 1U;
}

static void SBUS_ResyncFrame(void)
{
  uint8_t offset;

  for (offset = 1U; offset < SBUS_FRAME_SIZE; ++offset)
  {
    if (sbus_frame[offset] == SBUS_START_BYTE)
    {
      uint8_t remaining = (uint8_t)(SBUS_FRAME_SIZE - offset);
      uint8_t index;
      for (index = 0U; index < remaining; ++index)
      {
        sbus_frame[index] = sbus_frame[offset + index];
      }
      sbus_frame_length = remaining;
      return;
    }
  }

  sbus_frame_length = 0U;
}

static void SBUS_ConsumeByte(uint8_t byte, uint32_t now)
{
  if ((sbus_frame_length != 0U) &&
      ((uint32_t)(now - sbus_last_byte_tick) > SBUS_INTERBYTE_TIMEOUT_MS))
  {
    sbus_frame_length = 0U;
  }
  sbus_last_byte_tick = now;

  if (sbus_frame_length == 0U)
  {
    if (byte == SBUS_START_BYTE)
    {
      sbus_frame[0] = byte;
      sbus_frame_length = 1U;
    }
    return;
  }

  sbus_frame[sbus_frame_length] = byte;
  ++sbus_frame_length;
  if (sbus_frame_length < SBUS_FRAME_SIZE)
  {
    return;
  }

  if ((sbus_frame[0] == SBUS_START_BYTE) &&
      (SBUS_HasValidFooter(sbus_frame) != 0U))
  {
    SBUS_ProcessFrame(sbus_frame, now);
    sbus_frame_length = 0U;
  }
  else
  {
    sbus_frame_valid = 0U;
    ++sbus_frame_sequence;
    SBUS_ResyncFrame();
  }
}

void SBUS_Init(UART_HandleTypeDef *huart)
{
  if (huart == NULL)
  {
    Error_Handler();
    return;
  }

  sbus_uart = huart;
  sbus_channel2 = 0U;
  sbus_frame_length = 0U;
  sbus_frame_valid = 0U;
  sbus_frame_sequence = 0U;
  sbus_last_valid_tick = 0U;

  if (HAL_UART_Receive_IT(sbus_uart, &sbus_rx_byte, 1U) != HAL_OK)
  {
    Error_Handler();
  }
}

SBUS_State SBUS_GetState(void)
{
  SBUS_State state;
  const uint32_t interrupt_mask = __get_PRIMASK();
  __disable_irq();
  const uint32_t now = HAL_GetTick();

  state.channel2 = sbus_channel2;
  state.sequence = sbus_frame_sequence;
  state.valid = (uint8_t)(sbus_frame_valid != 0U &&
                          (uint32_t)(now - sbus_last_valid_tick) <
                              SBUS_FRAME_TIMEOUT_MS);

  __set_PRIMASK(interrupt_mask);
  return state;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart != sbus_uart)
  {
    return;
  }

  SBUS_ConsumeByte(sbus_rx_byte, HAL_GetTick());
  if (HAL_UART_Receive_IT(sbus_uart, &sbus_rx_byte, 1U) != HAL_OK)
  {
    sbus_frame_valid = 0U;
    Error_Handler();
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart != sbus_uart)
  {
    return;
  }

  sbus_frame_valid = 0U;
  sbus_frame_length = 0U;
  ++sbus_frame_sequence;
  if (huart->RxState == HAL_UART_STATE_READY)
  {
    __HAL_UART_CLEAR_OREFLAG(huart);
    if (HAL_UART_Receive_IT(sbus_uart, &sbus_rx_byte, 1U) != HAL_OK)
    {
      Error_Handler();
    }
  }
}
