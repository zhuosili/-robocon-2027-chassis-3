# -robocon-2027-chassis-3

神秘乙组电控组

加油加油

本仓库维护基于 STM32F103C8T6 的四轮 X 型麦克纳姆轮底盘。当前固件使用 FS-ST16 遥控器与 SBUS 接收机：CH3 控制底盘前后，CH4 根据 SWE（CH9）控制原地转向或左右平移；CH1 控制旋转底座舵机，不控制底盘。CH8（SWD）控制夹爪舵机，CH2 控制步进升降。正式固件工程在 [robocon/work/](robocon/work/)。

## 手柄控制

| 输入 | 功能 |
| --- | --- |
| FS-ST16 左摇杆上下（CH3） | 底盘前进/后退 |
| FS-ST16 左摇杆左右（CH4） | SWE 上拨时原地左转/右转，下拨时左移/右移 |
| FS-ST16 右摇杆左右（CH1） | 旋转底座舵机：左推沿用原 SWC 上推的顺时针输出，右推逆时针，30% 死区内停止 |
| FS-ST16 右摇杆上下（CH2） | 步进电机升降，约 30% 死区内目标停止，推出死区后目标速度为 2500 pulse/s |
| FS-ST16 SWB（CH6） | PA9 传送带舵机：上推顺时针前送，下推逆时针回送，中位停止；实物待验证 |
| FS-ST16 SWC（CH7） | 不再控制旋转底座舵机 |
| FS-ST16 SWD（CH8） | 夹爪舵机张开/闭合，脉宽限制在约 30°～90° |
| FS-ST16 SWE（CH9） | 遥控底盘模式：上拨转向，下拨平移；立即切换 |

底盘 CH3 前后轴使用 10% 死区、CH4 横轴使用 20% 死区，超出各自死区即按固定 60% PWM 输出，不随推杆幅度变化；平移可与前后运动混控。ESP32 视觉模式的底盘输出仍为 40%。有效帧到达即可驱动，无需回中解锁。无有效帧达到 50 ms 或接收机报告 failsafe/帧丢失时，遥控底盘、旋转底座舵机和传送带舵机停止，步进目标回中并平滑减速，夹爪保持当前位置。接口与时序见 [FS-ST16/SBUS 协议](Docs/FS-ST16-SBUS.md)。

## ESP32 视觉模式

SWF（CH10）拨到高位进入 ESP32 模式：底盘由 ESP32 通过 USART2 发来的 `L/R/F` 指令控制（固定 40%），底座、传送带及步进停止，夹爪仍可由 CH8 控制；KEY2（CH12）触发拍照识别。详见 [FS-ST16/SBUS 协议](Docs/FS-ST16-SBUS.md)。

## 目录

| 路径 | 用途 |
| --- | --- |
| [robocon/work/](robocon/work/) | 正式固件工程，包含应用代码、HAL/CMSIS、CubeMX 配置、Keil 工程和 HEX |
| [robocon/Docs/](robocon/Docs/) | 团队过程资料与历史接口说明 |
| [AGENTS.md](AGENTS.md) | 团队协作和 AI 辅助开发约定 |
| [CHANGELOG.md](CHANGELOG.md) | 仓库变更记录 |
| [PROJECT_STATUS.md](PROJECT_STATUS.md) | 当前功能状态、验证证据和待验证项 |
| [Docs/](Docs/) | [硬件资料](Docs/Hardware.md)、[接线和引脚](Docs/Wiring.md)、[FS-ST16/SBUS 协议](Docs/FS-ST16-SBUS.md) |
| [具体信息.md](具体信息.md)、[具体信息.assets/](具体信息.assets/) | 原始需求、历史 PS2 需求留档和电机参数图 |

## 开发方式

1. 在 Keil MDK v5 中打开 [diandiandian.uvprojx](robocon/work/MDK-ARM/diandiandian.uvprojx)，选择 `diandiandian` 目标。当前工程配置使用 ARM Compiler 6。
2. STM32CubeMX 配置入口为 [diandiandian.ioc](robocon/work/diandiandian.ioc)。
3. 编译输出 HEX 位于 `robocon/work/MDK-ARM/diandiandian/diandiandian.hex`，构建会覆盖该文件。仓库中的 HEX 可能是旧产物，烧录前请先按当前源码重新编译确认。
4. 使用 ST-Link 烧录前，先在 Keil 中确认 SWD 能连接目标。烧录和实车测试由团队统一安排。

可调参数主要位于 [control.c](robocon/work/Core/Src/control.c)、[motor.c](robocon/work/Core/Src/motor.c)、[servo.h](robocon/work/Core/Inc/servo.h)、[gripper_servo.h](robocon/work/Core/Inc/gripper_servo.h) 和 [stepper.h](robocon/work/Core/Inc/stepper.h)，底盘混控在 [chassis.c](robocon/work/Core/Src/chassis.c)。协作时可从 `1` 分支建立任务分支，完成后在变更记录中注明影响范围和验证结果。
