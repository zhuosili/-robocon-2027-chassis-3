#ifndef CONTROL_H
#define CONTROL_H

#include "ps2.h"
#include "sbus.h"

void Control_Init(void);
void Control_Update(uint32_t now, PS2_Event event, const PS2_State *pad,
                    const SBUS_State *sbus);

#endif
