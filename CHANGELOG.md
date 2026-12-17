# 变更记录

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
