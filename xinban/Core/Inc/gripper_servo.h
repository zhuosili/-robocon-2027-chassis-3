#ifndef GRIPPER_SERVO_H
#define GRIPPER_SERVO_H

#include <stdint.h>

/* 上电或复位、TIM1 初始化完成后调用一次，在 CH4 输出起始脉宽。 */
void Gripper_Init(void);

/* 主循环反复调用，按独立 SBUS 状态非阻塞更新夹爪。 */
void Gripper_Task(void);

#endif
