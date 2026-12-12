#include "ps2.h"
#include "main.h"

#define PS2_PORT GPIOB
#define PS2_CLK_PIN GPIO_PIN_12
#define PS2_CS_PIN GPIO_PIN_13
#define PS2_CMD_PIN GPIO_PIN_14
#define PS2_DAT_PIN GPIO_PIN_15

#define PS2_HALF_CLOCK_US 10U
#define PS2_PACKET_SIZE 9U
#define PS2_START_COMMAND 0x01U
#define PS2_POLL_COMMAND 0x42U
#define PS2_RESPONSE_HEADER 0xFFU
#define PS2_RESPONSE_ACK 0x5AU
#define PS2_MODE_ANALOG 0x73U
#define PS2_MODE_PRESSURE 0x79U
#define PS2_BUTTON_TRIANGLE_MASK 0x10U
#define PS2_BUTTONS_INDEX 4U
#define PS2_RIGHT_Y_INDEX 6U

static void ps2_delay_us(uint32_t microseconds)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = (SystemCoreClock / 1000000U) * microseconds;

    while ((uint32_t)(DWT->CYCCNT - start) < cycles)
    {
    }
}

static uint8_t ps2_transfer_byte(uint8_t transmit)
{
    uint8_t receive = 0U;
    uint8_t bit;

    for (bit = 0U; bit < 8U; bit++)
    {
        HAL_GPIO_WritePin(PS2_PORT, PS2_CMD_PIN,
                         (transmit & (uint8_t)(1U << bit)) ?
                         GPIO_PIN_SET : GPIO_PIN_RESET);
        ps2_delay_us(PS2_HALF_CLOCK_US);

        HAL_GPIO_WritePin(PS2_PORT, PS2_CLK_PIN, GPIO_PIN_RESET);
        ps2_delay_us(PS2_HALF_CLOCK_US);
        HAL_GPIO_WritePin(PS2_PORT, PS2_CLK_PIN, GPIO_PIN_SET);

        if (HAL_GPIO_ReadPin(PS2_PORT, PS2_DAT_PIN) == GPIO_PIN_SET)
        {
            receive |= (uint8_t)(1U << bit);
        }
    }

    return receive;
}

void PS2_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    HAL_GPIO_WritePin(PS2_PORT,
                      PS2_CLK_PIN | PS2_CS_PIN | PS2_CMD_PIN,
                      GPIO_PIN_SET);
}

uint8_t PS2_ReadRightY(uint8_t *right_y, uint8_t *triangle_pressed)
{
    uint8_t packet[PS2_PACKET_SIZE];
    uint8_t index;

    if (right_y == NULL || triangle_pressed == NULL)
    {
        Error_Handler();
        return 0U;
    }

    HAL_GPIO_WritePin(PS2_PORT, PS2_CS_PIN, GPIO_PIN_RESET);
    ps2_delay_us(PS2_HALF_CLOCK_US);

    packet[0] = ps2_transfer_byte(PS2_START_COMMAND);
    packet[1] = ps2_transfer_byte(PS2_POLL_COMMAND);
    for (index = 2U; index < PS2_PACKET_SIZE; index++)
    {
        packet[index] = ps2_transfer_byte(0x00U);
    }

    HAL_GPIO_WritePin(PS2_PORT, PS2_CMD_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(PS2_PORT, PS2_CS_PIN, GPIO_PIN_SET);

    if (packet[0] != PS2_RESPONSE_HEADER ||
        packet[2] != PS2_RESPONSE_ACK ||
        (packet[1] != PS2_MODE_ANALOG &&
         packet[1] != PS2_MODE_PRESSURE))
    {
        return 0U;
    }

    *right_y = packet[PS2_RIGHT_Y_INDEX];
    *triangle_pressed =
        (packet[PS2_BUTTONS_INDEX] & PS2_BUTTON_TRIANGLE_MASK) == 0U;
    return 1U;
}
