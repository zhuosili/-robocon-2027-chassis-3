# ROBOCON 资料索引

## 接线、硬件、通信与考核资料

| 资料 | 位置或来源 | 确认情况 |
| --- | --- | --- |

| 当前代码与接口映射 | `../PROJECT_STATUS.md`、`../work/diandiandian.ioc` | 可查工程配置。实物核对后补充最终接线表、外设型号及供电资料 |
| 当前四轮实物线束 | `四个轮位电机与驱动板连接方式.jpg`、`硬件接线方式.jpg`；用户 2026-12-14 实车点动 | 电机通道 1/2/3/4 对应右前/右后/左前/左后；驱动板 1 A/B 对应右前/右后，驱动板 2 A/B 对应左前/左后。本次轮位结果覆盖 2026-12-01 记录的 3/4 对调映射。横移方向待架空复测。麦轮直径 8 cm |
| PCB 原理图 | `乙组小车板原理图（2）(1).pdf` | 方向脚和 PWM 与实车接线资料一致。实车 STBY 经负责人确认为 5 V，PCB 图标注 3.3 V，PCB 实物供电和轮位待核对 |
| 当前手柄输入 | FS-ST16，经接收机 SBUS 输出接入 USART1（PA10 RX，100000、8E2） | 底盘使用 CH3 控制前后，CH4 在 SWE（CH9）上拨时控制原地转向、下拨时控制平移；CH1、KEY3（CH15）和 KEY4（CH14）均不控制底盘。CH1（右摇杆左右）控制 PA8 旋转底座舵机，左推顺时针、右推逆时针、30% 死区内停止；CH8（SWD）控制 PA11 夹爪舵机；CH2 控制步进升降（约 30% 死区、2500 pulse/s 目标速度）。SBUS 异常时遥控底盘/旋转底座停止、步进减速，夹爪保持当前脉宽 |
| V002 历史轮位 | 项目负责人 2026-11-30 确认，见 V002 备份状态快照 | V002 把驱动板 1 A/B 标作左前/左后、驱动板 2 A/B 标作右后/右前 |
| SBUS 与 ESP32 通信 | SBUS 接收解析在 `../work/Core/Src/sbus.c`；USART1 接收，USART2 保留 ESP32 接口 | SBUS 控制映射见 `../PROJECT_STATUS.md`。ESP32 帧格式和命令表待确认 |
| 电机 4 历史说明 | `../work/MOTOR4_CHECK.txt`，同时包含在初始备份 | 文档明确适用于旧 `motor1234(left)`，所列诊断 HEX 和验证记录沿用其历史归属 |
| MG996R 360 度舵机（旋转底座） | 500 us / 2500 us 为两侧最大速度方向，1500 us 停止；当前由 CH1（右摇杆左右）控制，映射到 PA8 / TIM1_CH1 | `../work/Core/Src/servo.c`、`../work/Core/Inc/servo.h`。实际方向、停止点和速度待实测 |
| 夹爪舵机 | PA11 / TIM1_CH4，由 CH8（SWD）控制；上电 1500 us，833～1500 us（约 30°～90°），20 us/30 ms，异常时保持当前脉宽 | `../work/Core/Src/gripper_servo.c`、`../work/Core/Inc/gripper_servo.h`。实际角度、方向和速度待实测 |

其它信息可以看文件夹Docs

## 历史工程位置

以下目录均在 `C:\Users\ABC20\Desktop\diandiandian`，另有对应同名副本位于 `C:\Users\ABC20\Desktop\ok\diandiandian`。保留原路径，历史副本的开发先后和通过状态以原始证据为准。

| 目录 | 可确认的信息 |
| --- | --- |
| `ps2c - select - 3` | 当前打开的源工程，已作为 V000。与 `ok\diandiandian` 下的同名副本逐项比对，文件和目录一致 |
| `ps2c - select - 2` | 与 V000 的 CubeMX 和 Keil 主文件一致，`control.c` 的逐轴死区不同于 V000 的径向死区 |
| `ps2controldipan - select` | 含 Select 控制和底盘模块，`.ioc` 及底盘、电机源码与 V000 有差异 |
| `ps2controldipan` | 含 PS2 底盘控制，`.ioc`、Keil 工程和主程序与 V000 有差异 |
| `motor1`、`motor1234(forward)`、`motor1234(left)` | 电机试验副本。主程序各异，左移副本还包含不同的 CubeMX 配置 |

资料得到确认后，补记来源、日期、适用工程或赛事版本，以及相关接口改动。提供实测证据时，同时更新项目状态。
