# ROBOCON 电控项目状态

## 当前版本与最近变更

- 当前版本 `V002`，日期 2026-11-30。开发入口 `Current/MDK-ARM/diandiandian.uvprojx`，对应备份位于 `Backup/V002_PS2底盘方向修正/`。
- V002 按项目负责人最后确认的外接线束修正底盘混控轮位。修改前已核对 V001 的完整工程和状态快照。差异仅为 Keil 界面文件和生成的构建日志。
- 按保留 2026-11-28 原理图接线的要求，修正电机 4 左前轮的方向输入顺序。改动前已确认 `Backup/V000_初始工程/` 的 1,008 个工程文件及 159 个子目录与 `Current/` 逐项一致，文件和状态快照的 SHA-256 一致。
- V000 基线来自 `C:\Users\ABC20\Desktop\diandiandian\ps2c - select - 3`。
- 当前 `control.c` 采用径向摇杆死区，旁边的 `ps2c - select - 2` 副本采用逐轴死区。两份工程留在各自的原路径。

## 接口与关键参数

四轮对应关系以项目负责人于 2026-11-30 确认的 STM32 核心板与外接驱动线束为准。滚子布局、单轮机械方向和手柄轴读数待架空复核。

| 对象 | 当前工程记录 | 证据 |
| --- | --- | --- |
| STM32 | STM32F103C8T6，LQFP48，系统时钟 72 MHz，APB1 36 MHz，SWD 为 PA13/PA14 | `diandiandian.ioc`、`Core/Src/main.c` |
| PS2 | PB12 CLK、PB13 ATT、PB14 CMD、PB15 DAT。轮询 10 ms，配置重试 250 ms，半时钟 5 µs，字节间隔 20 µs | `Core/Inc/main.h`、`Core/Src/ps2.c` |
| 电机 1 左前 | 驱动板 1 A，AIN1/AIN2 为 PA5/PA4，PWM PB6 / TIM4_CH1 | 实物线束确认、`Core/Src/motor.c` |
| 电机 2 左后 | 驱动板 1 B，BIN1/BIN2 为 PA6/PB3，PWM PB1 / TIM3_CH4 | 实物线束确认、`Core/Src/motor.c`、`Core/Inc/main.h` |
| 电机 3 右后 | 驱动板 2 A，AIN1/AIN2 为 PB7/PB8，PWM PB9 / TIM4_CH4 | 实物线束确认、`Core/Src/motor.c` |
| 电机 4 右前 | 驱动板 2 B，BIN1/BIN2 为 PB5/PB4，PWM PB0 / TIM3_CH3 | 实物线束确认、`Core/Src/motor.c` |
| 底盘控制 | 按 1 至 4 分发混控。PWM 约 10 kHz，换向等待 100 ms。独立反转开关沿用 0、1、1、0，待逐轮校准 | `Core/Src/chassis.c`、`Core/Src/motor.c`、`Core/Src/tim.c` |
| PS2 手动模式 | 中心值 128、径向死区 10%、连续 3 帧回中、有效帧超时 50 ms、占空比上限 50% | `Core/Src/control.c` |
| 舵机接口 | PA8 / TIM1_CH1、PA11 / TIM1_CH4 | `diandiandian.ioc`、`Core/Src/tim.c` |
| 步进接口 | PA1 / TIM2_CH2 为 STEP，PA15 为 DIR | `diandiandian.ioc`、`Docs/README.md` |
| ESP32 预留 | USART2，PA2 TX、PA3 RX，115200，8N1 | `Core/Src/usart.c`、`Docs/README.md` |
| I2C2 | PB10 SCL、PB11 SDA，100 kHz | `diandiandian.ioc`、`Core/Src/i2c.c` |

团队接口说明记录了驱动板 1 的 BIN2 从 PA7 调整到 PB3，PWMA 从 PA3 调整到 PB6，和当前工程一致。旧原理图与 V001 状态表把驱动板 1 记为右侧、驱动板 2 记为左侧。V002 用于上表所列的外接线束。自制 PCB 的轮位和供电需独立确认。

电机 4 的历史试验说明 `MOTOR4_CHECK.txt` 将 PB4 记为 BIN1、PB5 记为 BIN2，适用于旧 `motor1234(left)` 副本。V001 和 V002 按 `PB5 → BIN1`、`PB4 → BIN2` 输出。PS2 轴符号沿用 `F = -ly`、`L = -lx`、`R = rx` 的方向约定，其中各轴值先做回中归一化与死区处理。

## 功能与验证

| 项目 | 开发状态 | 编译已通过 | 软件测试已通过 | 硬件实测已通过 |
| --- | --- | --- | --- | --- |
| PS2 轮询及模拟帧解析 | 代码已编写 | V002 | V002 向控制层注入帧事件及轴值，线上收发和帧解析待验证 | 原始轴读数待采集 |
| 手动底盘混控、单轮驱动和换向等待 | V002 按实物轮位修正混控 | V002 | V002 验证六种纯方向、组合限幅、四路独立 PWM 和 100 ms 换向等待 | 团队反馈 V001 四轮可转。V002 逐轮校准与车身动作待复测 |
| 启动停止、SELECT 停车、无效帧与超时停车 | 代码已编写 | V002 | V002 验证启动制动、三帧回中解锁条件、径向死区、回中和 SELECT 停车、无效帧与 50 ms 超时停车 | V002 待实测，尤其是无线失联及重连 |
| 舵机、步进电机动作和 ESP32 通信协议 | 尚未开发应用逻辑，已有外设初始化 | V002 的初始化代码通过编译 | 待实现 | 待实现 |
| 自动模式驱动与赛题流程 | 尚未开发 | 待实现 | 待实现 | 待实现 |

- V001 在 `Current` 中通过 Keil MDK 5.43 全量构建，ArmClang 6.24，0 错误、0 警告。链接器统计 Flash 13,140 B / 64 KiB，RAM 2,176 B / 20 KiB。构建日志见 `MDK-ARM/diandiandian/build-V001.log`，详细包信息和内存见同目录 `diandiandian.build_log.htm` 和 `diandiandian.map`。
- V001 软件验证在 Windows 上用 TinyCC 0.9.27 编译实际 `motor.c` 和 `chassis.c`，用模拟 HAL 记录 GPIO 电平和定时器通道占空比。以 V000 源码运行同一测试复现了新版图纸下的电机 4 正向电平差异。该次验证为软件模拟。2026-11-30，V001 在替换的 STM32 核心板通过 Keil 烧录校验。
- V002 在 `Current` 中用 Keil MDK 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量编译，0 错误、0 警告。Flash 13,140 B / 64 KiB，RAM 2,176 B / 20 KiB。见 `MDK-ARM/diandiandian/build-V002.log` 和 `diandiandian.map`。
- V002 软件回归在 Windows 用 TinyCC 0.9.27 编译实际 `control.c`、`chassis.c` 和 `motor.c`，用模拟 GPIO、定时器和时钟输入测试，25 项检查全通过。用 V001 源码对照复现了与新轮位相关的 6 项断言差异。见 `MDK-ARM/diandiandian/test-V002.log`。
- `CONTROL_RECEIVER_LINK_VERIFIED` 在源码中默认值为 `1`，实际接收机在射频失联及重连时的行为仍待核对。自动模式驱动须等待安全保护通过验证。旧副本的 `MOTOR4_CHECK.txt` 及诊断产物保留原样，适用范围见 `Docs/README.md`。

## Keil 迁移检查

- 初始归档时，两份副本各有 28 个 `.uvprojx` 源文件引用、28 个 `.uvoptx` 文件引用、5 个头文件搜索目录，全部通过相对路径解析。V001 的 `.ioc`、`.uvprojx`、`.uvoptx` 与 V000 的 SHA-256 一致。
- `MDK-ARM/diandiandian.uvguix.ABC20` 中的 `LastAddFilePath` 仍指向 `C:\Users\ABC20\Desktop\diandiandian\motor1234(left)\MDK-ARM`。它记录 Keil 上次添加文件的位置，当前源码、头文件和输出配置均使用副本内相对路径。
- V001 构建实际使用 ArmClang 6.24、Keil STM32F1xx_DFP 2.4.1 和 ARM CMSIS 6.4.0。工程 RTE 元数据仍记录 ARM CMSIS 4.5.0，实际解析版本见 V001 构建日志。
- Keil 工程设置启用了调试前更新 Flash。路径核查使用文件读取。后续只做编译检查时使用构建入口。

## 待确认与下一步

1. 隔离电机驱动动力，用 Keil Watch 记录回中、左摇杆向前和向左、右摇杆向左时 `ps2_watch` 的 `ly/lx/rx`，以有效帧确认三根轴的方向。
2. 按架空逐轮、四轮前后、左右平移、左右原地旋转、回中和 SELECT 停车的顺序验收 V002。逐轮确认编号与机械前进方向，尤其核查 1 号左前、3 号右后。横移前核对滚子布局，另做无线失联和重连测试。
3. 自制 PCB 上电验证前确认 C18 极性、TB6612 供电和实物轮位。ESP32 通信协议、舵机与步进需求和考核规则版本待确认。
