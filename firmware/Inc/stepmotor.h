/*
 * stepmotor.h
 *
 *  Created on: Dec 7, 2026
 *      Author: 59977
 */

#ifndef INC_STEPMOTOR_H_
#define INC_STEPMOTOR_H_

#include "stm32f1xx_hal.h"
#include <stdint.h>

void StepMotor_SetHandle(TIM_HandleTypeDef *htim);
void StepMotor_Init(void);

void StepMotor_Up(void);
void StepMotor_Down(void);
void StepMotor_Stop(void);

uint8_t StepMotor_IsBusy(void);
int32_t StepMotor_GetPos(void);

void StepMotor_Tick(void);

#endif /* INC_STEPMOTOR_H_ */
