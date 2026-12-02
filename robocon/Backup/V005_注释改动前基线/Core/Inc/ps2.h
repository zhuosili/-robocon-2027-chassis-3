#ifndef PS2_H
#define PS2_H

#include <stdint.h>

typedef enum
{
  PS2_WAITING,
  PS2_VALID,
  PS2_NO_REPLY,
  PS2_BAD_HEADER,
  PS2_BAD_MODE,
  PS2_BAD_PAYLOAD,
  PS2_TIMING_UNAVAILABLE
} PS2_Status;

typedef enum
{
  PS2_NO_UPDATE,
  PS2_VALID_FRAME,
  PS2_INVALID_FRAME
} PS2_Event;

typedef struct
{
  uint32_t last_valid_ms;
  PS2_Status status;
  uint16_t buttons;  /* A set bit means pressed. */
  uint8_t lx;
  uint8_t ly;
  uint8_t rx;
  uint8_t ry;
  uint8_t mode;
  uint8_t header;
} PS2_State;

void PS2_Init(uint32_t now);
PS2_Event PS2_Poll(uint32_t now);
PS2_State PS2_GetState(void);

#endif
