/*
 * stepmotor.h
 *
 *  Created on: Dec 7, 2026
 *      Author: 59977
 */

#ifndef INC_STEPMOTOR_H_
#define INC_STEPMOTOR_H_

#include "stm32f1xx_hal.h"

#define STEPMOTOR_TIM_PERIOD 3999U
#define STEPMOTOR_TIM_PULSE 2000U

void StepMotor_SetHandle(TIM_HandleTypeDef *htim);
void StepMotor_Init(void);

void StepMotor_Up(void);
void StepMotor_Down(void);
void StepMotor_Stop(void);

#endif /* INC_STEPMOTOR_H_ */
