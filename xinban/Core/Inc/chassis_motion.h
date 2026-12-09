#ifndef CHASSIS_MOTION_H
#define CHASSIS_MOTION_H
#include <stdint.h>

/* 索引顺序也是驱动板 A、B、C、D 通道的顺序。 */
enum { WHEEL_FR, WHEEL_RR, WHEEL_FL, WHEEL_RL, WHEEL_COUNT };

/* 输入为模拟模式的三个原始摇杆字节，输出为带方向的 PWM 千分数。 */
void Chassis_Mix(uint8_t lx, uint8_t ly, uint8_t rx, int16_t wheel[WHEEL_COUNT]);

/* 单轮正常调速。step 是本次允许变化的最大千分点数。故障停车应直接撤销输出。 */
int16_t Chassis_Ramp(int16_t current, int16_t target, uint16_t step);
#endif
