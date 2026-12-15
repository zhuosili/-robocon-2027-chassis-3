# ROBOCON 工程变更记录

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

## 未发布的工作区改动：FS-ST16 S.BUS 步进升降控制

- 日期 2026-12-14。将 DRV8825 丝杆步进电机控制输入从 PS2 右摇杆改为 FS-ST16 S.BUS CH2；前推上升、后拉下降、回中停止。PS2 底盘和舵机控制保持不变。
- 按用户确认将已反相的 S.BUS 信号接入 PA10 / USART1_RX；USART1 配置为 100 kbit/s、8E2，USART2 保持原 115200 8N1 预留。
- S.BUS 失控标志、错误帧或 100 ms 无有效帧时停止步进输出；恢复后连续三帧回中才重新使能。DRV8825 既有加减速和电机输出逻辑保留。用户已确认 CH2 为右摇杆纵轴且前推时原始值低于中心；实际升降方向、中心读数和 DIR 极性待实测确认。
- 源码、CubeMX 与 Keil 工程配置已更新。2026-12-15 使用 STM32CubeIDE ARM GNU Toolchain 14.3.1，按 Keil 工程的 30 个 C 源文件及 STM32F103C8 启动文件完成全量编译和链接，0 错误；4 条 nosys 系统调用存根警告（`_close`、`_lseek`、`_read`、`_write`）。链接占用 Flash 15,336 B、RAM 3,688 B（含链接脚本预留的堆栈）。已生成桌面文件 `FS-ST16-bujin-SBUS-2026-12-15.hex`；Intel HEX 校验和与 0x08000000–0x08003BE7 地址范围检查通过。当前环境没有 Keil 命令行程序，因此未做 Keil 构建；未烧录、未做运行时软件回归或实物验证。

## 2026-12-15 步进升降控制修复（bujin）

- 日期 2026-12-15。修复 `SBUS_GetState` 使用主循环旧时间戳导致无符号时间差下溢、S.BUS 偶发误判失效并把步进锁死的问题：`SBUS_GetState` 改为在中断临界区内读取当前 `HAL_GetTick()`，`main.c` 在 `PS2_Poll` 之后再取时间传给控制层和步进模块。
- 按桌面手写通道图修正 CH2 映射：右摇杆上推时 CH2 原始值增大对应上升，下拉减小对应下降，回中（中心 ±80 死区）停止。移除连续三帧回中解锁和坏帧锁死逻辑；约 100 ms 无有效帧时将目标速度置零，平滑减速停车。
- `stepper.c/.h`：默认按 DRV8825 全步（200 步/圈、导程 4 mm）将速度设为 80～600 pulse/s（约 1.6～12 mm/s），加速度 2000 pulse/s²；新增 `STEPPER_DIR_INVERT` 方便实测反转方向；写 DIR 后等待至少 1 ms 再启动 STEP；启动 PWM 前产生 TIM2 更新事件提交 ARR/CCR 预装载；换向不再调用 `Error_Handler`。
- 涉及文件：`work/Core/Inc/sbus.h`、`work/Core/Inc/stepper.h`、`work/Core/Src/sbus.c`、`work/Core/Src/stepper.c`、`work/Core/Src/control.c`、`work/Core/Src/main.c`、`PROJECT_STATUS.md`、`Docs/README.md`。
- 验证：Keil µVision / ArmClang 6.24 全量构建通过，0 错误、0 警告；Program Size：Code 16,930 B、RO-data 458 B、RW-data 12 B、ZI-data 2,316 B；HEX 位于 `work/MDK-ARM/diandiandian/diandiandian.hex`。未烧录、未做硬件实测；CH2 中位/死区、实际升降方向、速度、细分及断联停车待实车验证。
