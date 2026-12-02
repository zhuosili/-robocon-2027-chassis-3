# ROBOCON 电控项目状态

## 当前版本与最近变更

- 当前版本 `V000`，归档日期 2026-11-25。开发入口 `Current/MDK-ARM/diandiandian.uvprojx`，备份位于 `Backup/V000_初始工程/`。
- 基线来自 `C:\Users\ABC20\Desktop\diandiandian\ps2c - select - 3`。本次创建工程副本、状态快照和资料索引。两份副本均与源工程的 1,008 个文件及 159 个子目录逐项比对，工程文件的 SHA-256 一致。
- 当前 `control.c` 采用径向摇杆死区，旁边的 `ps2c - select - 2` 副本采用逐轴死区。两份工程留在各自的原路径。

## 接口与关键参数

以下为工程配置及源码中的预期映射。板上器件型号、实物接线和电源待队友确认。

| 对象 | 当前工程记录 | 证据 |
| --- | --- | --- |
| STM32 | STM32F103C8T6，LQFP48，系统时钟 72 MHz，APB1 36 MHz，SWD 为 PA13/PA14 | `diandiandian.ioc`、`Core/Src/main.c` |
| PS2 | PB12 CLK、PB13 ATT、PB14 CMD、PB15 DAT。轮询 10 ms，配置重试 250 ms，半时钟 5 µs，字节间隔 20 µs | `Core/Inc/main.h`、`Core/Src/ps2.c` |
| 电机 1 右前 | 方向 PA5/PA4，PWM PB6 / TIM4_CH1 | `Core/Src/motor.c`、`Core/Src/tim.c` |
| 电机 2 右后 | 方向 PA6/PB3，PWM PB1 / TIM3_CH4 | `Core/Src/motor.c`、`Core/Inc/main.h` |
| 电机 3 左后 | 方向 PB7/PB8，PWM PB9 / TIM4_CH4 | `Core/Src/motor.c`、`Core/Src/tim.c` |
| 电机 4 左前 | 方向 PB4/PB5，PWM PB0 / TIM3_CH3 | `Core/Src/motor.c`、`Core/Src/tim.c` |
| 底盘控制 | 电机 PWM 配置约 10 kHz。方向反转开关依次为 0、1、1、0，待逐轮校准。换向等待 100 ms | `Core/Src/tim.c`、`Core/Src/motor.c` |
| PS2 手动模式 | 中心值 128、径向死区 10%、连续 3 帧回中、有效帧超时 50 ms、占空比上限 50% | `Core/Src/control.c` |
| 舵机接口 | PA8 / TIM1_CH1、PA11 / TIM1_CH4 | `diandiandian.ioc`、`Core/Src/tim.c` |
| 步进接口 | PA1 / TIM2_CH2 为 STEP，PA15 为 DIR | `diandiandian.ioc`、`Docs/README.md` |
| ESP32 预留 | USART2，PA2 TX、PA3 RX，115200，8N1 | `Core/Src/usart.c`、`Docs/README.md` |
| I2C2 | PB10 SCL、PB11 SDA，100 kHz | `diandiandian.ioc`、`Core/Src/i2c.c` |

团队接口说明记录了驱动板 1 的方向接口由 PA7 调整到 PB3，PWM 由 PA3 调整到 PB6。当前工程中 PB3 是电机 2 的方向引脚，PB6 是电机 1 的 PWM。驱动板端子、轮位、供电和接地均待实物确认。

## 功能与验证

| 项目 | 开发状态 | 编译已通过 | 软件测试已通过 | 硬件实测已通过 |
| --- | --- | --- | --- | --- |
| PS2 轮询及模拟帧解析 | 代码已编写 | 工程有历史成功日志，副本待复编 | 无可核对记录 | 无可核对记录 |
| 手动底盘混控、单轮驱动和换向等待 | 代码已编写 | 同上 | 无可核对记录 | 无可核对记录 |
| 启动停止、Select 停车、无效帧与超时停车 | 代码已编写 | 同上 | 无可核对记录 | 无可核对记录 |
| 舵机、步进电机动作和 ESP32 通信协议 | 尚未开发应用逻辑，已有外设初始化 | 待实现 | 待实现 | 待实现 |
| 自动模式驱动与赛题流程 | 尚未开发 | 待实现 | 待实现 | 待实现 |

- 本次检查了源码、配置、文件完整性和 Keil 路径。没有重新编译、运行软件测试或烧录。
- 最近可核对的历史编译记录见 `MDK-ARM/diandiandian/diandiandian.build_log.htm`，文件时间为 2026-11-25 12:05，记录原路径上的构建结果为 0 错误、0 警告。同目录历史 `diandiandian.map` 文件时间为 11:44，记录 ROM 13,140 B、RAM 2,176 B。日志缺少源码哈希，迁移后的 `V000` 尚未复编。尚无可以确认通过的软件或硬件验证版本。
- `CONTROL_RECEIVER_LINK_VERIFIED` 在源码中默认值为 `1`，实际接收机在射频失联及重连时的行为仍待核对。自动模式驱动须等待安全保护通过验证。旧副本的 `MOTOR4_CHECK.txt` 及诊断产物保留原样，适用范围见 `Docs/README.md`。

## Keil 迁移检查

- 两份副本各有 28 个 `.uvprojx` 源文件引用、28 个 `.uvoptx` 文件引用、5 个头文件搜索目录，全部通过相对路径解析。输出位于各自工程的 `MDK-ARM/diandiandian/`。`.ioc`、`.mxproject`、HAL、CMSIS 和 RTE 工程内文件均已复制。
- `MDK-ARM/diandiandian.uvguix.ABC20` 中的 `LastAddFilePath` 仍指向 `C:\Users\ABC20\Desktop\diandiandian\motor1234(left)\MDK-ARM`。它记录 Keil 上次添加文件的位置，当前源码、头文件和输出配置均使用副本内相对路径。
- 工程要求 ArmClang 6.24 及 Keil STM32F1xx_DFP 2.4.1，本机已找到编译器和历史日志所用的设备包。工程 RTE 元数据记录 ARM CMSIS 4.5.0，历史日志实际用 6.4.0。已找到本机 6.4.0 的头文件，4.5.0 在该安装目录下未找到，需以首次授权的迁移复编确认实际选择的组件版本。
- Keil 工程设置启用了调试前更新 Flash。路径核查使用文件读取。后续只做编译检查时使用构建入口。

## 待确认与下一步

1. 确认控制板、驱动板、接收机、电源和实物接口，核对 PB3、PB6、PB0 以及四轮编号和方向。
2. 在 `Current` 中用 Keil 复编，记录实际解析的包版本、编译结果和内存占用。补齐手动控制及安全保护的验证记录。
3. 向队友确认 ESP32 通信协议、舵机和步进控制需求，以及适用的考核规则版本。把确认后的资料登记到 `Docs/README.md`。
