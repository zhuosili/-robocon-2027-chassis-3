#ifndef GRIPPER_SERVO_H
#define GRIPPER_SERVO_H

#include <stdint.h>

#include "sbus.h"

/* 夹爪舵机接 PA11 / TIM1_CH4，由 FS-ST16 的 CH8（SWD）控制。
 * 上电输出 1500 us（约 90° 张开端），脉宽限制在 833~1500 us（约 30°~90°）。 */
#define GRIPPER_SBUS_CHANNEL         8U
#define GRIPPER_SBUS_SWITCH_THRESHOLD 1024U
#define GRIPPER_SBUS_TIMEOUT_MS      80U
#define GRIPPER_UPDATE_MS            20U

#define GRIPPER_MIN_PULSE_US         833U
#define GRIPPER_MAX_PULSE_US         1500U
#define GRIPPER_START_PULSE_US       1500U

/* 每 30 ms 改变的脉宽（us），相当于原来的约 60°/s。 */
#define GRIPPER_OPEN_US_PER_30MS     20
#define GRIPPER_CLOSE_US_PER_30MS    20

/* +1 表示脉宽增大时张开；若实物方向相反，改为 -1。 */
#define GRIPPER_OPEN_SIGN            (+1)

#if GRIPPER_SBUS_CHANNEL < 1U || GRIPPER_SBUS_CHANNEL > SBUS_CHANNEL_COUNT
#error Invalid gripper SBUS channel
#endif
#if GRIPPER_SBUS_SWITCH_THRESHOLD > 2047U
#error Invalid gripper SBUS switch threshold
#endif
#if GRIPPER_UPDATE_MS == 0U || GRIPPER_SBUS_TIMEOUT_MS == 0U
#error Invalid gripper or SBUS timing
#endif
#if GRIPPER_START_PULSE_US < GRIPPER_MIN_PULSE_US || \
    GRIPPER_START_PULSE_US > GRIPPER_MAX_PULSE_US
#error Gripper start pulse outside supported range
#endif
#if GRIPPER_OPEN_US_PER_30MS <= 0 || GRIPPER_CLOSE_US_PER_30MS <= 0
#error Gripper speeds must be positive
#endif
#if GRIPPER_OPEN_SIGN != 1 && GRIPPER_OPEN_SIGN != -1
#error Invalid gripper direction
#endif

/* 在 TIM1 初始化完成后调用一次，先输出起始脉宽再启动 CH4 PWM。 */
void Gripper_Init(void);

/* 主循环反复调用；使用与底盘相同的 SBUS 快照，非阻塞更新夹爪位置。 */
void Gripper_Task(uint32_t now, const SBUS_State *receiver);

#endif
