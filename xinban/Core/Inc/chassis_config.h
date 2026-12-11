#ifndef CHASSIS_CONFIG_H
#define CHASSIS_CONFIG_H

/* 占空比以千分数表示，300 即 30%。实际电机转速随负载变化。 */
#define CHASSIS_MAX_PWM       300
#define CHASSIS_DEADZONE_PCT   10

/* PS2 原始值向右、向下增大。车体坐标向前、向左、逆时针为正。
 * 若实车某个摇杆轴相反，只改对应的 +1 / -1。 */
#define CHASSIS_LX_SIGN       (-1)
#define CHASSIS_LY_SIGN       (-1)
#define CHASSIS_RX_SIGN       (-1)

/* 按驱动板 A/B/C/D 顺序。逐轮验证，正指令应使轮顶向车头转。 */
#define CHASSIS_FR_SIGN       (+1)
#define CHASSIS_RR_SIGN       (+1)
#define CHASSIS_FL_SIGN       (+1)
#define CHASSIS_RL_SIGN       (+1)

/* 每秒最多改变多少个 PWM 千分点，默认从 0 升至 30% 约需 0.5 秒。 */
#define CHASSIS_RAMP_PER_SEC  600
#define PS2_HALF_CLOCK_US      16U
#define PS2_POLL_MS            20U
/* 超过此间隔，丢弃上次轮速并停车。独立看门狗使用约 200 ms 的超时，
 * 实际时间随芯片内部低速振荡器的频率变化。 */
#define CHASSIS_TIMEOUT_MS     80U
#define CHASSIS_IWDG_MS       200U

/* 夹爪标定：0 时 PA11 始终不发舵机脉冲。带教确认供电、摆位和限位后，
 * 填好下面三个角度再改为 1。-1 表示待标定，不对应任何舵机位置。
 * 统一使用“越张开数值越大”的夹爪目标角（度），范围 0～180。
 * 闭合限位取正常夹持 50 mm 木块的位置；上电前人工摆到起始位置。 */
#define GRIPPER_CALIBRATED       0
#define GRIPPER_START_DEG       (-1)
#define GRIPPER_OPEN_DEG        (-1)
#define GRIPPER_CLOSED_DEG      (-1)
#define GRIPPER_OPEN_DEG_PER_S   45
#define GRIPPER_CLOSE_DEG_PER_S  45
/* 从正面观察，预计右侧主动齿轮逆时针为张开。+1 表示脉宽增加时
 * 张开，-1 表示脉宽减少时张开。先确认方向，再用此方向标定三个角度。 */
#define GRIPPER_OPEN_SIGN        (+1)

#if (GRIPPER_CALIBRATED != 0 && GRIPPER_CALIBRATED != 1) || (GRIPPER_OPEN_SIGN != 1 && GRIPPER_OPEN_SIGN != -1)
#error Invalid gripper enable or direction
#endif
#if GRIPPER_CALIBRATED && (GRIPPER_CLOSED_DEG < 0 || GRIPPER_OPEN_DEG > 180 || GRIPPER_CLOSED_DEG >= GRIPPER_OPEN_DEG || GRIPPER_START_DEG < GRIPPER_CLOSED_DEG || GRIPPER_START_DEG > GRIPPER_OPEN_DEG)
#error Calibrate the gripper limits and start angle before enabling output
#endif
#if GRIPPER_OPEN_DEG_PER_S <= 0 || GRIPPER_CLOSE_DEG_PER_S <= 0
#error Gripper speeds must be positive
#endif

#if CHASSIS_MAX_PWM < 0 || CHASSIS_MAX_PWM > 1000 || CHASSIS_DEADZONE_PCT < 0 || CHASSIS_DEADZONE_PCT >= 100
#error Invalid chassis configuration
#endif
#endif
