# 变更记录

## 2026-12-11

- 新增独立的 `stepper-board/` 步进电机控制板工程：右摇杆 Y 轴控制升降，保留其独立的 PB12–PB15、PA1/TIM2_CH2 和 PA15 配置，不修改 `xinban/` 底盘固件。
- 更新仓库说明、项目状态、协作边界和 Keil/CubeMX 构建输出忽略规则，明确两套工程对应不同控制板。
- 验证：Keil 工程 XML 可解析，22 个源文件引用均存在；应用和工程配置文件的 `git diff --check` 通过。环境没有 `UV4.exe`，尚未构建或硬件测试。
- 扩充仓库说明，新增 AI 协作规范、功能状态，以及硬件、接线和 PS2 通信文档。
- 从 `1` 分支移除 `robocon/` 旧工程，避免与 `xinban/` 混淆。旧固件与配套资料保留在 [整理前的 Git 快照](https://github.com/zhuosili/-robocon-2027-chassis-3/tree/b5296812c5daf5eb03b0d5135523110f023132b1/robocon)。
- 验证范围为文档链接、引脚和实现的静态核对、Git 改动范围，以及正式工程文件的前后 SHA-256 对比。

既有固件改动、AC5 构建结果和当时的实车待验证项见 [xinban/log.md](xinban/log.md)。
