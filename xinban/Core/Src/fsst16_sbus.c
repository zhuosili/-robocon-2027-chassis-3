#include "fsst16_sbus.h"
#include "chassis_config.h"
#include "usart.h"

#define SBUS_FRAME_SIZE 25U
#define SBUS_START_BYTE 0x0FU
#define SBUS_FLAGS_INDEX 23U
#define SBUS_END_INDEX 24U
#define SBUS_FRAME_LOST_MASK 0x04U
#define SBUS_FAILSAFE_MASK 0x08U
#define SBUS_RETRY_MS 10U

static uint8_t rx_byte;
static uint8_t frame[SBUS_FRAME_SIZE];
static uint8_t frame_index;
static volatile uint16_t latest_channel5;
static volatile uint32_t latest_frame_ms;
static volatile uint8_t frame_seen;
static volatile uint8_t frame_usable;
static volatile uint8_t rx_restart_pending;
static volatile uint32_t last_restart_attempt_ms;

static uint8_t valid_end_byte(uint8_t value)
{
    return (uint8_t)(value == 0U || (value & 0xCFU) == 0x04U);
}

static uint16_t decode_channel5(const uint8_t *sbus_frame)
{
    uint16_t value = 0U;
    uint32_t bit_index = 4U * 11U;
    uint32_t bit;

    for (bit = 0U; bit < 11U; ++bit) {
        uint32_t payload_bit = bit_index + bit;
        uint32_t byte_index = 1U + payload_bit / 8U;
        uint32_t bit_in_byte = payload_bit % 8U;
        if ((sbus_frame[byte_index] & (uint8_t)(1U << bit_in_byte)) != 0U) {
            value |= (uint16_t)(1U << bit);
        }
    }
    return value;
}

static uint8_t process_frame(void)
{
    uint8_t flags;

    if (frame[0] != SBUS_START_BYTE || !valid_end_byte(frame[SBUS_END_INDEX])) {
        return 0U;
    }

    flags = frame[SBUS_FLAGS_INDEX];
    latest_channel5 = decode_channel5(frame);
    latest_frame_ms = HAL_GetTick();
    frame_seen = 1U;
    frame_usable = (uint8_t)((flags & (SBUS_FRAME_LOST_MASK | SBUS_FAILSAFE_MASK)) == 0U);
    return 1U;
}

static void consume_byte(uint8_t value)
{
    uint8_t candidate;
    uint8_t remaining;
    uint8_t i;

    if (frame_index == 0U) {
        if (value == SBUS_START_BYTE) {
            frame[0] = value;
            frame_index = 1U;
        }
        return;
    }

    frame[frame_index++] = value;
    if (frame_index < SBUS_FRAME_SIZE) {
        return;
    }

    if (process_frame()) {
        frame_index = 0U;
        return;
    }

    candidate = 0U;
    for (i = 1U; i < SBUS_FRAME_SIZE; ++i) {
        if (frame[i] == SBUS_START_BYTE) {
            candidate = i;
        }
    }
    if (candidate == 0U) {
        frame_index = 0U;
        return;
    }

    remaining = (uint8_t)(SBUS_FRAME_SIZE - candidate);
    for (i = 0U; i < remaining; ++i) {
        frame[i] = frame[candidate + i];
    }
    frame_index = remaining;
}

HAL_StatusTypeDef FSST16_Init(void)
{
    frame_index = 0U;
    latest_channel5 = 0U;
    latest_frame_ms = 0U;
    frame_seen = 0U;
    frame_usable = 0U;
    rx_restart_pending = 0U;
    last_restart_attempt_ms = HAL_GetTick();
    return HAL_UART_Receive_IT(&huart1, &rx_byte, 1U);
}

void FSST16_Task(void)
{
    uint32_t now;
    HAL_StatusTypeDef status;

    if (rx_restart_pending == 0U) {
        return;
    }
    now = HAL_GetTick();
    if ((uint32_t)(now - last_restart_attempt_ms) < SBUS_RETRY_MS) {
        return;
    }
    last_restart_attempt_ms = now;
    rx_restart_pending = 0U;
    status = HAL_UART_Receive_IT(&huart1, &rx_byte, 1U);
    if (status == HAL_OK || status == HAL_BUSY) {
        return;
    }
    rx_restart_pending = 1U;
}

uint8_t FSST16_ReadChannel5(uint16_t *channel)
{
    uint32_t interrupt_mask;
    uint32_t frame_ms;
    uint16_t value;
    uint8_t seen;
    uint8_t usable;
    uint32_t now;

    if (channel == 0) {
        return 0U;
    }

    now = HAL_GetTick();
    interrupt_mask = __get_PRIMASK();
    __disable_irq();
    frame_ms = latest_frame_ms;
    value = latest_channel5;
    seen = frame_seen;
    usable = frame_usable;
    __set_PRIMASK(interrupt_mask);

    if (seen == 0U || usable == 0U ||
        (uint32_t)(now - frame_ms) >= FSST16_TIMEOUT_MS) {
        return 0U;
    }
    *channel = value;
    return 1U;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) {
        return;
    }

    consume_byte(rx_byte);
    if (HAL_UART_Receive_IT(huart, &rx_byte, 1U) != HAL_OK) {
        rx_restart_pending = 1U;
        last_restart_attempt_ms = HAL_GetTick();
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) {
        return;
    }

    frame_index = 0U;
    frame_usable = 0U;
    (void)HAL_UART_AbortReceive(huart);
    __HAL_UART_CLEAR_OREFLAG(huart);
    rx_restart_pending = 1U;
    last_restart_attempt_ms = HAL_GetTick();
}
