#ifndef GRIPPER_SERVO_H
#define GRIPPER_SERVO_H

#include <stdint.h>

/* 上电或复位、TIM1 初始化完成后调用一次，在 CH4 输出起始脉宽。 */
void Gripper_Init(void);

/* 每次有效轮询调用一次。按键值 1 为按下，elapsed_ms 是与上次轮询的毫秒差。
 * 调用者已检查轮询和读帧超时；异常时应改调 Gripper_Hold()。 */
void Gripper_Update(uint8_t l1_pressed, uint8_t l2_pressed, uint32_t elapsed_ms);

/* 异常期间保持当前脉宽。下一次有效单按从一个正常轮询步长恢复。 */
void Gripper_Hold(void);

#endif
