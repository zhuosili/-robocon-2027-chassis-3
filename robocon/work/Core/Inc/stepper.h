#ifndef STEPPER_H
#define STEPPER_H

#include <stdint.h>

#define STEPPER_SBUS_CENTER 992U
#define STEPPER_SBUS_DEADBAND 80U

void Stepper_Init(uint32_t now);
/* channel_value 是接收机解码出的 S.BUS 11 位通道原始值。 */
void Stepper_SetSbusChannel(uint16_t channel_value);
void Stepper_Stop(void);
void Stepper_Update(uint32_t now);

#endif
