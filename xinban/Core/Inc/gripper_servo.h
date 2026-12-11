#ifndef GRIPPER_SERVO_H
#define GRIPPER_SERVO_H

#include <stdint.h>

/* 仅在上电或复位、TIM1 初始化完成后调用一次。等待首次单键才输出。 */
void Gripper_Init(void);

/* 每次有效轮询调用一次。按键值 1 为按下，elapsed_ms 是与上次轮询的毫秒差。
 * 调用者已检查轮询和读帧超时；异常时应改调 Gripper_Hold()。 */
void Gripper_Update(uint8_t l1_pressed, uint8_t l2_pressed, uint32_t elapsed_ms);

/* 丢弃开合指令。若已输出 PWM，则保持最后目标；若未启动，则继续等待。 */
void Gripper_Hold(void);

#endif
