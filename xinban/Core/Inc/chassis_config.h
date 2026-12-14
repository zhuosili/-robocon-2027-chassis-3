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
#define FSST16_TIMEOUT_MS      80U
/* SBUS CH5 低于阈值为 SWA 上拨/张开，高于阈值为下拨/闭合。 */
#define FSST16_CH5_SWITCH_THRESHOLD 1024U
#define GRIPPER_UPDATE_MS      20U

/* PA11 高电平脉宽，单位 µs。按现有舵机标称线性关系限制在 30°～90°
 * （约 833～1500 µs）。上电停在 90° 张开端，下拨减小脉宽到 30° 闭合。 */
#define GRIPPER_MIN_PULSE_US     833
#define GRIPPER_MAX_PULSE_US     1500
#define GRIPPER_START_PULSE_US   1500
/* 速度按每 30 ms 改变的脉宽（µs）表示。20 µs / 30 ms 等效于原来的
 * 60°/s；30 ms 只是速度的计量单位，实际更新由主循环非阻塞调度。 */
#define GRIPPER_OPEN_US_PER_30MS   20
#define GRIPPER_CLOSE_US_PER_30MS  20
/* 从正面观察，预计右侧主动齿轮逆时针为张开。+1 表示脉宽增加时
 * 张开，-1 表示脉宽减少时张开。若两个按键的实际方向相反，可改此处。 */
#define GRIPPER_OPEN_SIGN        (+1)

#if GRIPPER_OPEN_SIGN != 1 && GRIPPER_OPEN_SIGN != -1
#error Invalid gripper direction
#endif
#if GRIPPER_START_PULSE_US < GRIPPER_MIN_PULSE_US || GRIPPER_START_PULSE_US > GRIPPER_MAX_PULSE_US
#error Gripper start pulse outside supported range
#endif
#if GRIPPER_OPEN_US_PER_30MS <= 0 || GRIPPER_CLOSE_US_PER_30MS <= 0
#error Gripper speeds must be positive
#endif
#if FSST16_CH5_SWITCH_THRESHOLD > 2047U
#error Invalid FS-ST16 SBUS channel threshold
#endif
#if GRIPPER_UPDATE_MS == 0U || FSST16_TIMEOUT_MS == 0U
#error Invalid gripper or SBUS timing
#endif

#if CHASSIS_MAX_PWM < 0 || CHASSIS_MAX_PWM > 1000 || CHASSIS_DEADZONE_PCT < 0 || CHASSIS_DEADZONE_PCT >= 100
#error Invalid chassis configuration
#endif
#endif
