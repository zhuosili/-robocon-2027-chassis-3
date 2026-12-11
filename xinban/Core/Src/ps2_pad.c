#include "ps2_pad.h"
#include "chassis_config.h"
#include "main.h"

/* GPIO 时序与桌面资料中的 STM32F1 例程一致。移植时核对这四根线，
 * 并为短延时提供微秒计时。当前工程使用 Cortex-M3 自带的周期计数器，
 * 无需分配 TIM，PA0、PA7 可继续留给原来的外设。 */
#define PS2_PORT GPIOB
#define PS2_CLK  GPIO_PIN_12
#define PS2_CS   GPIO_PIN_13
#define PS2_CMD  GPIO_PIN_14
#define PS2_DAT  GPIO_PIN_15

static uint32_t half_period_cycles;

static void half_period(void)
{
    uint32_t start = DWT->CYCCNT;
    while ((uint32_t)(DWT->CYCCNT - start) < half_period_cycles) {
        /* 无符号减法可跨越计数器回绕。 */
    }
}

void PS2_Init(void)
{
    HAL_GPIO_WritePin(PS2_PORT, PS2_CS | PS2_CLK | PS2_CMD, GPIO_PIN_SET);
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    half_period_cycles = (SystemCoreClock / 1000000U) * PS2_HALF_CLOCK_US;
}

static uint8_t exchange(uint8_t command)
{
    uint8_t value = 0;
    unsigned mask;
    /* 低位先行。时钟低电平期间等待 DAT 稳定，在上升沿前读入。 */
    for (mask = 1U; mask <= 0x80U; mask <<= 1) {
        HAL_GPIO_WritePin(PS2_PORT, PS2_CMD, (command & mask) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(PS2_PORT, PS2_CLK, GPIO_PIN_RESET);
        half_period();
        if (HAL_GPIO_ReadPin(PS2_PORT, PS2_DAT) == GPIO_PIN_SET) {
            value |= (uint8_t)mask;
        }
        HAL_GPIO_WritePin(PS2_PORT, PS2_CLK, GPIO_PIN_SET);
        half_period();
    }
    return value;
}

PS2_Result PS2_Read(PS2_Axes *axes)
{
    static const uint8_t request[9] = {0x01, 0x42};
    uint8_t frame[9];
    unsigned i;
    HAL_GPIO_WritePin(PS2_PORT, PS2_CS, GPIO_PIN_RESET);
    half_period();
    for (i = 0; i < sizeof(frame); ++i) {
        frame[i] = exchange(request[i]);
    }
    HAL_GPIO_WritePin(PS2_PORT, PS2_CS | PS2_CMD, GPIO_PIN_SET);

    /* 出错时清除旧轴值。协议没有校验和或无线序号，不能根据轴值
     * 长时间相同推断断连，否则持续直行也会被误判。 */
    axes->lx = axes->ly = axes->rx = 128;
    axes->l1_pressed = axes->l2_pressed = 0;
    if ((frame[0] == 0xff && frame[1] == 0xff && frame[2] == 0xff) ||
        (frame[0] == 0 && frame[1] == 0 && frame[2] == 0)) return PS2_NO_REPLY;
    if (frame[0] != 0xff || frame[2] != 0x5a) return PS2_BAD_FRAME;
    if (frame[1] != 0x73) return PS2_WRONG_MODE;
    axes->rx = frame[5];
    axes->lx = frame[7];
    axes->ly = frame[8];
    /* 第五字节（下标 4）的按键位低有效：0 表示按下。驱动对外统一用 1 表示按下。 */
    axes->l1_pressed = (frame[4] & 0x04U) == 0;
    axes->l2_pressed = (frame[4] & 0x01U) == 0;
    return PS2_ANALOG_OK;
}
