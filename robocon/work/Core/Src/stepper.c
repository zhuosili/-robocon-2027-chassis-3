#include "stepper.h"
#include "main.h"
#include "tim.h"

#include <stdbool.h>

#define STEPPER_STEP_PULSE_US 5U
#define STEPPER_TIMER_TICK_HZ 1000000U

static int32_t target_speed_sps;
static int32_t current_speed_sps;
static uint32_t last_update_ms;
static uint32_t acceleration_remainder;
static bool pwm_started;
static bool direction_valid;
static bool direction_up;
static uint32_t direction_change_ms;

static void Stepper_StopPwm(void)
{
  if (pwm_started)
  {
    if (HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2) != HAL_OK)
    {
      Error_Handler();
    }
    pwm_started = false;
  }

  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0U);
}

static void Stepper_ApplyFrequency(uint32_t frequency_sps)
{
  const uint32_t period_us = STEPPER_TIMER_TICK_HZ / frequency_sps;
  __HAL_TIM_SET_AUTORELOAD(&htim2, period_us - 1U);
}

static void Stepper_StartPwm(bool move_up, uint32_t now)
{
  if ((!direction_valid) || (direction_up != move_up))
  {
    const bool electrical_up = (STEPPER_DIR_INVERT == 0U) ? move_up : !move_up;
    HAL_GPIO_WritePin(STEPPER_DIR_GPIO_Port, STEPPER_DIR_Pin,
                      electrical_up ? GPIO_PIN_SET : GPIO_PIN_RESET);
    direction_up = move_up;
    direction_valid = true;
    direction_change_ms = now;
    return;
  }

  if ((uint32_t)(now - direction_change_ms) < STEPPER_DIR_SETTLE_MS)
  {
    return;
  }

  const uint32_t frequency_sps = move_up ? (uint32_t)current_speed_sps :
                                           (uint32_t)-current_speed_sps;
  Stepper_ApplyFrequency(frequency_sps);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, STEPPER_STEP_PULSE_US);
  /* ARR/CCR 预装载需要更新事件立即写入影子寄存器，避免启动首周期异常。 */
  htim2.Instance->EGR = TIM_EGR_UG;
  __HAL_TIM_SET_COUNTER(&htim2, 0U);
  if (HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  pwm_started = true;
}

void Stepper_Init(uint32_t now)
{
  target_speed_sps = 0;
  current_speed_sps = 0;
  last_update_ms = now;
  acceleration_remainder = 0U;
  pwm_started = false;
  direction_valid = false;
  direction_up = true;
  direction_change_ms = now;

  HAL_GPIO_WritePin(STEPPER_DIR_GPIO_Port, STEPPER_DIR_Pin, GPIO_PIN_RESET);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0U);
  __HAL_TIM_SET_COUNTER(&htim2, 0U);
}

void Stepper_SetSbusChannel(uint16_t channel_value)
{
  const int32_t offset = (int32_t)channel_value - (int32_t)STEPPER_SBUS_CENTER;
  uint32_t magnitude = (uint32_t)(offset < 0 ? -offset : offset);
  if (magnitude <= STEPPER_SBUS_DEADBAND)
  {
    target_speed_sps = 0;
    return;
  }

  if (magnitude > STEPPER_SBUS_MAX_TRAVEL)
  {
    magnitude = STEPPER_SBUS_MAX_TRAVEL;
  }
  const uint32_t travel = magnitude - STEPPER_SBUS_DEADBAND;
  const uint32_t usable_travel = STEPPER_SBUS_MAX_TRAVEL - STEPPER_SBUS_DEADBAND;
  const uint32_t speed_range = STEPPER_MAX_SPEED_SPS - STEPPER_MIN_SPEED_SPS;
  const uint32_t speed = STEPPER_MIN_SPEED_SPS +
      (travel * speed_range) / usable_travel;
  target_speed_sps = offset > 0 ? (int32_t)speed : -(int32_t)speed;
}

void Stepper_Stop(void)
{
  target_speed_sps = 0;
  current_speed_sps = 0;
  acceleration_remainder = 0U;
  Stepper_StopPwm();
}

void Stepper_Update(uint32_t now)
{
  uint32_t elapsed_ms = (uint32_t)(now - last_update_ms);
  if (elapsed_ms == 0U)
  {
    return;
  }
  last_update_ms = now;
  if (elapsed_ms > 1000U)
  {
    elapsed_ms = 1000U;
  }

  int32_t ramp_target_sps = target_speed_sps;
  if ((current_speed_sps > 0 && target_speed_sps < 0) ||
      (current_speed_sps < 0 && target_speed_sps > 0))
  {
    ramp_target_sps = 0;
  }

  const uint32_t ramp_numerator =
      STEPPER_ACCELERATION_SPS_PER_SEC * elapsed_ms + acceleration_remainder;
  uint32_t ramp_step = ramp_numerator / 1000U;
  acceleration_remainder = ramp_numerator % 1000U;

  if ((current_speed_sps == 0) && (ramp_target_sps != 0))
  {
    current_speed_sps = ramp_target_sps > 0 ?
        (int32_t)STEPPER_MIN_SPEED_SPS : -(int32_t)STEPPER_MIN_SPEED_SPS;
  }
  else if (current_speed_sps < ramp_target_sps)
  {
    const uint32_t difference = (uint32_t)(ramp_target_sps - current_speed_sps);
    if (ramp_step >= difference)
    {
      current_speed_sps = ramp_target_sps;
      acceleration_remainder = 0U;
    }
    else
    {
      current_speed_sps += (int32_t)ramp_step;
    }
  }
  else if (current_speed_sps > ramp_target_sps)
  {
    const uint32_t difference = (uint32_t)(current_speed_sps - ramp_target_sps);
    if (ramp_step >= difference)
    {
      current_speed_sps = ramp_target_sps;
      acceleration_remainder = 0U;
    }
    else
    {
      current_speed_sps -= (int32_t)ramp_step;
    }
  }

  if (current_speed_sps == 0)
  {
    Stepper_StopPwm();
    return;
  }

  const bool move_up = current_speed_sps > 0;
  const uint32_t frequency_sps = move_up ? (uint32_t)current_speed_sps :
                                           (uint32_t)-current_speed_sps;
  if (!pwm_started)
  {
    Stepper_StartPwm(move_up, now);
  }
  else if (direction_up != move_up)
  {
    Stepper_StopPwm();
    current_speed_sps = 0;
  }
  else
  {
    Stepper_ApplyFrequency(frequency_sps);
  }
}
