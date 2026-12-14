#include "gripper_servo.h"
#include "chassis_config.h"
#include "fsst16_sbus.h"
#include "tim.h"

/* 脉宽以 1/30 µs 为单位累加：速度（µs/30 ms）乘以经过的毫秒数，
 * 就得到本帧增量。这样每 20 ms 的 13⅓ µs 不会逐帧丢掉小数。 */
#define UNITS_PER_US 30
static int32_t pulse_units;
static uint8_t timing_interrupted;
static uint8_t pwm_started;
static uint32_t last_update_ms;

void Gripper_Init(void)
{
    pulse_units = GRIPPER_START_PULSE_US * UNITS_PER_US;
    timing_interrupted = 1;
    last_update_ms = HAL_GetTick();
    /* 启动前先装入 90° 对应的初始脉宽；帧间由 TIM1 自动重复输出。 */
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, GRIPPER_START_PULSE_US);
    pwm_started = HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) == HAL_OK;
}

void Gripper_Task(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed_ms = now - last_update_ms;
    uint16_t channel5;
    int32_t rate;
    uint32_t pulse_us;
    uint8_t opening;

    if (elapsed_ms < GRIPPER_UPDATE_MS) {
        return;
    }
    last_update_ms = now;
    if (!FSST16_ReadChannel5(&channel5) ||
        channel5 == FSST16_CH5_SWITCH_THRESHOLD) {
        timing_interrupted = 1U;
        return;
    }
    opening = channel5 < FSST16_CH5_SWITCH_THRESHOLD;

    if (!pwm_started) {
        /* 上电启动失败时，起点脉宽仍已装入；收到有效 SBUS 指令后重试 CH4。 */
        if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) != HAL_OK) {
            return;
        }
        pwm_started = 1;
    }
    if (timing_interrupted) {
        /* 恢复后的首个指令只走一个正常步长，不补偿失联或空闲时间。 */
        elapsed_ms = GRIPPER_UPDATE_MS;
        timing_interrupted = 0;
    }

    rate = opening ? GRIPPER_OPEN_US_PER_30MS : -GRIPPER_CLOSE_US_PER_30MS;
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
