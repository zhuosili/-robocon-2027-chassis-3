# 变更记录

## 2026-12-20 增加 SWE 平移模式

- 遥控模式下 SWE（CH9）下拨时 CH4 控制左右平移，上拨时保持原地转向；切换立即生效，CH3 可同时控制前后，沿用 CH4 20% 死区和 60% PWM 限幅。其他控制、视觉模式、失联停车及电机换向等待保持不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14,842 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,284 B、RAM=2,288 B。新 HEX：[diandiandian-branch2-swe-strafe-20261220-1300.hex](robocon/work/MDK-ARM/diandiandian/diandiandian-branch2-swe-strafe-20261220-1300.hex)；工作区已有 HEX 未覆盖。
- 使用真实控制和混控代码及模拟电机输出的主机测试覆盖方向、切换、混控、死区、失联与视觉模式隔离；SWE 实际通道值、横移方向和停车待实车验证。

## 2026-12-20 撤销锁定式按键横移

- 按用户要求撤销本次 KEY3/KEY4 锁定横移，恢复 CH3 前后、CH4 转向及遥控模式无横移的行为；其他控制和保护不变。按用户确认删除本次生成的 12:40 锁定横移 HEX。
- Keil 隔离完整构建：0 错误、87 警告，Code=14,838 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,280 B、RAM=2,288 B。HEX：`C:\Users\ASUS\.copilot\session-state\33b2f302-88f2-4cce-98e3-6090935bd53a\files\undo-toggle-strafe-build\MDK-ARM\diandiandian\diandiandian.hex`；其他已有 HEX 未覆盖。
- 使用真实控制和混控代码及模拟电机输出的主机测试通过：按键不影响底盘、CH3/CH4 驱动、失联及超时停车和视觉模式隔离。

## 2026-12-20 增加锁定式按键横移

- 遥控模式下 KEY3（CH15）/KEY4（CH14）上升沿切换左移/右移，再按同一键取消横移；反方向键切换方向，两键同时为高时忽略输入并保持原状态。单独横移为 50% PWM，支持 CH3/CH4 混控，混控上限保持 60%。
- 无效帧、失联或模式切换清除横移锁定；上电或恢复后须先松开两键再按下。无其他底盘输入时取消横移立即停止 PWM，保留电机 100 ms 换向保护。
- Keil 隔离完整构建：0 错误、86 警告，Code=15,038 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,480 B、RAM=2,288 B。HEX：`C:\Users\ASUS\.copilot\session-state\33b2f302-88f2-4cce-98e3-6090935bd53a\files\toggle-strafe-final\MDK-ARM\diandiandian\diandiandian.hex`；工作区已有 HEX 未覆盖。
- 使用真实控制、混控和电机驱动代码及模拟外设的主机测试通过：按键边沿与锁定、双键、换向、混控、失联及模式切换、PWM 清零和 100 ms 换向等待。实车方向及停车待验证。

## 2026-12-20 撤销本次 KEY3/KEY4 横移

- 按用户要求撤销本次按键横移，恢复 CH3 前后、CH4 转向及遥控模式无横移的行为；其他控制和保护不变。此前横移版 HEX 保留，但不对应当前源码。
- Keil 隔离完整构建：0 错误、87 警告，Code=14,838 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,280 B、RAM=2,288 B。HEX：`C:\Users\ASUS\.copilot\session-state\33b2f302-88f2-4cce-98e3-6090935bd53a\files\undo-strafe-build\MDK-ARM\diandiandian\diandiandian.hex`；已有 HEX 未覆盖。
- 使用真实控制和混控代码及模拟电机输出的主机测试通过：按键不影响底盘、CH3/CH4 驱动、失联及超时停车和视觉模式隔离。

## 2026-12-20 增加遥控按键横移

- KEY3（CH15）高值按住左移、KEY4（CH14）高值按住右移；松键或两键同按取消横移，可与 CH3/CH4 混控。单独横移为 50% PWM，混控上限保持 60%；视觉模式、失联停车和电机 100 ms 换向保护不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14,878 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,320 B、RAM=2,288 B。HEX：`C:\Users\ASUS\.copilot\session-state\33b2f302-88f2-4cce-98e3-6090935bd53a\files\strafe-build\MDK-ARM\diandiandian\diandiandian.hex`；工作区已有 HEX 未覆盖。
- 使用真实控制和混控代码及模拟电机输出的主机测试通过：左右、松键、双键、三轴混控、阈值、失联和超时停车及视觉模式隔离；按键电平、横移方向和实际停车待实车验证。

## 2026-12-20 将夹爪控制通道由 SWA（CH5）改为 SWD（CH8）

- 将 `robocon/work/Core/Inc/gripper_servo.h` 中 `GRIPPER_SBUS_CHANNEL` 由 `5U` 改为 `8U`，PA11 / TIM1_CH4 夹爪舵机改由 FS-ST16 SWD（SBUS CH8）控制；`gripper_servo.c` 同步将局部变量 `channel5` 改名为 `channel_raw` 并修正注释。原始值阈值 1024、开合方向参数 `GRIPPER_OPEN_SIGN`、上电 1500 us、833～1500 us 限幅、20 us/30 ms 速度及异常保持当前脉宽逻辑均保持不变。
- 同步更新 README、PROJECT_STATUS、Docs/FS-ST16-SBUS.md、Docs/Wiring.md 和 robocon/Docs/README.md 中的当前夹爪通道说明；历史 CH5（SWA）记录保留。
- Keil 完整重建：0 错误、0 警告，Code=16,202 B、RO-data=430 B、RW-data=12 B、ZI-data=2,260 B，Flash=16,644 B、RAM=2,272 B。新 HEX：`C:\Users\ABC20\Desktop\robocon-2027-chassis-3-branch-2\robocon\work\MDK-ARM\diandiandian\diandiandian.hex`（本地构建产物，未纳入提交）。SWD（CH8）实际通道值、开合方向与角度、速度及失联保持**待实车验证**。

## 2026-12-20 提高遥控模式底盘输出至 60%

- 应用户要求将 SBUS 遥控模式下底盘 PWM 限幅由 50% 调整为 60%；ESP32 视觉模式仍保持 40%。失联停车及四轮混控逻辑不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14,838 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,280 B、RAM=2,288 B。HEX：`robocon/work/MDK-ARM/diandiandian/diandiandian-branch2-remote60-20261220.hex`；原有 HEX 未覆盖。遥控模式下 60% 输出及方向**待实车验证**。

## 2026-12-20 提高遥控模式底盘输出

- 应用户要求将 SBUS 遥控模式下底盘 PWM 限幅由 40% 调整为 50%；ESP32 视觉模式仍保持 40%。失联停车及四轮混控逻辑不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14,838 B、RO-data=426 B、RW-data=16 B、ZI-data=2,272 B，Flash=15,280 B、RAM=2,288 B。HEX 已复制到正式工程输出目录：`robocon/work/MDK-ARM/diandiandian/diandiandian-branch2-remote50-20261220.hex`；原有 HEX 未覆盖。遥控模式下 50% 输出及方向**待实车验证**。

## 2026-12-20 降低步进目标速度

- 用户反馈 3000 pulse/s 版本出现丢步，将步进目标速度降至 2500 pulse/s；右摇杆死区、加速度和失联平滑减速停车保持不变。
- Keil 隔离完整构建：0 错误、87 警告，Code=14838 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15280 B、RAM=2288 B；新 HEX：`D:\gityi03\-robocon-2027-chassis-3\robocon\work\MDK-ARM\diandiandian\diandiandian-branch2-right-stick30-stepper2500-20261220.hex`，已有 HEX 未覆盖。
- 模拟外设测试通过：两轴死区边界、步进方向和 2500 pulse/s 目标频率、failsafe/超时减速停车及恢复。新速度下的丢步和停车表现待实车验证。

## 2026-12-20 调整右摇杆死区和步进速度

- CH1 舵机死区调整为单侧行程的 30%；CH2 步进死区调整为中位 ±246（约 30%），目标速度由 2000 提高到 3000 pulse/s。加速度保持 4000 pulse/s²，失联时仍平滑减速停车。
- Keil 隔离完整构建：0 错误、87 警告，Code=14838 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15280 B、RAM=2288 B；HEX：`C:\Users\ASUS\.copilot\session-state\7b4e688f-1741-467d-beef-e814374f2a81\files\right-stick-30-stepper-3000\MDK-ARM\diandiandian\diandiandian.hex`，工作区已有 HEX 未覆盖。
- 使用真实控制和步进代码的模拟外设测试通过：两轴死区边界、步进方向和目标频率、failsafe/超时减速停车及恢复。新参数的实物运行、温升和停车表现待验证。

## 2026-12-20 右摇杆控制旋转底座舵机

- 将 PA8 旋转底座舵机输入由 SWC（CH7）改为右摇杆左右（CH1）：左推沿用原 SWC 上推的顺时针输出，右推沿用原下推的逆时针输出；10% 死区内停止。保留失联、丢帧和视觉模式停止保护。
- Keil 隔离完整构建：0 错误、87 警告，Code=14838 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15280 B、RAM=2288 B；新 HEX：`C:\Users\ASUS\.copilot\session-state\7b4e688f-1741-467d-beef-e814374f2a81\files\ch1-servo-build\MDK-ARM\diandiandian\diandiandian.hex`，工作区已有 HEX 未覆盖。
- 使用模拟输出的主机测试验证 CH1 死区边界、CH7 不再控制舵机、其他控制及失联/视觉模式停止；实物方向、中位停止和失联停车待验证。

## 2026-12-20 撤销 KEY3/KEY4 底盘横移控制

- 按用户要求移除 KEY3（CH15）和 KEY4（CH14）的底盘横移映射；保留 CH3 前后、CH4 原地转向及其 20% 死区配置。
- 同步修正当前功能说明。Keil 隔离构建：0 错误、87 警告，Code=14782 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15224 B、RAM=2288 B。
- 构建 HEX 与已存在的 `D:\gityi03\-robocon-2027-chassis-3\robocon\work\MDK-ARM\diandiandian\diandiandian-branch2-ch4-deadzone20.hex` SHA-256 一致，故保留该 HEX、不另建副本。CH4 转向及横移相关行为仍待实车验证。

## 2026-12-20 新增 KEY3/KEY4 底盘横移

- FS-ST16 KEY3（CH15）按住控制左移，KEY4（CH14）按住控制右移；松开时横移分量为零，可与 CH3 前后和 CH4 转向混控。两键同时按下时底盘整体停止。
- 按下状态按 SBUS 通道值大于 1024 判断（沿用 KEY2 现有高值按下判断）。Keil 隔离构建：0 错误、87 警告，Code=14810 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15252 B、RAM=2288 B。
- 新 HEX：`D:\gityi03\-robocon-2027-chassis-3\robocon\work\MDK-ARM\diandiandian\diandiandian-branch2-key3-key4-strafe.hex`。已验证 Intel HEX 记录校验和；前两版独立 HEX 和工作区原 HEX 均未覆盖。按键通道电平和横移方向**待实车验证**。

## 2026-12-20 扩大 CH4 转向死区

- 为减少左摇杆前推时的轻微左右偏差误触发原地转向，将 CH4 死区由 10% 增至 20%；CH3 前后死区保持 10%。
- 使用当前工作区源码和配置进行 Keil 隔离构建：0 错误、87 警告，Code=14782 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15224 B、RAM=2288 B。
- 新 HEX：`D:\gityi03\-robocon-2027-chassis-3\robocon\work\MDK-ARM\diandiandian\diandiandian-branch2-ch4-deadzone20.hex`。已验证 Intel HEX 记录校验和；之前生成的 HEX 和工作区原 HEX 均未覆盖。实车转向响应**待验证**。

## 2026-12-20 将底盘原地转向改由 CH4 控制

- 将 FS-ST16 左摇杆左右（SBUS CH4）映射为底盘原地转向：左移左转、右移右转；右摇杆左右（CH1）不再控制底盘，横移继续关闭。
- CH3 前后及其他控制功能保持不变。使用当前工作区源码和配置进行 Keil 隔离构建：0 错误、87 警告，Code=14762 B、RO-data=426 B、RW-data=16 B、ZI-data=2272 B，Flash=15204 B、RAM=2288 B。
- 新 HEX：`D:\gityi03\-robocon-2027-chassis-3\robocon\work\MDK-ARM\diandiandian\diandiandian-branch2-ch4-turn.hex`。已验证 Intel HEX 记录校验和；原有 `diandiandian.hex` 未覆盖。方向和实车运行**待验证**。

## 2026-12-20 移除 CH4 底盘横移控制

- 手动遥控模式不再将 FS-ST16 左摇杆左右（SBUS CH4）输入映射到底盘横移；CH3 前后、CH1 原地转向及其他控制功能保持不变。
- 同步更新 README、项目状态和 SBUS/手柄映射说明。实车测试**待验证**；Keil 构建结果见下一条记录。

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
