#ifndef FSST16_SBUS_H
#define FSST16_SBUS_H

#include <stdint.h>
#include "stm32f1xx_hal.h"

HAL_StatusTypeDef FSST16_Init(void);
void FSST16_Task(void);
uint8_t FSST16_ReadChannel5(uint16_t *channel);

#endif
