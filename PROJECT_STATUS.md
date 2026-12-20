# 项目状态

正式固件工程为 `robocon/work/`，当前方案使用 FS-ST16 遥控器通过 SBUS 控制底盘、旋转底座舵机、夹爪舵机和步进升降。本页依据当前分支 `2` 的源码与配置整理；早期 V000～V007 与 PS2 方案的过程记录保留在 Git 历史中；历史需求 [具体信息.md](具体信息.md) 中的 PS2 描述仅作留档。

## 已实现

| 功能 | 现状及证据 |
| --- | --- |
| FS-ST16 SBUS 接收 | USART1 PA10 RX，100000 baud、8E2，中断接收 25 字节 SBUS 帧并解析 16 路 11-bit 通道。见 [sbus.c](robocon/work/Core/Src/sbus.c)、[usart.c](robocon/work/Core/Src/usart.c) 和 [stm32f1xx_it.c](robocon/work/Core/Src/stm32f1xx_it.c)。 |
| 底盘控制与混控 | 左摇杆上下 CH3 控制前后（10% 死区），左右 CH4（20% 死区）在 SWE（CH9）上拨时控制原地转向、下拨时控制左右平移，立即切换；CH1 不控制底盘。归一化范围 172/992/1811，遥控模式 PWM 上限 60%。见 [control.c](robocon/work/Core/Src/control.c) 和 [chassis.c](robocon/work/Core/Src/chassis.c)。 |
| 四轮 PWM 开环驱动 | 四轮按实车轮位 1/2/3/4 = 右前/右后/左前/左后映射，约 10 kHz PWM，反向等待 100 ms；各轮电气反向参数集中在电机表。见 [motor.c](robocon/work/Core/Src/motor.c) 和 [tim.c](robocon/work/Core/Src/tim.c)。 |
| 旋转底座舵机控制 | 右摇杆左右（SBUS CH1）控制 PA8 / TIM1_CH1 的 360° 连续旋转舵机：左推沿用原 SWC 上推的顺时针输出，右推逆时针，30% 死区内停止；停止脉宽 1500 us，两侧最大 500/2500 us，目标速度指令 100%。新死区实车表现待验证。见 [control.c](robocon/work/Core/Src/control.c)、[servo.c](robocon/work/Core/Src/servo.c) 和 [servo.h](robocon/work/Core/Inc/servo.h)。 |
| 传送带舵机控制 | SWB（SBUS CH6）控制 PA9 / TIM1_CH2 的 360° 连续旋转舵机：上推 2500 us 顺时针前送、下推 500 us 逆时针回送、中位 1500 us 停止；无有效帧、帧丢失、failsafe 或视觉模式时输出停止脉宽。代码已修改，PA9 波形、方向和中位停止待实物验证。 |
| 夹爪舵机控制 | SWD（SBUS CH8）控制 PA11 / TIM1_CH4 位置舵机：CH8 低于 1024 张开、高于 1024 闭合、等于 1024 保持；上电 1500 us（约 90° 张开端），限制 833～1500 us（约 30°～90°），开合速度 20 us/30 ms，异常时保持当前脉宽。见 [gripper_servo.c](robocon/work/Core/Src/gripper_servo.c)、[gripper_servo.h](robocon/work/Core/Inc/gripper_servo.h) 和 [main.c](robocon/work/Core/Src/main.c)。 |
| 步进升降控制 | CH2（右摇杆上下）经 `Stepper_SetSbusChannel()` 控制 DRV8825 丝杆步进：PA1 / TIM2_CH2 输出 STEP，PA15 输出 DIR；中位 ±246（约 30%）为死区，目标速度 2500 pulse/s、加速度 4000 pulse/s²、DIR 建立时间 1 ms，`STEPPER_DIR_INVERT = 0`。新速度实车表现待验证。见 [stepper.c](robocon/work/Core/Src/stepper.c)、[stepper.h](robocon/work/Core/Inc/stepper.h)、[control.c](robocon/work/Core/Src/control.c)、[main.c](robocon/work/Core/Src/main.c) 和 [tim.c](robocon/work/Core/Src/tim.c)。 |
| 失联与异常保护 | 超过 50 ms 无有效帧，或 SBUS 报告帧丢失/failsafe 时，底盘停止、旋转底座舵机回停止脉宽，步进目标速度置中并由 `Stepper_Update()` 平滑减速；夹爪在无有效帧、丢帧、failsafe 或超过 80 ms 时保持当前脉宽。有效帧恢复后底盘、步进、传送带直接跟随各自通道。见 [control.c](robocon/work/Core/Src/control.c)、[gripper_servo.c](robocon/work/Core/Src/gripper_servo.c) 和 [sbus.c](robocon/work/Core/Src/sbus.c)。 |
| ESP32 视觉模式 | SWF（CH10）高位进入 ESP32 模式（连续 3 帧确认），底盘仅响应 USART2（PA2/PA3，115200 8N1）收到的 `L/R/F` 行指令（固定 40%，300 ms 超时；与遥控模式的 60% 限幅分开），夹爪仍独立响应有效的 CH8；每 250 ms 发送心跳 `hi`，CH12 大于 1024 时发送 `tp` 并暂停心跳直至收到 `OK`。见 [Chassis_Command.c](robocon/work/Core/Src/Chassis_Command.c)、[control.c](robocon/work/Core/Src/control.c) 和 [main.c](robocon/work/Core/Src/main.c)。Keil 构建通过，上板**待验证**。 |
| 工程与文档 | 旧 `xinban/` PS2 工程已从工作区移除，Git 历史保留；正式固件只保留 `robocon/work/` 的 FS-ST16 方案。 |

## 验证状态

| 项目 | 当前记录 |
| --- | --- |
| Keil 构建 | 2026-12-20 SWE 平移模式隔离完整构建：0 错误、87 警告，Code=14,842 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,284 B、RAM=2,288 B。新 HEX：[diandiandian-branch2-swe-strafe-20261220-1300.hex](robocon/work/MDK-ARM/diandiandian/diandiandian-branch2-swe-strafe-20261220-1300.hex)；工作区已有 HEX 未覆盖。 |
| 夹爪通道修改 | 源码、注释和当前说明已由 SWA（CH5）改为 SWD（CH8）；CH5 不再参与夹爪控制，原始值阈值 1024 与开合参数保持不变。Keil 构建通过，SWD 实际通道值、开合方向与角度、速度及失联保持**待实车验证**。 |
| 右摇杆及步进软件测试 | 使用真实控制和步进代码、模拟外设的主机测试通过：CH1/CH2 死区边界、步进方向及 2500 pulse/s 目标频率、failsafe/超时减速停车及恢复。新速度实物表现待验证。 |
| 传送带舵机代码 | 据用户反馈 PA9 此前已损坏，现按要求改回 PA9/TIM1_CH2 测试；PWM 脉宽、正反方向、中位及失联停车**待验证**。 |
| FS-ST16 底盘与舵机实车测试 | 历史记录称用户在 2026-12-14 报告本轮测试通过；具体测试用例和失联/failsafe 专项覆盖范围未提供，**待确认**。 |
| 上一版 CH1 舵机映射 | 用户于 2026-12-20 反馈“一切正常”；具体测试范围未提供。新死区和步进速度不包含在该反馈中，待验证。 |
| 100% 舵机速度指令 | 已随当前版本重新编译；实际转速与方向**待实车验证**。 |
| 手动底盘输入 | CH3 前后（10% 死区）、CH4 按 SWE 切换原地转向/平移（20% 死区）；KEY3/KEY4 不控制底盘，PWM 限幅为 60%。真实控制与混控代码的主机模拟测试覆盖模式切换、混控、失联及视觉模式隔离；SWE 电平、平移方向和实际输出**待实车验证**。 |
| 失联与恢复 | 需要在架空状态验证接收机断电/失联、failsafe、50 ms 超时、有效帧恢复后直接跟随，以及同时停止底盘/旋转底座舵机和步进；夹爪应保持当前脉宽，失联恢复后从正常步长继续。 |
| 旋转底座舵机机械与供电 | CH1 左右操作、中位死区及失联停车，PA8 的 50 Hz 输出、500/1500/2500 us 脉宽、实物旋转方向和外部 5 V 共地供电**待实物核对**。 |
| 夹爪舵机机械与供电 | PA11 的 50 Hz 输出、833/1500 us 端点、约 30°～90° 角度、SWD（CH8）开合方向与响应、20 us/30 ms 速度、失联保持及外部 5 V 共地供电**待实物验证**。 |
| 步进升降实车测试 | 用户反馈 3000 pulse/s 版本有丢步；2500 pulse/s 版本需在架空或卸荷状态验证上下方向、死区、丢步情况、失联/failsafe 减速停车、DRV8825 细分、限流和温升。 |

## 待开发与待确认

- ESP32 视觉模式已接入（见上表），实车联调待验证；`Chassis_Command_Poll()` 每次主循环最多阻塞 1 ms，ESP32 高速连发指令时 USART2 轮询接收存在丢字节风险，待实测。
- 用户反馈临时 SWC 同控诊断版交叉接线时，连接 PA8 的舵机转动、连接 PB14 的舵机不转；PB14 波形及原因待排查。PA9 损坏为用户反馈。
- 根据用户要求已移除 I2C2 应用初始化，PB10/PB11 不再配置为 I2C2；外接 I2C2 设备不可使用。
- 本次合并来自 `所有分支/servo-jiazhua` 的 FS-ST16 夹爪代码，复用当前 `sbus.c`，未引入 PS2 或旧 `fsst16_sbus`；已完成 Keil 编译，未进行烧录或实车测试。
