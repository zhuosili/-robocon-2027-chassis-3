#ifndef PS2_H
#define PS2_H

#include <stdint.h>

void PS2_Init(void);
uint8_t PS2_ReadRightY(uint8_t *right_y, uint8_t *triangle_pressed);

#endif
