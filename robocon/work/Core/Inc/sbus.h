#ifndef SBUS_H
#define SBUS_H

#include "stm32f1xx_hal.h"

typedef struct
{
  uint16_t channel2; /* CH2 的 11 位原始值，范围 0–2047。 */
  uint32_t sequence; /* 帧/接收错误序号，用于区分新数据和重复读取。 */
  uint8_t valid;     /* 1 表示最近 100 ms 内收到有效且未失控的帧。 */
} SBUS_State;

/* huart 必须是已初始化为 100 kbit/s、8E2 接收模式的 UART。 */
void SBUS_Init(UART_HandleTypeDef *huart);
/* 读取当前帧快照；now 使用 HAL_GetTick() 的毫秒单位。 */
SBUS_State SBUS_GetState(uint32_t now);

#endif
