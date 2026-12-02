# ROBOCON 电控项目状态

## 当前版本与最近变更

- 当前版本 `V001`，日期 2026-11-29。开发入口 `Current/MDK-ARM/diandiandian.uvprojx`，对应备份位于 `Backup/V001_电机4方向映射/`。
- 按保留 2026-11-28 原理图接线的要求，修正电机 4 左前轮的方向输入顺序。改动前已确认 `Backup/V000_初始工程/` 的 1,008 个工程文件及 159 个子目录与 `Current/` 逐项一致，文件和状态快照的 SHA-256 一致。
- V000 基线来自 `C:\Users\ABC20\Desktop\diandiandian\ps2c - select - 3`。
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
| 电机 4 左前 | U4 B 路 BIN1 = PB5，BIN2 = PB4，PWM PB0 / TIM3_CH3 | `Core/Src/motor.c`、`Core/Src/tim.c`、2026-11-28 原理图 |
| 底盘控制 | 电机 PWM 配置约 10 kHz。方向反转开关依次为 0、1、1、0，待逐轮校准。换向等待 100 ms | `Core/Src/tim.c`、`Core/Src/motor.c` |
| PS2 手动模式 | 中心值 128、径向死区 10%、连续 3 帧回中、有效帧超时 50 ms、占空比上限 50% | `Core/Src/control.c` |
| 舵机接口 | PA8 / TIM1_CH1、PA11 / TIM1_CH4 | `diandiandian.ioc`、`Core/Src/tim.c` |
| 步进接口 | PA1 / TIM2_CH2 为 STEP，PA15 为 DIR | `diandiandian.ioc`、`Docs/README.md` |
| ESP32 预留 | USART2，PA2 TX、PA3 RX，115200，8N1 | `Core/Src/usart.c`、`Docs/README.md` |
| I2C2 | PB10 SCL、PB11 SDA，100 kHz | `diandiandian.ioc`、`Core/Src/i2c.c` |

团队接口说明记录了驱动板 1 的方向接口由 PA7 调整到 PB3，PWM 由 PA3 调整到 PB6。当前工程中 PB3 是电机 2 的方向引脚，PB6 是电机 1 的 PWM。驱动板端子、轮位、供电和接地均待实物确认。

电机 4 的历史试验说明 `MOTOR4_CHECK.txt` 将 PB4 记为 BIN1、PB5 记为 BIN2，适用于旧 `motor1234(left)` 副本。V001 以新版原理图为接线依据。逻辑正向时 PB5 高、PB4 低，逻辑反向时 PB5 低、PB4 高，停车时两脚高、PWM 为零。

## 功能与验证

| 项目 | 开发状态 | 编译已通过 | 软件测试已通过 | 硬件实测已通过 |
| --- | --- | --- | --- | --- |
| PS2 轮询及模拟帧解析 | 代码已编写 | V001 | 待确认 | 待确认 |
| 手动底盘混控、单轮驱动和换向等待 | 电机 4 方向输入顺序已按新版图纸修正 | V001 | V001，模拟 GPIO 和定时器验证了底盘前进、左移、停车，四路方向及占空比，电机 4 的 100 ms 换向等待，以及 TIM3 两通道独立性 | 待确认 |
| 启动停止、Select 停车、无效帧与超时停车 | 代码已编写 | V001 | V001 验证了启动零占空比和底盘停车，Select、无效帧和超时停车待确认 | 待确认 |
| 舵机、步进电机动作和 ESP32 通信协议 | 尚未开发应用逻辑，已有外设初始化 | V001 的初始化代码通过编译 | 待实现 | 待实现 |
| 自动模式驱动与赛题流程 | 尚未开发 | 待实现 | 待实现 | 待实现 |

- V001 在 `Current` 中通过 Keil MDK 5.43 全量构建，ArmClang 6.24，0 错误、0 警告。链接器统计 Flash 13,140 B / 64 KiB，RAM 2,176 B / 20 KiB。构建日志见 `MDK-ARM/diandiandian/build-V001.log`，详细包信息和内存见同目录 `diandiandian.build_log.htm` 和 `diandiandian.map`。
- V001 软件验证在 Windows 上用 TinyCC 0.9.27 编译实际 `motor.c` 和 `chassis.c`，用模拟 HAL 记录 GPIO 电平和定时器通道占空比。以 V000 源码运行同一测试复现了新版图纸下的电机 4 正向电平差异。未上电或烧录，板载电平和轮向待实测。
- `CONTROL_RECEIVER_LINK_VERIFIED` 在源码中默认值为 `1`，实际接收机在射频失联及重连时的行为仍待核对。自动模式驱动须等待安全保护通过验证。旧副本的 `MOTOR4_CHECK.txt` 及诊断产物保留原样，适用范围见 `Docs/README.md`。

## Keil 迁移检查

- 初始归档时，两份副本各有 28 个 `.uvprojx` 源文件引用、28 个 `.uvoptx` 文件引用、5 个头文件搜索目录，全部通过相对路径解析。V001 的 `.ioc`、`.uvprojx`、`.uvoptx` 与 V000 的 SHA-256 一致。
- `MDK-ARM/diandiandian.uvguix.ABC20` 中的 `LastAddFilePath` 仍指向 `C:\Users\ABC20\Desktop\diandiandian\motor1234(left)\MDK-ARM`。它记录 Keil 上次添加文件的位置，当前源码、头文件和输出配置均使用副本内相对路径。
- V001 构建实际使用 ArmClang 6.24、Keil STM32F1xx_DFP 2.4.1 和 ARM CMSIS 6.4.0。工程 RTE 元数据仍记录 ARM CMSIS 4.5.0，实际解析版本见 V001 构建日志。
- Keil 工程设置启用了调试前更新 Flash。路径核查使用文件读取。后续只做编译检查时使用构建入口。

## 待确认与下一步

1. 确认实物接线与新版图纸一致，重点核对 U4 的 PB5 → BIN1、PB4 → BIN2、PB0 → PWMB，以及四轮编号和方向。
2. 上板验证前确认前次图纸检查发现的 C18 极性和 TB6612 逻辑供电。补齐手动控制、实际轮向和手柄失联停车验证。
3. 向队友确认 ESP32 通信协议、舵机和步进控制需求，以及适用的考核规则版本。把确认后的资料登记到 `Docs/README.md`。
