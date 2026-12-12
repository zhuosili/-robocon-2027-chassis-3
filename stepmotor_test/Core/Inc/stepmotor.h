#ifndef INC_STEPMOTOR_H_
#define INC_STEPMOTOR_H_

#include "stm32f1xx_hal.h"

/* DRV8825 external jumpers: M0=HIGH, M1=LOW, M2=LOW (1/2 step). */
#define STEPMOTOR_TIM_PRESCALER 71U
#define STEPMOTOR_TIM_PERIOD 19999U
#define STEPMOTOR_TIM_PULSE 10000U

void StepMotor_SetHandle(TIM_HandleTypeDef *htim);
void StepMotor_Init(void);

void StepMotor_Up(void);
void StepMotor_Down(void);
void StepMotor_Stop(void);

#endif /* INC_STEPMOTOR_H_ */


