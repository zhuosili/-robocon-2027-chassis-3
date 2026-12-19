#include "servo.h"
#include "tim.h"

static void Servo_SetChannelPulseUs(uint32_t channel, uint16_t pulse_us)
{
  if (pulse_us < SERVO_FULL_CCW_PULSE_US)
  {
    pulse_us = SERVO_FULL_CCW_PULSE_US;
  }
  else if (pulse_us > SERVO_FULL_CW_PULSE_US)
  {
    pulse_us = SERVO_FULL_CW_PULSE_US;
  }

  __HAL_TIM_SET_COMPARE(&htim1, channel, pulse_us);
}

static uint16_t Servo_PulseForDirection(uint8_t percent, uint8_t clockwise)
{
  if (percent > 100U)
  {
    percent = 100U;
  }

  if (clockwise != 0U)
  {
    return (uint16_t)(SERVO_STOP_PULSE_US
           + ((SERVO_FULL_CW_PULSE_US - SERVO_STOP_PULSE_US) * percent) / 100U);
  }

  return (uint16_t)(SERVO_STOP_PULSE_US
         - ((SERVO_STOP_PULSE_US - SERVO_FULL_CCW_PULSE_US) * percent) / 100U);
}

void Servo_Init(void)
{
  Servo_Stop();
  if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

void ConveyorServo_Init(void)
{
  ConveyorServo_Stop();
  if (HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
}

void Servo_Stop(void)
{
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, SERVO_STOP_PULSE_US);
}

void ConveyorServo_Stop(void)
{
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, SERVO_STOP_PULSE_US);
}

void Servo_SetPulseUs(uint16_t pulse_us)
{
  Servo_SetChannelPulseUs(TIM_CHANNEL_1, pulse_us);
}

void Servo_SetClockwisePercent(uint8_t percent)
{
  Servo_SetChannelPulseUs(TIM_CHANNEL_1, Servo_PulseForDirection(percent, 1U));
}

void Servo_SetCounterClockwisePercent(uint8_t percent)
{
  Servo_SetChannelPulseUs(TIM_CHANNEL_1, Servo_PulseForDirection(percent, 0U));
}

void ConveyorServo_SetClockwisePercent(uint8_t percent)
{
  Servo_SetChannelPulseUs(TIM_CHANNEL_2, Servo_PulseForDirection(percent, 1U));
}

void ConveyorServo_SetCounterClockwisePercent(uint8_t percent)
{
  Servo_SetChannelPulseUs(TIM_CHANNEL_2, Servo_PulseForDirection(percent, 0U));
}
