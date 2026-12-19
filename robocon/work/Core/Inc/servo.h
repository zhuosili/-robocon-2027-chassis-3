#ifndef __SERVO_H__
#define __SERVO_H__

#include "main.h"

/* PA8/CH1 控制旋转底座，PB14/CH2N 控制传送带；夹爪舵机见 gripper_servo.h。 */
#define SERVO_PWM_PERIOD_US       20000U
#define SERVO_STOP_PULSE_US        1500U
#define SERVO_FULL_CW_PULSE_US     2500U
#define SERVO_FULL_CCW_PULSE_US     500U
#define SERVO_TARGET_SPEED_PERCENT  100U
#define CONVEYOR_SERVO_TARGET_SPEED_PERCENT 100U

void Servo_Init(void);
void Servo_Stop(void);
void Servo_SetPulseUs(uint16_t pulse_us);
void Servo_SetClockwisePercent(uint8_t percent);
void Servo_SetCounterClockwisePercent(uint8_t percent);

void ConveyorServo_Init(void);
void ConveyorServo_Stop(void);
void ConveyorServo_SetClockwisePercent(uint8_t percent);
void ConveyorServo_SetCounterClockwisePercent(uint8_t percent);

#endif
