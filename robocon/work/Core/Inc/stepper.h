#ifndef STEPPER_H
#define STEPPER_H

#include <stdint.h>

void Stepper_Init(uint32_t now);
void Stepper_SetJoystick(uint8_t right_y);
void Stepper_Stop(void);
void Stepper_Update(uint32_t now);

#endif
