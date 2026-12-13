#include "gripper_servo.h"
#include "chassis_config.h"
#include "tim.h"

/* 脉宽以 1/30 µs 为单位累加：速度（µs/30 ms）乘以经过的毫秒数，
 * 就得到本帧增量。这样每 20 ms 的 13⅓ µs 不会逐帧丢掉小数。 */
#define UNITS_PER_US 30
static int32_t pulse_units;
static uint8_t timing_interrupted;
static uint8_t pwm_started;

void Gripper_Init(void)
{
    pulse_units = GRIPPER_START_PULSE_US * UNITS_PER_US;
    timing_interrupted = 1;
    /* 启动前先装入中位脉宽；两个手柄帧之间由 TIM1 自动重复输出。 */
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, GRIPPER_START_PULSE_US);
    pwm_started = HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) == HAL_OK;
}

void Gripper_Hold(void)
{
    timing_interrupted = 1;
}

void Gripper_Update(uint8_t l1_pressed, uint8_t l2_pressed, uint32_t elapsed_ms)
{
    int32_t rate;
    uint32_t pulse_us;

    if (l1_pressed == l2_pressed) {
        Gripper_Hold();
        return;
    }
    if (!pwm_started) {
        /* 上电启动失败时，起点脉宽仍已装入；有效单按时再尝试开启 CH4。 */
        if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) != HAL_OK) return;
        pwm_started = 1;
    }
    if (timing_interrupted) {
        /* 首个有效单键立即生效，仅走一帧，避免把失联或空闲时间补进来。 */
        elapsed_ms = PS2_POLL_MS;
        timing_interrupted = 0;
    }

    rate = l1_pressed ? GRIPPER_OPEN_US_PER_30MS : -GRIPPER_CLOSE_US_PER_30MS;
    pulse_units += GRIPPER_OPEN_SIGN * rate * (int32_t)elapsed_ms;
    /* 限制累加值本身，到限后反按可以立即离开端点。 */
    if (pulse_units > GRIPPER_MAX_PULSE_US * UNITS_PER_US) {
        pulse_units = GRIPPER_MAX_PULSE_US * UNITS_PER_US;
    } else if (pulse_units < GRIPPER_MIN_PULSE_US * UNITS_PER_US) {
        pulse_units = GRIPPER_MIN_PULSE_US * UNITS_PER_US;
    }
    pulse_us = (uint32_t)(pulse_units + UNITS_PER_US / 2) / UNITS_PER_US;
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, pulse_us);
}
