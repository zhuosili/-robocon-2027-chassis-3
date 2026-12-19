# 变更记录

## 2026-12-19 分支 3 使用 VRA 控制 PA8

- 按用户确认改为 CH11（VRA）控制 PA8：中点两侧 10% 死区内输出 1500 us，右转超出死区输出 2500 us，左转超出死区输出 500 us；死区外为固定 100% 速度指令，失联和视觉模式仍输出停止脉宽。PA9 输出保持移除。
- Keil 隔离完整构建：0 错误、87 警告，Code=14662 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15104 B、RAM=2288 B；新 HEX：`C:\Users\ASUS\.copilot\session-state\b8271aa8-e678-4d97-80b6-52eb90b6e9f1\files\branch3-vra\MDK-ARM\diandiandian\diandiandian.hex`。工作区已有 HEX 未覆盖。
- 用桩接口运行实际控制和舵机源码的软件测试，覆盖 10% 死区边界、固定速度、CH6/CH7 不影响、帧丢失/failsafe、50 ms 超时、恢复和视觉模式停车；PA8 波形、实际方向及失联停车待实物验证。用户反馈此前 SWB 版烧录并校验后仍由 SWC 控制，原因待确认。

## 2026-12-19 分支 3 使用 SWB 控制 PA8

- 移除 PA9 / TIM1_CH2 舵机接口、初始化、GPIO/定时器及 `.ioc` 配置；PA8 / TIM1_CH1 改由 SWB（CH6）控制，上推 2500 us、下推 500 us、中位 1500 us，SWC（CH7）不再控制舵机。保留失联和视觉模式停止脉宽，其他通道不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14598 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15040 B、RAM=2288 B；新 HEX：`C:\Users\ASUS\.copilot\session-state\b8271aa8-e678-4d97-80b6-52eb90b6e9f1\files\branch3-swb\MDK-ARM\diandiandian\diandiandian.hex`。工作区已有 HEX 未覆盖。
- 用桩接口运行实际控制和舵机源码的软件测试，覆盖 SWB 阈值、CH7 不影响、帧丢失/failsafe、50 ms 超时、恢复和视觉模式停车；PA8 波形、实际方向及失联停车待实物验证。

## 2026-12-19 传送带输出改回 PA9

- 按用户要求改回 PA9/TIM1_CH2 普通 PWM，取消 PB14 互补输出配置。传送带与 PA8 底座舵机继续共用脉宽计算；SWB、失联及视觉模式停止逻辑不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14854 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15296 B、RAM=2288 B；HEX：`C:\Users\ASUS\.copilot\session-state\8cb7add5-afa0-44c4-b7e6-0d38898ed66d\files\pa9-servo\MDK-ARM\diandiandian\diandiandian.hex`。工作区已有 HEX 未覆盖。
- 用户此前反馈 PA9 损坏，本次仅完成离线构建；PA9 波形、传送带方向、中位、失联和视觉模式停止均待验证。

## 2026-12-19 传送带 PWM 迁移至 PB14

- 根据 PA9 损坏的用户反馈，将传送带从 PA9/TIM1_CH2 迁移至 PB14/TIM1_CH2N；互补输出设为低极性，使高电平脉宽仍为 500/1500/2500 us。SWB 通道映射及失联、视觉模式停止逻辑不变，其他 TIM1 通道及周期不变。
- 按用户要求删除应用层 `i2c.c`（`i2c.h` 已在工作区删除），移除主程序的 I2C2 初始化及 Keil 工程引用，并手动移除 `.ioc` 中的 I2C2 配置；I2C2 不再初始化，原 I2C2 外设不可使用。HAL 驱动未删除。
- PB14 实际配置在 `tim.c` 用户代码中；`.ioc` 的 TIM1 引脚仍记录原 PA9，尚未同步，未重新生成 CubeMX 工程。
- 更正此前视觉模式文档：夹爪仍独立响应有效的 CH5，视觉模式不会使夹爪保持当前位置。
- 使用当前源码隔离完整构建：0 错误、87 警告，Code=15550 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15992 B、RAM=2288 B；新 HEX 已复制至 `D:\gityi03\-robocon-2027-chassis-3\robocon\work\MDK-ARM\diandiandian\diandiandian.hex`。PB14 波形、方向、中位、失联及视觉模式停车待实物验证。
- 用户反馈：临时 SWC 同控诊断版交叉接线后，连接 PA8 的舵机转动，连接 PB14 的舵机不转；原因待排查。诊断版未并入正式源码。

## 2026-12-19 新增 ESP32 视觉模式

- 新增 `Core/Src/Chassis_Command.c`、`Core/Inc/Chassis_Command.h`（来自 `mingjie-ui/Robot_Vision_Redo` 的 `STM32/END`），通过 USART2（PA2/PA3，115200 8N1）与 ESP32 通信：每 250 ms 发送心跳 `hi`，接收 `L/R/F` 行指令（原地左转/原地右转/前进，固定 40% 占空比，300 ms 超时停车），KEY2 触发发送 `tp`。
- `control.c` 增加模式切换：SWF（CH10）低位为遥控模式，高位为 ESP32 模式（连续 3 帧确认，切换时底盘停车）；CH12 大于 1024 时在 ESP32 模式下产生 KEY2 事件。ESP32 模式下忽略全部遥控输入，底座舵机、传送带和步进停止，夹爪保持当前位置，底盘由 `Chassis_Command` 控制。
- 底盘、电机、舵机、SBUS 等代码仍以本分支为准，未迁移视觉仓库的旧底盘代码；Keil 构建 0 错误，上板与联调**待验证**。
- Keil 构建日志不入库，输出的 HEX 位于 `robocon/work/MDK-ARM/diandiandian/diandiandian.hex`。

## 2026-12-18 遥控参数调整

- 底盘改为 10% 死区、固定 40% 占空比，并取消三帧回中解锁；步进改为定速 2000 pulse/s、加速度 4000 pulse/s²。传送带舵机实车仍不转，**待排查**。

## 2026-12-17 新增 SWB 传送带舵机控制

- 使用 FS-ST16 SBUS CH6（SWB）控制 PA9 / TIM1_CH2 的 360° 连续旋转舵机：上推顺时针前送，下推逆时针回送，中位和无效/失联状态停止；保留 CH7 对 PA8 旋转底座舵机的控制。
- 在 TIM1 增加 CH2 的 50 Hz PWM；USART1 改为仅接收，停用未使用的 PA9 TX，避免与传送带 PWM 复用冲突；同步更新 CubeMX 配置和接线/协议文档。
- 代码与静态配置已更新；Keil 构建、实车方向、1500 us 中位停止和 5 V 供电/共地仍待验证。

## 2026-12-17 合并 FS-ST16 夹爪舵机控制

- 从 `所有分支/servo-jiazhua` 仅迁移夹爪舵机控制：新增 `robocon/work/Core/Src/gripper_servo.c`、`Core/Inc/gripper_servo.h`，PA11 / TIM1_CH4 由 FS-ST16 SBUS CH5（SWA）控制；保留上电 1500 us、833～1500 us 限幅、20 us/30 ms 开合速度和异常时保持当前脉宽的原行为。
- 复用当前 `robocon/work/Core/Src/sbus.c` 的 SBUS 快照，不引入 `servo-jiazhua` 的 `fsst16_sbus.c/.h`、PS2 或旧底盘代码；现有 PA8 旋转底座（CH7/SWC）、底盘、步进和失联保护保持不变。
- Keil 全量构建通过：0 Error(s), 0 Warning(s)；Program Size：Code=16,402 B、RO-data=422 B、RW-data=12 B、ZI-data=2,316 B；HEX 位于 `robocon/work/MDK-ARM/diandiandian/diandiandian.hex`。夹爪实际角度、方向和失联保持行为待实车验证。

## 2026-12-17 清理 xinban 并统一文档

- 删除不再使用的 `xinban/` PS2 底盘工程，正式固件统一为 `robocon/work/` 下的 FS-ST16 SBUS 底盘与夹爪舵机工程。
- 更新根目录 [README.md](README.md)、[AGENTS.md](AGENTS.md)、[PROJECT_STATUS.md](PROJECT_STATUS.md)，把工程入口、手柄方案和验证状态切换到 FS-ST16。
- 更新根目录 [Docs/Hardware.md](Docs/Hardware.md)、[Docs/Wiring.md](Docs/Wiring.md)，并将原 `Docs/PS2-Protocol.md` 改写为 [Docs/FS-ST16-SBUS.md](Docs/FS-ST16-SBUS.md)。
- 验证范围：检查文档引用和过期的 xinban/PS2 当前方案说明，核对 `robocon/work/` 源码、CubeMX 配置和 HEX 未被本次改动影响。本次未执行 Keil 编译、烧录或实车测试。

## 2026-12-11

- 扩充仓库说明，新增 AI 协作规范、功能状态，以及硬件、接线和 PS2 通信文档。
- 从 `1` 分支移除 `robocon/` 旧工程，避免与 `xinban/` 混淆。旧固件与配套资料保留在 [整理前的 Git 快照](https://github.com/zhuosili/-robocon-2027-chassis-3/tree/b5296812c5daf5eb03b0d5135523110f023132b1/robocon)。
- 验证范围为文档链接、引脚和实现的静态核对、Git 改动范围，以及正式工程文件的前后 SHA-256 对比。

既有固件改动、AC5 构建结果和当时的实车待验证项见 `xinban/log.md`（该工程已于 2026-12-17 移除，历史可在 Git 中查阅）。
