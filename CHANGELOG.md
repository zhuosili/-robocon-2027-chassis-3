# 变更记录

## 2026-12-17

- 删除不再使用的 `xinban/` PS2 底盘工程，正式固件统一为 `robocon/work/` 下的 FS-ST16 SBUS 底盘与夹爪舵机工程。
- 更新根目录 [README.md](README.md)、[AGENTS.md](AGENTS.md)、[PROJECT_STATUS.md](PROJECT_STATUS.md)，把工程入口、手柄方案和验证状态切换到 FS-ST16。
- 更新根目录 [Docs/Hardware.md](Docs/Hardware.md)、[Docs/Wiring.md](Docs/Wiring.md)，并将原 `Docs/PS2-Protocol.md` 改写为 [Docs/FS-ST16-SBUS.md](Docs/FS-ST16-SBUS.md)。
- 验证范围：检查文档引用和过期的 xinban/PS2 当前方案说明，核对 `robocon/work/` 源码、CubeMX 配置和 HEX 未被本次改动影响。本次未执行 Keil 编译、烧录或实车测试。

## 2026-12-11

- 扩充仓库说明，新增 AI 协作规范、功能状态，以及硬件、接线和 PS2 通信文档。
- 从 `1` 分支移除 `robocon/` 旧工程，避免与 `xinban/` 混淆。旧固件与配套资料保留在 [整理前的 Git 快照](https://github.com/zhuosili/-robocon-2027-chassis-3/tree/b5296812c5daf5eb03b0d5135523110f023132b1/robocon)。
- 验证范围为文档链接、引脚和实现的静态核对、Git 改动范围，以及正式工程文件的前后 SHA-256 对比。

既有固件改动、AC5 构建结果和当时的实车待验证项见 `xinban/log.md`（该工程已于 2026-12-17 移除，历史可在 Git 中查阅）。
