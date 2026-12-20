#include "gripper_servo.h"
#include "tim.h"

#include <stdbool.h>

/* 脉宽以 1/30 us 为单位累加：速度（us/30 ms）乘以经过的毫秒数，
 * 就得到本帧增量，避免每 20 ms 的 13.33 us 增量逐帧丢掉小数。 */
#define UNITS_PER_US 30

static int32_t pulse_units;
static uint8_t timing_interrupted;
static uint8_t pwm_started;
static uint32_t last_update_ms;

void Gripper_Init(void)
{
  pulse_units = (int32_t)GRIPPER_START_PULSE_US * UNITS_PER_US;
  timing_interrupted = 1U;
  last_update_ms = HAL_GetTick();

  /* 启动前先装入 1500 us 起始脉宽；帧间由 TIM1 自动重复输出。 */
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, GRIPPER_START_PULSE_US);
  pwm_started = (uint8_t)(HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) == HAL_OK);
}

void Gripper_Task(uint32_t now, const SBUS_State *receiver)
{
  uint32_t elapsed_ms = now - last_update_ms;
  uint16_t channel_raw;
  int32_t rate;
  uint32_t pulse_us;
  bool opening;
  bool has_frame;
  bool usable;

  if (elapsed_ms < GRIPPER_UPDATE_MS)
  {
    return;
  }
  last_update_ms = now;

  has_frame = (receiver->flags & SBUS_FLAG_HAS_FRAME) != 0U;
  usable = has_frame &&
           ((receiver->flags & (SBUS_FLAG_FRAME_LOST | SBUS_FLAG_FAILSAFE)) == 0U) &&
           ((uint32_t)(now - receiver->last_frame_ms) < GRIPPER_SBUS_TIMEOUT_MS);
  if (!usable)
  {
    /* 无有效帧、丢帧或 failsafe 时保持当前脉宽，不补偿中断时间。 */
    timing_interrupted = 1U;
    return;
  }

  channel_raw = receiver->channels[GRIPPER_SBUS_CHANNEL - 1U];
  if (channel_raw == GRIPPER_SBUS_SWITCH_THRESHOLD)
  {
    /* 通道值等于阈值（中位）时停在上次位置。 */
    timing_interrupted = 1U;
    return;
  }
  opening = channel_raw < GRIPPER_SBUS_SWITCH_THRESHOLD;

  if (!pwm_started)
  {
    /* 上电启动失败时，起始脉宽仍已装入；收到有效 SBUS 指令后重试 CH4。 */
    if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) != HAL_OK)
    {
      return;
    }
    pwm_started = 1U;
  }
  if (timing_interrupted)
  {
    /* 恢复后的首个指令只走一个正常步长，不补偿失联或空闲时间。 */
    elapsed_ms = GRIPPER_UPDATE_MS;
    timing_interrupted = 0U;
  }

  rate = opening ? GRIPPER_OPEN_US_PER_30MS : -GRIPPER_CLOSE_US_PER_30MS;
  pulse_units += GRIPPER_OPEN_SIGN * rate * (int32_t)elapsed_ms;
  /* 限制累加值本身，到限后反向动作可以立即离开端点。 */
  if (pulse_units > (int32_t)(GRIPPER_MAX_PULSE_US * UNITS_PER_US))
  {
    pulse_units = (int32_t)(GRIPPER_MAX_PULSE_US * UNITS_PER_US);
  }
  else if (pulse_units < (int32_t)(GRIPPER_MIN_PULSE_US * UNITS_PER_US))
  {
    pulse_units = (int32_t)(GRIPPER_MIN_PULSE_US * UNITS_PER_US);
  }
  pulse_us = (uint32_t)(pulse_units + UNITS_PER_US / 2) / UNITS_PER_US;
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, pulse_us);
}
