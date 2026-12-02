#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

#define MOTOR_COUNT 4U

/* Wheel IDs: 1 left front, 2 left rear, 3 right rear, 4 right front. */
void Motor_EarlyStop(void);
void Motor_Init(void);
void Motor_Stop(uint32_t now);
void Motor_StopOne(uint32_t id, uint32_t now);

/* Signed duty percent. Repeat with fresh commands to complete a reversal. */
void Motor_SetWheelPercent(uint32_t id, int32_t percent, uint32_t now);

#endif
