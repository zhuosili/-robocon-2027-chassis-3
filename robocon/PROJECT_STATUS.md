# ROBOCON 电控项目状态

## 当前版本与最近变更

- 当前版本 `V007`，日期 2026-12-07。开发入口 `work/MDK-ARM/diandiandian.uvprojx`；开发前快照位于本地 `Backup/V007_底盘舵机1/`，未纳入本次提交。
- V007 在 PA8 / TIM1_CH1 上增加 360 度舵机控制模块。工作区当前改为上电停止，由 PS2 十字键左键按住以约 50% 速度逆时针转、右键按住以约 50% 速度顺时针转；松键、双键同按、无效帧或 50 ms 无有效帧时停止。PWM 中位 1500 us 为停止，500 us / 2500 us 为两侧最大速度方向；实际方向和速度需实测校准。
- V006 为 `control.c`、`chassis.c` 和 `motor.c` 添加中文注释，说明摇杆、混控、轮位、刹车和换向逻辑。沿用 V005 的控制逻辑、引脚与 Keil 配置。全量构建生成的 HEX 与 V005 基线哈希一致。
- V006 为 `control.c`、`chassis.c` 和 `motor.c` 添加中文注释，说明摇杆、混控、轮位、刹车和换向逻辑。沿用 V005 的控制逻辑、引脚与 Keil 配置。全量构建生成的 HEX 与 V005 基线哈希一致。
- V005 封存添加中文注释前的完整 `Current`。相对 V004，`motor.c` 首行多一个空格，Keil 项目 `Ir2Chk` 由 0 变为 1，ST-LINK 调试选项和 `EnableFlashSeq` 有变化，另有 Keil 界面文件和构建产物差异。V005 沿用 V004 的最近编译和软件测试证据，既有 HEX 与 V004 驱动版哈希一致。
- 现场带教确认当前 PS2 接收机核验通过、实车供电安全。V004 将 `CONTROL_RECEIVER_LINK_VERIFIED` 默认值由 0 改为 1。正常连接后双摇杆连续 3 帧回中即可遥控，失联重连后须再次回中。改动前核对 V003 的 1,014 个工程文件和 159 个子目录，差异为 Keil 界面文件和生成的构建日志，状态快照哈希一致。
- V003 按项目负责人确认的 12 月 1 日轮位图更新四轮分配。修改前已逐项核对 V002 完整工程的 1,011 个文件和 159 个子目录。差异为一个 Keil 界面文件和两个生成的 HTML，状态快照哈希一致。
- V001 按原理图修正驱动板 2 B 通道的方向输入顺序。该通道目前对应左前轮。V002 的轮位及历史验证见对应备份和变更记录。
- V000 基线来自 `C:\Users\ABC20\Desktop\diandiandian\ps2c - select - 3`。
- 当前 `control.c` 对左摇杆采用径向死区，对转向只使用右摇杆横轴。右摇杆纵轴参与双摇杆回中解锁。
- `bujin` 工作区将步进升降输入改为 FS-ST16 S.BUS CH2（上推原始值增大为上升、下拉减小为下降，回中停止；约 100 ms 无有效帧平滑停车）；PS2 底盘与舵机控制保留。USART1/PA10 接收 S.BUS，USART2/PA2/PA3 继续保留给 ESP32。

## 接口与关键参数

四轮对应关系以项目负责人于 2026-12-01 确认的外接驱动线束为准。滚子布局、单轮机械方向和手柄轴读数待实车复核。麦轮直径 8 cm，底盘采用开环 PWM。

| 对象 | 当前工程记录 | 证据 |
| --- | --- | --- |
| STM32 | STM32F103C8T6，LQFP48，系统时钟 72 MHz，APB1 36 MHz，SWD 为 PA13/PA14 | `diandiandian.ioc`、`Core/Src/main.c` |
| PS2 | PB12 CLK、PB13 ATT、PB14 CMD、PB15 DAT。轮询 10 ms，配置重试 250 ms，半时钟 5 µs，字节间隔 20 µs | `Core/Inc/main.h`、`Core/Src/ps2.c` |
| 左前，电机通道 4 | 驱动板 2 B，BIN1/BIN2 为 PB5/PB4，PWM PB0 / TIM3_CH3，反转值 0 | 实物轮位图、接线图、`Core/Src/motor.c` |
| 左后，电机通道 3 | 驱动板 2 A，AIN1/AIN2 为 PB7/PB8，PWM PB9 / TIM4_CH4，反转值 1 | 实物轮位图、接线图、`Core/Src/motor.c` |
| 右前，电机通道 1 | 驱动板 1 A，AIN1/AIN2 为 PA5/PA4，PWM PB6 / TIM4_CH1，反转值 0 | 实物轮位图、接线图、`Core/Src/motor.c` |
| 右后，电机通道 2 | 驱动板 1 B，BIN1/BIN2 为 PA6/PB3，PWM PB1 / TIM3_CH4，反转值 1 | 实物轮位图、接线图、`Core/Src/motor.c`、`Core/Inc/main.h` |
| 底盘控制 | 按四个显式轮位分发 X 型麦轮混控。PWM 约 10 kHz，换向等待 100 ms。各通道反转值集中在 `motors` 表，待逐轮校准 | `Core/Src/chassis.c`、`Core/Src/motor.c`、`Core/Src/tim.c` |
| PS2 手动模式 | 默认启用。中心值 128，10% 死区，连续 3 帧回中解锁，50 ms 有效帧超时，PWM 上限 40% | `Core/Src/control.c` |
| 舵机接口 | PA8 / TIM1_CH1；50 Hz 周期 20 ms；1500 us 停止，左右方向键按住时以约 50% 速度逆/顺时针转动，松键或失联停止 | `diandiandian.ioc`、`Core/Src/tim.c`、`Core/Src/control.c`、`Core/Src/servo.c` |
| 步进接口 | PA1 / TIM2_CH2 输出 STEP，PA15 输出 DIR；手写通道图确认右摇杆上推 CH2 原始值增大、下拉减小，代码对应上升/下降，回中停止；约 100 ms 无有效帧时将目标速度置零平滑停车；默认全步 80～600 pulse/s（约 1.6～12 mm/s）、加速度 2000 pulse/s²，`STEPPER_DIR_INVERT` 可反转 DIR 极性。S.BUS 由 USART1/PA10 按 100 kbit/s、8E2 接收；USART2 保持原 ESP32 预留。实物升降方向、中心读数、驱动电流及行程限位待验证/接入 | `work/Core/Src/sbus.c`、`work/Core/Src/stepper.c`、`work/Core/Inc/stepper.h`、`work/Core/Src/control.c`、`work/diandiandian.ioc` |
| ESP32 预留 | USART2，PA2 TX、PA3 RX，115200，8N1 | `Core/Src/usart.c`、`Docs/README.md` |
| I2C2 | PB10 SCL、PB11 SDA，100 kHz | `diandiandian.ioc`、`Core/Src/i2c.c` |

团队接口说明记录了驱动板 1 的 BIN2 从 PA7 调整到 PB3，PWMA 从 PA3 调整到 PB6，和当前工程一致。V002 历史轮位依次为 1A 左前、1B 左后、2A 右后、2B 右前，V003 采用上表。实车两板 STBY 据项目负责人确认为 5 V，自制 PCB 原理图标注为 3.3 V。自制 PCB 的实物轮位和供电仍待独立核对。

电机 4 的历史试验说明 `MOTOR4_CHECK.txt` 将 PB4 记为 BIN1、PB5 记为 BIN2，适用于旧 `motor1234(left)` 副本。自 V001 起按 `PB5 → BIN1`、`PB4 → BIN2` 输出。PS2 轴沿用 `F = -ly`、`L = -lx`、`R = rx` 的方向约定，各轴先做回中归一化与死区处理。

## 功能与验证

| 项目 | 开发状态 | 编译已通过 | 软件测试已通过 | 硬件实测已通过 |
| --- | --- | --- | --- | --- |
| PS2 轮询及控制层帧处理 | 复用现有 PS2 轮询和按键解析 | V006 | V006 向控制层注入帧事件和轴值 | 带教确认现用接收机通过连接与断联核验，型号、原始帧和轴读数待归档 |
| 手动底盘混控、单轮驱动和换向等待 | 沿用 V003 轮位、混控和方向，PS2 上限 40% | V006 | V006 验证六种纯方向、混控限幅、四路独立 PWM 和 99/100 ms 换向边界 | 团队反馈 V001 四轮可转。现车架空轮向与车身动作待实测 |
| 启动停止、SELECT、无效帧与超时停车 | 当前接收机默认启用，保留回中解锁和失联停车 | V006 | V006 验证三帧回中、SELECT 松键恢复、无效帧、过期帧、49/50 ms 超时和重连回中 | 现车上电锁、重连与停车待实测 |
| 手柄舵机与步进电机控制、ESP32 通信协议 | 工作区保留 PS2 十字键舵机控制，步进升降改由 FS-ST16 S.BUS CH2 控制；步进使用 TIM2_CH2 脉冲和软件加减速，约 100 ms 无有效帧减速停车，无三帧回中解锁 | 2026-12-15 Keil µVision / ArmClang 6.24 全量构建通过，0 错误、0 警告；Program Size：Code 16,930 B、RO-data 458 B、RW-data 12 B、ZI-data 2,316 B | 待烧录后验证方向、速度与断联停车 | 待烧录与实物校准 |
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
- `bujin` 分支接入 DRV8825 步进升降控制：PA1 / TIM2_CH2 输出 5 us STEP 脉冲，PA15 输出 DIR；PS2 右摇杆纵轴控制脉冲频率，包含加减速及失联/SELECT 停止。Keil 全量构建通过，0 错误、86 警告；Program Size：Code 14,322 B、RO-data 454 B、RW-data 16 B、ZI-data 2,192 B。构建日志见 `work/MDK-ARM/build-bujin-stepper.log`。未进行独立软件回归、烧录或硬件实测。
- FS-ST16 S.BUS 改造后的 ARM GCC 链接 HEX 已放在用户桌面，文件名 `FS-ST16-bujin-SBUS-2026-12-15.hex`。生成工具链与验证详情见 `CHANGELOG.md`；该文件尚未烧录，S.BUS 接收、失联停车和升降方向均待现场验证。
- 2026-12-15 修复步进控制：解决 S.BUS 时间戳下溢误判、移除三帧回中解锁、按手写图修正 CH2 方向映射、增加 DIR 建立等待和 TIM2 更新事件、默认速度调整为 80～600 pulse/s。Keil µVision / ArmClang 6.24 全量构建通过，0 错误、0 警告；Program Size：Code 16,930 B、RO-data 458 B、RW-data 12 B、ZI-data 2,316 B；HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。未烧录、未做独立软件回归或硬件实测；方向反转宏、实际升降方向、速度和断联停车待实车验证。

## Keil 迁移检查

- 初始归档时，两份副本各有 28 个 `.uvprojx` 源文件引用、28 个 `.uvoptx` 文件引用、5 个头文件搜索目录，全部通过相对路径解析。V001 的 `.ioc`、`.uvprojx`、`.uvoptx` 与 V000 的 SHA-256 一致。
- `MDK-ARM/diandiandian.uvguix.ABC20` 中的 `LastAddFilePath` 仍指向 `C:\Users\ABC20\Desktop\diandiandian\motor1234(left)\MDK-ARM`。它记录 Keil 上次添加文件的位置，当前源码、头文件和输出配置均使用副本内相对路径。
- V001 构建实际使用 ArmClang 6.24、Keil STM32F1xx_DFP 2.4.1 和 ARM CMSIS 6.4.0。工程 RTE 元数据仍记录 ARM CMSIS 4.5.0，实际解析版本见 V001 构建日志。
- Keil 工程设置启用了调试前更新 Flash。路径核查使用文件读取。后续只做编译检查时使用构建入口。

## 待确认与下一步

1. 由负责电气的老师或成年负责人隔离电机动力，烧录 `Current/MDK-ARM/diandiandian/diandiandian-V004-drive.hex`。在 Keil Watch 确认 `control_watch.receiver_verified=1`，偏杆上电或重连时 `armed=0`，双摇杆连续三帧回中后 `armed=1`。
2. 由带教架稳车辆并组织轻拨复测。按架空逐轮、前后、左右横移、左右原地旋转、回中、SELECT、失联与重连验收。记录单轮前进方向和 X 型滚子布局，首次落地轻拨摇杆。
3. 补记已核验的接收机型号和现场观察结果。更换接收机后，在隔离电机动力时用 V003 核验版重新验证。关手柄与超距均须出现无效帧或有效帧中断，持续刷新的有效回中帧无法触发重连回中锁。
4. 自制 PCB 上电验证前确认 C18 极性、TB6612 供电和实物轮位。ESP32 通信协议、舵机与步进需求和考核规则版本待确认。
5. 在舵机空载并远离旋转区域时，先确认 PA8 为 50 Hz；松开方向键时应为 1500 us，按左/右键时应约为 1000/2000 us。使用 5 V 外部供电并与单片机共地，核实实物旋转方向、停止点和 50% 指令下的实际转速，再校准 `SERVO_TARGET_SPEED_PERCENT`。
