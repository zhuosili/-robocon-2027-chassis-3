# ROBOCON 工程变更记录

## 2026-12-14 调整舵机最大速度指令

- 按用户要求将 `work/Core/Inc/servo.h` 中的 `SERVO_TARGET_SPEED_PERCENT` 从 50% 调为 100%，对应代码允许的最大脉宽端点：顺时针 2500 us、逆时针 500 us；停止仍为 1500 us。
- 用户报告原 50% 指令下约为 8°/s。连续旋转舵机的角速度并未闭环控制，100% 指令不代表能达到 100°/s；实际速度待负载实测。
- 本次未进行 Keil 编译、烧录或硬件验证；重编译和实车测试待完成。

## V000 初始工程归档

- 日期 2026-11-25。建立本地开发目录、历史备份和资料索引，为后续增量开发提供可恢复的起点。
- 来源 `C:\Users\ABC20\Desktop\diandiandian\ps2c - select - 3`。源 Keil 工程为该目录下的 `MDK-ARM\diandiandian.uvprojx`。原工程保留。
- 本次新增 `AGENTS.md`、`CHANGELOG.md`、`PROJECT_STATUS.md`、`Docs/README.md`，归档桌面接口说明，并把完整工程复制到 `Current/` 和 `Backup/V000_初始工程/`。改动文件为本次新增的管理文档。功能文件、函数、参数及 CubeMX、Keil 配置均原样复制。
- 本次检查两份副本的 1,008 个工程文件、159 个工程子目录、SHA-256 和 Keil 源码、头文件、输出路径。均通过。
- 历史日志 `MDK-ARM/diandiandian/diandiandian.build_log.htm` 记录原工程 0 错误、0 警告，历史 `diandiandian.map` 记录 ROM 13,140 B、RAM 2,176 B。本次未复编、未做软件或硬件测试、未烧录。迁移编译仍待验证。
- 已知事项包括 Keil 界面记住旧工程路径、CMSIS 元数据与历史构建版本有差异、实物接线及接收机失联和重连记录待核对。详情见 `PROJECT_STATUS.md`。
- 对应备份 `Backup/V000_初始工程/`。同目录 `PROJECT_STATUS.md` 为封存时的状态快照。

## V001 修正电机 4 方向映射

- 日期 2026-11-29。保留新版原理图的接线，修正 V000 将电机 4 两根方向输入调换的问题。
- `Current/Core/Src/motor.c` 的第 4 路配置改为 BIN1 = PB5、BIN2 = PB4。PB0 / TIM3_CH3 继续输出 PWM，方向反转参数继续为 0。改动前已逐文件核对 V000 完整备份及状态快照。
- 编译通过。使用 `Current` 的 Keil MDK 5.43、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量构建，0 错误、0 警告。Flash 13,140 B，RAM 2,176 B，日志为 `Current/MDK-ARM/diandiandian/build-V001.log`。
- 软件测试通过。以模拟 HAL 验证启动零占空比、四轮方向及占空比、底盘前进与左移、电机 4 反向前等待 100 ms、停车和 TIM3 通道独立性。同一测试以新版图纸作为预期时，V000 复现电机 4 正向电平差异。
- 硬件实测待确认。未上电或烧录，实物方向输入和电机出轴方向待核对。
- 对应备份 `Backup/V001_电机4方向映射/`，包含完整工程及同目录的 `PROJECT_STATUS.md` 快照。

## V002 修正 PS2 底盘混控轮位

- 日期 2026-11-30。项目负责人确认外接线束的编号顺序为 1 左前、2 左后、3 右后、4 右前。V001 混控按旧轮位分发，左右横移与原地旋转的指令符号因此与这套线束相反。
- `Current/Core/Src/chassis.c` 按实物轮位分发 `F−L+R`、`F+L+R`、`F−L−R`、`F+L−R`。`Current/Core/Src/motor.c` 和 `Current/Core/Inc/motor.h` 更新轮位注释。沿用 GPIO、PWM、独立反转参数 0、1、1、0 和 PS2 轴符号。逐轮极性、实际轴值和滚子布局待实测。
- 改动前核对 V001 完整工程及状态快照。当前工程与 V001 的差异仅为 Keil 界面文件和生成的构建日志。
- 编译通过。`Current` 的 Keil MDK 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量构建，0 错误、0 警告。Flash 13,140 B，RAM 2,176 B。见 `Current/MDK-ARM/diandiandian/build-V002.log` 和 `.map`。
- 软件测试通过。Windows/TinyCC 0.9.27 用模拟 HAL 驱动实际控制、底盘、电机模块。六种纯方向、组合限幅、死区、独立 PWM、换向等待、回中解锁、SELECT、无效帧与超时等 25 项检查通过。V001 对照有 6 项与新轮位有关的断言差异。见 `Current/MDK-ARM/diandiandian/test-V002.log`。
- V002 硬件实测待确认。本次交付编译产物，待按架空逐轮、四轮前后、左右平移、左右原地旋转、回中和 SELECT 停车的顺序复测，并补测无线失联和重连。
- 对应备份 `Backup/V002_PS2底盘方向修正/`，包含完整工程和 `PROJECT_STATUS.md` 快照。

## V003 重构 PS2 麦轮底盘

- 日期 2026-12-01。按项目负责人确认的实物轮位图分发四轮指令。左前、左后、右前、右后分别使用驱动板 2 B、2 A、1 A、1 B，四路方向脚和 PWM 配置沿用现有工程。记录麦轮直径 8 cm。改动前核对 V002 完整工程和状态快照，差异仅为 Keil 界面和构建 HTML。
- `Current/Core/Inc/motor.h`、`Current/Core/Src/motor.c` 和 `Current/Core/Src/chassis.c` 用轮位名称关联麦轮解算与电机通道，并将各轮反转参数集中到电机表。沿用四路独立 PWM 和 100 ms 换向等待。
- `Current/Core/Src/control.c` 将 PS2 占空比设为最高 40%，右摇杆横轴单独计算转向，并让过期帧立即停车并解除驱动许可。沿用左摇杆径向死区、上电停止、连续三帧回中、SELECT 刹车和松键恢复、无效帧与 50 ms 超时停车。接收机待实测，默认锁定驱动。
- 编译通过。使用 `Current` 的 µVision 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量构建，0 错误、0 警告。核验版 Flash 12,636 B，RAM 2,176 B。见 `MDK-ARM/diandiandian/build-V003.log`、`diandiandian.map` 和 `diandiandian-V003-receiver-check.hex`。
- 软件测试通过。Windows/TinyCC 0.9.27 模拟 GPIO、CCR、帧事件和时钟，默认锁定配置 12 项、启用配置 41 项通过。六种纯方向、轻拨、限幅、独立 PWM、过期帧、重连回中和停车边界见 `MDK-ARM/diandiandian/test-V003.log`。
- 硬件实测待确认。先在电机动力隔离时验证手柄轴、射频断联和重连，再按 `PROJECT_STATUS.md` 启用并架空测试轮向、横移、转向和停车。
- 对应备份 `Backup/V003_PS2底盘重构/`，包含完整工程和 `PROJECT_STATUS.md` 快照。

## V004 启用 PS2 正常遥控调试

- 日期 2026-12-01。根据带教确认的现用接收机核验和供电验收结果，启用 PS2 手动底盘驱动。改动前核对 V003 完整工程及状态快照，差异为 Keil 界面文件和生成的构建日志。
- `Current/Core/Src/control.c` 的 `CONTROL_RECEIVER_LINK_VERIFIED` 默认值从 0 改为 1。沿用双摇杆三帧回中、SELECT 刹车和松键恢复、失联停车、50 ms 超时、100 ms 换向等待和 40% PWM 上限。沿用 V003 的麦轮解算、轮位、方向参数和硬件配置。
- 编译通过。使用 `Current` 的 µVision 5.43.1、ArmClang 6.24、STM32F1xx_DFP 2.4.1、CMSIS 6.4.0 全量构建，0 错误、0 警告。Flash 链接统计 13,148 B，含对齐填充的烧录区 13,152 B，RAM 2,176 B。见 `MDK-ARM/diandiandian/build-V004.log`、`diandiandian.map` 和 `diandiandian-V004-drive.hex`。
- 软件测试通过。Windows/TinyCC 0.9.27 使用固件默认配置运行模拟回归，41 项全通过，包括六种方向、限幅、SELECT、断帧、重连回中、49/50 ms 超时和 99/100 ms 换向边界。见 `MDK-ARM/diandiandian/test-V004.log`。
- 硬件方面，接收机核验与当前实车供电由现场带教确认通过。V004 烧录、架空轮向、失联停车和重连恢复待实测。
- 对应备份 `Backup/V004_PS2驱动启用/`，包含完整工程和 `PROJECT_STATUS.md` 快照。

## V005 封存注释改动前基线

- 日期 2026-12-02。为保留注释改动前的实际工程，直接从 `Current` 封存。与 V004 比较，`motor.c` 首行有一个额外空格，`.uvprojx` 的 `Ir2Chk` 从 0 变为 1，`.uvoptx` 的 ST-LINK 参数和 `EnableFlashSeq` 有变化。其余差异来自 Keil 界面文件和构建产物。
- 本次归档沿用 V004 的编译和软件测试记录。已核对当前 HEX 与 V004 驱动版哈希一致。V005 封存步骤未重新编译或进行软件、硬件测试。
- 对应备份 `Backup/V005_注释改动前基线/`，包含完整工程和 `PROJECT_STATUS.md` 快照。

## V006 添加底盘中文注释

- 日期 2026-12-02。给 `Current/Core/Src/control.c`、`chassis.c` 和 `motor.c` 增加中文注释，解释摇杆死区、解锁与停车、四轮混控、轮位编号、方向反转和换向等待。代码差异仅为新增注释。
- 编译通过。使用 `Current` 的 µVision 5.43.1、ArmClang 6.24 全量重建，0 错误、0 警告。Flash 链接统计 13,148 B，含对齐填充的烧录区 13,152 B，RAM 2,176 B。HEX、`.ioc`、`.uvprojx` 和 `.uvoptx` 与 V005 哈希一致。见 `MDK-ARM/diandiandian/build-V006.log`。
- 软件测试通过。Windows/TinyCC 0.9.27 模拟 GPIO、PWM、帧事件和时钟，41 项全通过。见 `MDK-ARM/diandiandian/test-V006.log`。本次未烧录或进行硬件实测。
- 对应备份 `Backup/V006_底盘中文注释/`，包含完整工程和 `PROJECT_STATUS.md` 快照。

## V007 增加底盘舵机1控制

- 日期 2026-12-07。项目负责人确认 360 度舵机通过 PWM 控制速度和方向：500 us 一侧最大、1500 us 偏停止、2500 us 另一侧最大。新增 PA8 / TIM1_CH1 独立舵机模块，提供停止、顺时针、逆时针和任意脉宽接口。
- 涉及文件 `work/Core/Src/main.c`、`work/Core/Src/servo.c`、`work/Core/Inc/servo.h`、`work/MDK-ARM/diandiandian.uvprojx`。TIM1 沿用现有 72 MHz 计时、1/72 分频、Period 19999 配置，实际 PWM 周期 20 ms。上电默认顺时针约 33%，对应脉宽约 1833 us，作为 360 度/3 秒线性近似起点。
- 改动前已在本地 `Backup/V007_底盘舵机1/` 创建 V007 前置工程快照；整合后的开发工程位于 `work/`。备份目录不纳入本次提交。
- 编译通过。`work` 的 Keil µVision 全量构建出现 0 errors、83 warnings（主要来自既有 HAL 结构填充和 ArmClang 警告）。构建日志 `work/MDK-ARM/build-V007-servo.log`，链接大小 Code=13,334 B、RO-data=454 B、RW-data=16 B、ZI-data=2,160 B。
- 软件测试：舵机脉宽逻辑已纳入编译，但未运行独立模拟回归；原有 V006 的 41 项底盘回归记录仍可作为基线，未重新执行其测试源。硬件实测待确认。需在舵机空载和 5V 供电共地时测量 PA8 PWM，并校准脉宽，使实际速度达到每 3 秒约 360 度。
- 本地 V007 前置备份 `Backup/V007_底盘舵机1/` 保存了开发前完整工程和同目录 `PROJECT_STATUS.md` 快照，未纳入本次提交。

## 未发布的工作区改动：PS2 十字键控制舵机

- 日期 2026-12-12。取消上电后持续顺时针转动，改为 PS2 十字键左键按住时以约 33% 速度逆时针转、右键按住时以约 33% 速度顺时针转；松开、同时按下左右键、收到无效帧或 50 ms 没有有效帧时停止。沿用 PA8 / TIM1_CH1、50 Hz PWM 和现有舵机脉宽接口，不改变摇杆底盘控制。
- Keil µVision / ArmClang 6.24 全量构建通过，0 错误、83 警告；Code=13,490 B、RO-data=454 B、RW-data=16 B、ZI-data=2,160 B。日志见 `work/MDK-ARM/build-PS2-servo-control.log`。
- 本次未进行独立软件回归、烧录或硬件实测。按键映射、舵机实际方向、停止脉宽和速度需在安全架空、外部 5 V 供电并共地的条件下核验。
- 按使用反馈将舵机目标速度从 33% 调整为 45%；对应目标脉宽为逆时针约 1050 us、顺时针约 1950 us。Keil µVision / ArmClang 6.24 重新全量构建通过，0 错误、83 警告；日志见 `work/MDK-ARM/build-PS2-servo-control-45pct.log`。硬件速度和电流仍需在负载下逐步核验。
- 按用户确认将舵机目标速度进一步调整为 50%；对应目标脉宽为逆时针约 1000 us、顺时针约 2000 us。Keil µVision / ArmClang 6.24 全量构建通过，0 错误、83 警告；日志见 `work/MDK-ARM/build-PS2-servo-control-50pct.log`。实物负载测试待完成。

## 未发布的工作区改动：FS-ST16 SBUS 底盘控制

- 日期 2026-12-13。底盘手柄输入切换为 FS-ST16 接收机的 SBUS，经 USART1（PA10 RX，100000 baud、8E2）中断接收。CH3 左摇杆上下控制前后，CH4 左摇杆左右控制横移，CH1 右摇杆左右控制原地转向；右摇杆上下不参与底盘控制。按用户确认的通道方向映射，通道正值表示 CH3 上、CH4 右、CH1 右。
- SBUS 帧接收与16路11-bit通道解析独立为 `work/Core/Src/sbus.c`。底盘保留原麦轮混控及40% PWM上限，输入归一化中心暂按172/992/1811，10%死区；启动/失联后须三路控制通道连续三帧回中才重新解锁。帧失控标志、错误帧或50 ms无有效帧时停车。
- 按用户确认移除正式工程中的 PS2 驱动、控制解析和 GPIO 配置；舵机驱动仍初始化并保持1500 us停止，本次不映射手柄控制。既有历史日志和备份保留。
- 首次 SBUS 全量构建于 2026-12-13 通过，轮位修正后的构建记录见下节。独立软件回归待运行；实车测试须架空车辆，先确认 USART1 通道读数和通道中心，再验证方向、停车与重连。

## 未发布的工作区改动：修正 SBUS 横移轮位映射

- 日期 2026-12-14。用户使用当前 SBUS 固件实车点动确认电机通道 1、2、3、4 分别对应右前、右后、左前、左后；原代码将通道 3、4 分别映射为左后、左前，与实测相反。
- 调整 `work/Core/Inc/motor.h` 与 `work/Core/Src/motor.c` 的电机 3/4 轮位映射，使 X 型麦轮混控按实际轮位分配横移指令。保持各驱动通道 GPIO、PWM 和电气反转参数不变。
- 用户此前确认纯前后和原地转向正常；修正后纯左移的电机通道目标符号为 1 正、2 负、3 负、4 正，纯右移相反。Keil 全量构建通过，0 错误、79 警告；Program Size：Code=14,002 B、RO-data=422 B、RW-data=16 B、ZI-data=2,264 B。新 HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。本次未运行独立软件回归或烧录；改后横移与混合方向待架空实测。

## 未发布的工作区改动：FS-ST16 SWC 控制底盘舵机

- 日期 2026-12-14。按用户确认 SWC 对应 SBUS CH7；SWC 前推时 CH7 低于中位，控制舵机顺时针；后推时高于中位，控制舵机逆时针；中位停止。
- 沿用舵机驱动现有 50% 目标速度。按当前 SBUS 通道范围 172/992/1811 设置 CH7 原始值阈值：低于 582 顺时针、高于 1401 逆时针，中间区域停止。无效帧、50 ms 超时或 failsafe 时调用 `Servo_Stop()`。
- Keil 全量构建通过，0 错误、79 警告；Program Size：Code=14,186 B、RO-data=422 B、RW-data=16 B、ZI-data=2,264 B。新 HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。未运行独立软件回归、未烧录或实车测试；首次验证应架空舵机并逐项检查 SWC 三个位置及失联停止。
- 用户于 2026-12-14 随后报告本轮测试全部通过；详细用例清单及失联/failsafe 专项覆盖范围未提供。
