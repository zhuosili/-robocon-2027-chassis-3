#include "stepper.h"
#include "main.h"
#include "tim.h"

#include <stdbool.h>

#define STEPPER_MIN_SPEED_SPS            120U
#define STEPPER_MAX_SPEED_SPS            2000U
#define STEPPER_ACCELERATION_SPS_PER_SEC 8000U
#define STEPPER_STEP_PULSE_US            5U
#define STEPPER_TIMER_TICK_HZ            1000000U
#define STEPPER_SBUS_MAX_TRAVEL          820U

static int32_t target_speed_sps;
static int32_t current_speed_sps;
static uint32_t last_update_ms;
static uint32_t acceleration_remainder;
static bool pwm_started;
static bool direction_up;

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

static void Stepper_StartPwm(bool move_up)
{
  direction_up = move_up;
  HAL_GPIO_WritePin(STEPPER_DIR_GPIO_Port, STEPPER_DIR_Pin,
                    move_up ? GPIO_PIN_SET : GPIO_PIN_RESET);

  const uint32_t frequency_sps = move_up ? (uint32_t)current_speed_sps :
                                           (uint32_t)-current_speed_sps;
  Stepper_ApplyFrequency(frequency_sps);
  __HAL_TIM_SET_COUNTER(&htim2, 0U);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, STEPPER_STEP_PULSE_US);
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
  direction_up = true;

  HAL_GPIO_WritePin(STEPPER_DIR_GPIO_Port, STEPPER_DIR_Pin, GPIO_PIN_RESET);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0U);
  __HAL_TIM_SET_COUNTER(&htim2, 0U);
}

void Stepper_SetSbusChannel(uint16_t channel_value)
{
  const int32_t offset = (int32_t)STEPPER_SBUS_CENTER - channel_value;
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
    Stepper_StartPwm(move_up);
  }
  else
  {
    if (direction_up != move_up)
    {
      Stepper_StopPwm();
      current_speed_sps = 0;
      Error_Handler();
    }
    Stepper_ApplyFrequency(frequency_sps);
  }
}
