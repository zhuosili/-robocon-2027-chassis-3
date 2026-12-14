# 变更记录

## 2026-12-14

### 夹爪限幅调整为 30°～90°（`servo/jiazhua`）

- 修改 `xinban/Core/Inc/chassis_config.h` 夹爪参数区：按现有舵机标称线性关系将脉宽限制从 1500～1889 µs（90°～125°）改为 833～1500 µs（30°～90°），上电起始保持 1500 µs（90° 张开端）。上拨仍增大脉宽至 90° 张开，下拨减小脉宽至 30° 闭合；开合速度不变。
- 同步更新 `PROJECT_STATUS.md` 中的当前夹爪配置。改动仅涉及参数和文档，待编译与实物验证。

### FS-ST16 SBUS 控制夹爪并限制舵机行程（`servo/jiazhua`）

- 新增 USART1/PA10 的非阻塞 SBUS 接收和 CH5 解码；夹爪改由 SWA 上拨（CH5-）张开、下拨（CH5+）闭合。PS2 仍用于底盘，底盘混控与电机驱动逻辑未改。
- 按现有标称脉宽映射，将夹爪限制在 1500～1889 µs（约 90°～125°），上电起始为 1500 µs；无效、丢帧、failsafe 或 80 ms 超时均保持最后脉宽。
- 涉及 `fsst16_sbus.c/.h`、`gripper_servo.c/.h`、`chassis_config.h`、`chassis_drive.c`、`main.c`、`usart.c/.h`、`stm32f1xx_it.c/.h`、`xinban.ioc`、`xinban.uvprojx`。
- PowerShell 向量复核通过，覆盖 CH5 位解码、丢帧/failsafe 标志、限幅和反向离开端点。Keil AC5 本次未编译：本机无可用 UV4/MDK-Lite map，直接调用编译器亦因许可环境缺失失败；未生成新 HEX，编译错误/警告数及 Flash/RAM 占用待确认。烧录与实物动作待验证。

## 2026-12-12

### 夹爪直接调节 PWM 脉宽（`servo/jiazhua`）

- 修改 `gripper_servo.c`、`gripper_servo.h` 及 `chassis_config.h` 的夹爪参数区。移除软件目标角和上一帧方向记录，直接在 500～2500 µs 范围内调节脉宽。上电输出 1500 µs，开、合速度均为每 30 ms 改变 20 µs，等效于原来的 60°/s。
- 通信异常时保持最后脉宽，恢复首帧只走一个正常轮询步长。模拟测试通过，覆盖长按、松键与双键保持、换向、两端到限后反向、交替异常帧和持续失联 5 秒后的恢复。
- Keil AC5 全量编译通过，0 错误、0 警告，Flash 7,888 B，RAM 2,048 B。隔离构建生成的 HEX 为 `C:/Users/ABC20/AppData/Local/Temp/gripper-pulse-1797067482359/xinban/MDK-ARM/xinban/xinban.hex`。

### 夹爪开合目标角速度调至 60°/s（`servo/jiazhua`）

- 在 `xinban/Core/Inc/chassis_config.h` 中将 `GRIPPER_OPEN_DEG_PER_S` 和 `GRIPPER_CLOSE_DEG_PER_S` 从 45 调至 60。本次固件差异仅涉及这两个参数。
- Keil AC5 全量编译通过，0 错误、0 警告，Flash 7,940 B，RAM 2,048 B。隔离构建生成的 HEX 为 `C:/Users/ABC20/AppData/Local/Temp/gripper-speed60-10cdca6adc684908b088723e97e6860d/xinban/MDK-ARM/xinban/xinban.hex`。
- 本次验证止于编译。60°/s 版本尚未烧录，实际开合速度及长按时的流畅度待验证。

## 2026-12-11

### 夹爪上电转到 90° 并保持（`servo/jiazhua`）

- 在 `gripper_servo.c` 的初始化函数中先装入 1500 µs 脉宽再启动 CH4，同步更新 `gripper_servo.h` 和 `chassis_config.h` 的注释。手柄未连接时也会输出起始角。
- 模拟测试通过，验证了初始化立即输出中位、L1/L2 开合、松键和双键保持、角度边界及超时恢复。实物动作待验证。
- Keil AC5 全量编译 0 错误、0 警告，Flash 7,944 B，RAM 2,048 B。隔离构建 HEX 为 `C:/Users/ABC20/AppData/Local/Temp/gripper-poweron-1797001826130/xinban/MDK-ARM/xinban/xinban.hex`。

### 夹爪首次按键启动（`servo/jiazhua`）

- 修改 `chassis_config.h` 和 `gripper_servo.c`，移除标定开关和机械限位参数。上电无脉冲，首次单按从 90° 指令开始，长按 L1/L2 以 45°/s 增减目标角，仅限制在舵机标称 0～180° 内。
- 模拟 PS2 帧验证通过，覆盖启动、双向行程、松键与双键保持、角度边界、通信异常及恢复。实物运行待验证。
- Keil AC5 全量编译 0 错误、0 警告，Flash 7,924 B，RAM 2,048 B。隔离构建 HEX 为 `C:/Users/ABC20/AppData/Local/Temp/gripper-buttons-1797001308236/xinban/MDK-ARM/xinban/xinban.hex`。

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
