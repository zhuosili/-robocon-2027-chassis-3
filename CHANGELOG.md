# 变更记录

## 2026-12-11

### MG996R 夹爪控制（分支 `servo/jiazhua`，提交 `7763522`）

- 在 `ps2_pad.h/.c` 中解码 L1、L2，在 `chassis_drive.c` 中复用现有轮询和超时判定。新增 `gripper_servo.h/.c` 实现非阻塞开合，`chassis_config.h` 集中管理标定开关、起始角、限位、速度和方向。
- 在 `xinban.ioc` 和 `tim.c` 中将 TIM1 公共周期设为 20 ms，PA8/CH1 共享该周期。夹爪使用 PA11/CH4。已将新源文件加入 `xinban.uvprojx` 的 `xinban` 目标。
- Keil AC5 5.06 update 7 全量编译默认配置通过，0 错误、0 警告，Flash 7,756 B，RAM 2,048 B。隔离构建生成的 HEX 为 `C:\Users\ABC20\AppData\Local\Temp\xinban-gripper-633ef3b6444b48dda7fbd9f115960afc\xinban\MDK-ARM\xinban\xinban.hex`。
- 模拟 PS2 帧的软件测试通过，覆盖未标定时禁止输出、首次单按启动、双向开合、松键和双键保持、限位、方向修正及超时恢复。不同轮询间隔下，连续按住 2 秒的目标角变化均为 90°。底盘异常停车及看门狗复位后的回中检查通过。实物标定及带载验证待完成。

### 仓库文档与整理

- 扩充仓库说明，新增 AI 协作规范、功能状态，以及硬件、接线和 PS2 通信文档。
- 从 `1` 分支移除 `robocon/` 旧工程，避免与 `xinban/` 混淆。旧固件与配套资料保留在 [整理前的 Git 快照](https://github.com/zhuosili/-robocon-2027-chassis-3/tree/b5296812c5daf5eb03b0d5135523110f023132b1/robocon)。
- 验证范围为文档链接、引脚和实现的静态核对、Git 改动范围，以及正式工程文件的前后 SHA-256 对比。

既有固件改动、AC5 构建结果和当时的实车待验证项见 [xinban/log.md](xinban/log.md)。
