#ifndef CHASSIS_DRIVE_H
#define CHASSIS_DRIVE_H

/* CubeMX 完成 GPIO、TIM3/4 初始化后调用一次。 */
void Chassis_Init(void);
/* 放在主循环反复调用，内部按毫秒节拍采样。 */
void Chassis_Task(void);
#endif
