# ROBOCON 电控项目状态

## 当前版本与最近变更

- 当前版本 `V007`，日期 2026-12-07。开发入口 `work/MDK-ARM/diandiandian.uvprojx`；开发前快照位于本地 `Backup/V007_底盘舵机1/`，未纳入本次提交。
- 2026-12-14 按用户要求将舵机速度指令从 50% 调到 100%（最大脉宽指令）；用户报告 50% 时实测约 8°/s。100°/s 是否可达尚未确认，需在实际负载下复测；本次 Keil 编译和硬件验证待进行。
- 当前未发布改动将底盘输入切换为 FS-ST16 接收机的 SBUS/USART1；PS2 驱动与 GPIO 已从正式工程移除。舵机改由 SBUS CH7（SWC）控制：前推顺时针、后推逆时针、中位停止；接收机失联或 failsafe 时也停止。
- V007 在 PA8 / TIM1_CH1 上增加 360 度舵机控制模块。历史 PS2 十字键舵机控制已移除；当前通过 SBUS CH7 控制，速度指令 100%。500 us / 2500 us 为两侧最大速度方向，1500 us 为停止；实际方向和速度仍需实测校准。
- V006 为 `control.c`、`chassis.c` 和 `motor.c` 添加中文注释，说明摇杆、混控、轮位、刹车和换向逻辑。沿用 V005 的控制逻辑、引脚与 Keil 配置。全量构建生成的 HEX 与 V005 基线哈希一致。
- V006 为 `control.c`、`chassis.c` 和 `motor.c` 添加中文注释，说明摇杆、混控、轮位、刹车和换向逻辑。沿用 V005 的控制逻辑、引脚与 Keil 配置。全量构建生成的 HEX 与 V005 基线哈希一致。
- V005 封存添加中文注释前的完整 `Current`。相对 V004，`motor.c` 首行多一个空格，Keil 项目 `Ir2Chk` 由 0 变为 1，ST-LINK 调试选项和 `EnableFlashSeq` 有变化，另有 Keil 界面文件和构建产物差异。V005 沿用 V004 的最近编译和软件测试证据，既有 HEX 与 V004 驱动版哈希一致。
- 现场带教确认当前 PS2 接收机核验通过、实车供电安全。V004 将 `CONTROL_RECEIVER_LINK_VERIFIED` 默认值由 0 改为 1。正常连接后双摇杆连续 3 帧回中即可遥控，失联重连后须再次回中。改动前核对 V003 的 1,014 个工程文件和 159 个子目录，差异为 Keil 界面文件和生成的构建日志，状态快照哈希一致。
- V003 按项目负责人确认的 12 月 1 日轮位图更新四轮分配。修改前已逐项核对 V002 完整工程的 1,011 个文件和 159 个子目录。差异为一个 Keil 界面文件和两个生成的 HTML，状态快照哈希一致。
- V001 按原理图修正驱动板 2 B 通道的方向输入顺序。该通道目前对应左前轮。V002 的轮位及历史验证见对应备份和变更记录。
- V000 基线来自 `C:\Users\ABC20\Desktop\diandiandian\ps2c - select - 3`。
- 当前 SBUS 映射为 CH3 左摇杆上下、CH4 左摇杆左右、CH1 右摇杆左右；右摇杆纵轴 CH2 不参与底盘控制。三路使用 10% 死区；SBUS 通道按 172/992/1811 作为最小/中点/最大值归一化。

## 接口与关键参数

四轮对应关系按 2026-12-14 用户实车点动结果更新：电机通道 1 右前、2 右后、3 左前、4 左后；其中 3/4 与 2026-12-01 的记录相反，本次按最新实测修正软件映射。滚子布局为 X 型。麦轮直径 8 cm，底盘采用开环 PWM。

| 对象 | 当前工程记录 | 证据 |
| --- | --- | --- |
| STM32 | STM32F103C8T6，LQFP48，系统时钟 72 MHz，APB1 36 MHz，SWD 为 PA13/PA14 | `diandiandian.ioc`、`Core/Src/main.c` |
| FS-ST16 接收机 | SBUS 从 USART1 PA10 RX 输入，100000 baud、8E2；USART1 PA9 TX 保留；每帧含16路11-bit通道 | `Core/Src/usart.c`、`Core/Src/sbus.c`、`diandiandian.ioc` |
| 左前，电机通道 3 | 驱动板 2 A，AIN1/AIN2 为 PB7/PB8，PWM PB9 / TIM4_CH4，反转值 1 | 2026-12-14 用户实车点动、`Core/Src/motor.c` |
| 左后，电机通道 4 | 驱动板 2 B，BIN1/BIN2 为 PB5/PB4，PWM PB0 / TIM3_CH3，反转值 0 | 2026-12-14 用户实车点动、`Core/Src/motor.c` |
| 右前，电机通道 1 | 驱动板 1 A，AIN1/AIN2 为 PA5/PA4，PWM PB6 / TIM4_CH1，反转值 0 | 实物轮位图、接线图、`Core/Src/motor.c` |
| 右后，电机通道 2 | 驱动板 1 B，BIN1/BIN2 为 PA6/PB3，PWM PB1 / TIM3_CH4，反转值 1 | 实物轮位图、接线图、`Core/Src/motor.c`、`Core/Inc/main.h` |
| 底盘控制 | 按四个显式轮位分发 X 型麦轮混控。PWM 约 10 kHz，换向等待 100 ms。各通道反转值集中在 `motors` 表，待逐轮校准 | `Core/Src/chassis.c`、`Core/Src/motor.c`、`Core/Src/tim.c` |
| SBUS 底盘手动模式 | 上电/失联后停车；CH1/CH3/CH4连续3帧回中后解锁；失控标志或50 ms无有效帧时停车；PWM上限40% | `Core/Src/sbus.c`、`Core/Src/control.c` |
| 舵机接口 | PA8 / TIM1_CH1；50 Hz 周期 20 ms；SWC/CH7 前推顺时针、后推逆时针、中位停止，速度指令 100%；SBUS 失联/failsafe 时回 1500 us 停止 | `Core/Src/control.c`、`Core/Src/servo.c`、`Core/Inc/servo.h` |
| 步进接口 | PA1 / TIM2_CH2 为 STEP，PA15 为 DIR | `diandiandian.ioc`、`Docs/README.md` |
| ESP32 预留 | USART2，PA2 TX、PA3 RX，115200，8N1 | `Core/Src/usart.c`、`Docs/README.md` |
| I2C2 | PB10 SCL、PB11 SDA，100 kHz | `diandiandian.ioc`、`Core/Src/i2c.c` |

团队接口说明记录了驱动板 1 的 BIN2 从 PA7 调整到 PB3，PWMA 从 PA3 调整到 PB6，和当前工程一致。V002 历史轮位依次为 1A 左前、1B 左后、2A 右后、2B 右前；V003 曾记录 3 左后、4 左前，2026-12-14 的实车点动结果将其更正为 3 左前、4 左后。实车两板 STBY 据项目负责人确认为 5 V，自制 PCB 原理图标注为 3.3 V。自制 PCB 的供电仍待独立核对。

电机 4 的历史试验说明 `MOTOR4_CHECK.txt` 将 PB4 记为 BIN1、PB5 记为 BIN2，适用于旧 `motor1234(left)` 副本。自 V001 起按 `PB5 → BIN1`、`PB4 → BIN2` 输出。当前 SBUS 轴方向按用户确认映射：`F = CH3`、`L = -CH4`、`R = CH1`，各轴归一化并应用死区。

## 功能与验证

| 项目 | 开发状态 | 编译已通过 | 软件测试已通过 | 硬件实测已通过 |
| --- | --- | --- | --- | --- |
| SBUS 接收与底盘控制输入 | USART1 中断接收、25字节帧校验、16通道解析 | Keil 全量构建通过（0 错误、79 警告） | 用户报告本轮测试通过；具体用例清单待补充 | 用户报告通过；失联专项是否覆盖待确认 |
| 手动底盘混控、单轮驱动和换向等待 | 按实测轮位更新电机 3/4；保留 X 型混控、换向逻辑和 40% PWM 上限 | Keil 全量构建通过（0 错误、79 警告） | 用户报告本轮测试通过；具体用例清单待补充 | 用户报告底盘运动测试通过 |
| 启动停止与失联恢复 | 上电锁定；CH1/CH3/CH4 连续三帧回中后解锁；SBUS 失控标志或 50 ms 超时停车 | Keil 全量构建通过（0 错误、79 警告） | 用户报告本轮测试通过；具体用例清单待补充 | 用户报告通过；失联专项是否覆盖待确认 |
| 舵机、步进电机和 ESP32 | 舵机由 SWC/CH7 控制，速度指令 100%；SBUS 异常时停止。步进和 ESP32 逻辑待实现 | 上一版本 Keil 全量构建通过（0 错误、79 警告）；本次参数变更后待重编译 | 用户报告 50% 指令下约 8°/s；100% 指令的软件/实测结果待验证 | 100°/s 目标待确认 |
| 自动模式驱动与赛题流程 | 尚未开发 | 待实现 | 待实现 | 待实现 |

- V001 在 `Current` 中通过 Keil MDK 5.43 全量构建，ArmClang 6.24，0 错误、0 警告。链接器统计 Flash 13,140 B / 64 KiB，RAM 2,176 B / 20 KiB。构建日志见 `MDK-ARM/diandiandian/build-V001.log`，详细包信息和内存见同目录 `diandiandian.build_log.htm` 和 `diandiandian.map`。
- V001 软件验证在 Windows 上用 TinyCC 0.9.27 编译实际 `motor.c` 和 `chassis.c`，用模拟 HAL 记录 GPIO 电平和定时器通道占空比。以 V000 源码运行同一测试复现了新版图纸下的电机 4 正向电平差异。该次验证为软件模拟。2026-11-30，V001 在替换的 STM32 核心板通过 Keil 烧录校验。
- V002 在 `Current` 中用 Keil MDK 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量编译，0 错误、0 警告。Flash 13,140 B / 64 KiB，RAM 2,176 B / 20 KiB。见 `MDK-ARM/diandiandian/build-V002.log` 和 `diandiandian.map`。
- V002 软件回归在 Windows 用 TinyCC 0.9.27 编译实际 `control.c`、`chassis.c` 和 `motor.c`，用模拟 GPIO、定时器和时钟输入测试，25 项检查全通过。用 V001 源码对照复现了与新轮位相关的 6 项断言差异。见 `MDK-ARM/diandiandian/test-V002.log`。
- V003 在 `Current` 使用 µVision 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量构建核验版，0 错误、0 警告。Flash 链接统计 12,636 B / 64 KiB，RAM 2,176 B / 20 KiB。HEX 校验和及地址通过核对，Flash 装载区含 4 B 对齐填充，共 12,640 B。见 `MDK-ARM/diandiandian/build-V003.log` 和 `diandiandian.map`。
- V003 在 Windows 上用 TinyCC 0.9.27 编译实际控制、混控和驱动模块，模拟 GPIO、CCR、帧事件和时间。默认锁定配置 12 项、启用配置 41 项通过。见 `MDK-ARM/diandiandian/test-V003.log`。
- V004 在 `Current` 使用 µVision 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量构建，0 错误、0 警告。Flash 链接统计 13,148 B / 64 KiB，RAM 2,176 B / 20 KiB。HEX 校验和及地址通过核对，Flash 装载区含 4 B 对齐填充，共 13,152 B。见 `MDK-ARM/diandiandian/build-V004.log` 和 `diandiandian.map`。
- V004 在 Windows 上用 TinyCC 0.9.27 按固件默认配置重跑模拟 HAL 回归，41 项全部通过。见 `MDK-ARM/diandiandian/test-V004.log`。
- V006 使用 `Current` 的 µVision 5.43.1、ArmClang 6.24 全量重建，0 错误、0 警告。Flash 链接统计 13,148 B，含对齐填充的烧录区 13,152 B，RAM 2,176 B。TinyCC 0.9.27 模拟回归 41 项全部通过，本次未烧录或进行硬件实测。见 `MDK-ARM/diandiandian/build-V006.log`、`test-V006.log` 和 `diandiandian.map`。
- 2026-12-12 工作区舵机手柄控制改动使用 Keil µVision / ArmClang 6.24 全量构建，0 错误、83 警告。Program Size：Code 13,490 B、RO-data 454 B、RW-data 16 B、ZI-data 2,160 B。构建日志见 `work/MDK-ARM/build-PS2-servo-control.log`。本次未运行独立软件回归、未烧录或进行硬件实测。
- 随后将舵机速度改为 45% 并重新全量构建，0 错误、83 警告；Program Size 不变。日志见 `work/MDK-ARM/build-PS2-servo-control-45pct.log`，新 HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。
- 按用户确认将舵机速度由 45% 调为 50%；目标脉宽约为左转 1000 us、右转 2000 us。Keil 全量构建通过，0 错误、83 警告；Program Size：Code 13,490 B、RO-data 454 B、RW-data 16 B、ZI-data 2,160 B。日志见 `work/MDK-ARM/build-PS2-servo-control-50pct.log`，新 HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。未进行实物负载测试。
- 2026-12-13 SBUS 底盘、轮位修正前版本在正式工程目录使用 Keil 全量构建通过，0 错误、79 警告。Program Size：Code 14,002 B、RO-data 422 B、RW-data 16 B、ZI-data 2,264 B。该版本 HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`；链接 map 确认包含 `sbus.o`，未链接 `ps2.o`。
- 2026-12-14 根据用户实车点动确认电机 3 为左前、4 为左后，更新电机通道与麦轮轮位映射。修正后 Keil 全量构建通过，0 错误、79 警告；Program Size：Code 14,002 B、RO-data 422 B、RW-data 16 B、ZI-data 2,264 B。新 HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。本次未运行独立软件回归，也未烧录；架空状态下的横移方向及混控仍待复测。
- 2026-12-14 将 FS-ST16 的 SWC 映射到 SBUS CH7：原始值低于 582 时以 50% 顺时针，高于 1401 时以 50% 逆时针，中间区域停止；SBUS 无效、超时或 failsafe 时舵机停止。Keil 全量构建通过，0 错误、79 警告；Program Size：Code 14,186 B、RO-data 422 B、RW-data 16 B、ZI-data 2,264 B。HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。用户随后报告本轮测试全部通过；具体测试用例和失联专项范围待补充确认。

## Keil 迁移检查

- 初始归档时，两份副本各有 28 个 `.uvprojx` 源文件引用、28 个 `.uvoptx` 文件引用、5 个头文件搜索目录，全部通过相对路径解析。V001 的 `.ioc`、`.uvprojx`、`.uvoptx` 与 V000 的 SHA-256 一致。
- `MDK-ARM/diandiandian.uvguix.ABC20` 中的 `LastAddFilePath` 仍指向 `C:\Users\ABC20\Desktop\diandiandian\motor1234(left)\MDK-ARM`。它记录 Keil 上次添加文件的位置，当前源码、头文件和输出配置均使用副本内相对路径。
- V001 构建实际使用 ArmClang 6.24、Keil STM32F1xx_DFP 2.4.1 和 ARM CMSIS 6.4.0。工程 RTE 元数据仍记录 ARM CMSIS 4.5.0，实际解析版本见 V001 构建日志。
- Keil 工程设置启用了调试前更新 Flash。路径核查使用文件读取。后续只做编译检查时使用构建入口。

## 待确认与下一步

1. 先隔离电机动力，确认 FS-SR8/FS-SR8A 的 SBUS 输出接 PA10 RX、共地且与既有串口调试接线一致；再验证 USART1 100000、8E2 收帧。
2. 在 Keil Watch 或串口调试中确认 CH1/CH3/CH4 的回中值约992，向右/上/右分别增加、向左/下/左分别减少；之后架空验证前后、横移和原地转向。
3. 确认接收机失控标志和 50 ms 无帧均停车，恢复信号后 CH1/CH3/CH4 连续三帧回中才重新解锁。首次测试保持车辆架空并轻拨摇杆。
4. 自制 PCB 上电验证前确认 C18 极性、TB6612 供电和实物轮位。ESP32 通信协议、舵机与步进需求和考核规则版本待确认。
5. 在舵机空载并远离旋转区域时，先确认 PA8 为 50 Hz；松开方向键时应为 1500 us，按左/右键时应约为 1000/2000 us。使用 5 V 外部供电并与单片机共地，核实实物旋转方向、停止点和 50% 指令下的实际转速，再校准 `SERVO_TARGET_SPEED_PERCENT`。
