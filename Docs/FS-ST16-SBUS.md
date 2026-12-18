# FS-ST16 / SBUS 通信协议

本页记录当前固件使用的 FS-ST16 SBUS 子集，依据 [sbus.c](../robocon/work/Core/Src/sbus.c)、[usart.c](../robocon/work/Core/Src/usart.c)、[control.c](../robocon/work/Core/Src/control.c) 和 [sbus.h](../robocon/work/Core/Inc/sbus.h)；旋转底座舵机见 [servo.c](../robocon/work/Core/Src/servo.c)，夹爪舵机见 [gripper_servo.c](../robocon/work/Core/Src/gripper_servo.c) 和 [gripper_servo.h](../robocon/work/Core/Inc/gripper_servo.h)，步进升降部分见 [stepper.c](../robocon/work/Core/Src/stepper.c) 和 [stepper.h](../robocon/work/Core/Inc/stepper.h)。

## 串口与帧格式

- FS-ST16 接收机的 SBUS 输出接 STM32 USART1：PA10 为 RX，PA9 为 TX（当前控制路径不使用 TX）。
- USART1 配置为 100000 baud、9 位字长（8 数据位 + 偶校验）、2 停止位，即 8E2；使用接收空闲中断接收。
- 每帧 25 字节：
  - 第 0 字节为帧头 `0x0F`。
  - 第 1～22 字节包含 16 路 11-bit 通道，低位在前依次打包。
  - 第 23 字节为状态标志，bit2（`0x04`）表示帧丢失，bit3（`0x08`）表示 failsafe。
  - 第 24 字节满足 `0x00` 或 `(byte & 0xCF) == 0x04` 时接受该帧。
- 收到非法帧时清除 `SBUS_FLAG_HAS_FRAME`；UART 错误回调会中止当前接收、清除溢出标志并重新启动接收。
- 主循环通过 `SBUS_GetState()` 读取快照；读取期间短暂关闭中断，避免 16 路通道和标志在复制时被接收中断改写。

## 通道映射

当前 `control.c` 使用的通道范围按最小 172、中点 992、最大 1811 归一化，超界值会被钳位。

| SBUS 通道 | 输入 | 控制内容 |
| --- | --- | --- |
| CH3 | 左摇杆上下 | 前进/后退；正值为前进，负值为后退 |
| CH4 | 左摇杆左右 | 左右横移；通道正值为右，控制计算中取负作为左移 |
| CH1 | 右摇杆左右 | 原地转向；正值为顺时针，负值为逆时针 |
| CH7 | SWC 拨杆 | 旋转底座舵机：前推（原始值小于 582）顺时针，后推（大于 1401）逆时针，中间停止 |
| CH6 | SWB 拨杆 | 传送带舵机：上推（原始值大于 1401）顺时针前送，下推（小于 582）逆时针回送，中间停止 |
| CH5 | SWA 拨杆 | 夹爪舵机：原始值小于 1024 张开，大于 1024 闭合，等于 1024 保持当前位置 |
| CH2 | 右摇杆上下 | 步进电机升降：原始值增大（上推）对应上升，减小（下拉）对应下降；中位及 ±80 死区内停止 |

底盘 CH1、CH3、CH4 各轴使用 10% 死区；超出死区即视为满量程，每轴只有 -1/0/+1 三档，轮速固定为 40% 占空比，不随推杆幅度变化，多轴同时推时按比例合成且最大轮速仍为 40%。夹爪的 CH5 阈值使用原始 11-bit 通道值 1024，不按底盘摇杆归一化。

## 底盘、舵机与步进行为

- **底盘驱动**：只要当前帧有效且未报告 failsafe，每个新帧即按 CH1、CH3、CH4 驱动底盘，无需回中解锁。
- **底盘输出**：通过 [chassis.c](../robocon/work/Core/Src/chassis.c) 进行 X 型麦轮混控，PWM 上限为 40%，四轮同时超限时等比例缩放；换向由 [motor.c](../robocon/work/Core/Src/motor.c) 处理。
- **旋转底座舵机输出**：只要当前帧有效且未报告 failsafe，就按 CH7 控制 PA8 / TIM1_CH1：低于 582 调用顺时针接口，高于 1401 调用逆时针接口，中间调用停止接口。当前目标速度指令为 100%，停止脉宽 1500 us，两侧最大脉宽 500/2500 us。
- **传送带舵机输出**：只要当前帧有效且未报告 failsafe，就按 CH6 控制 PA9 / TIM1_CH2：高于 1401 顺时针前送，低于 582 逆时针回送，中间停止。目标速度指令为 100%，停止脉宽 1500 us，两侧最大脉宽 500/2500 us。
- **夹爪舵机输出**：按 CH5 原始值独立更新 PA11 / TIM1_CH4：低于 1024 时脉宽每 30 ms 增加 20 us，高于 1024 时每 30 ms 减少 20 us，等于 1024 保持。上电起始 1500 us，限幅 833～1500 us（约 30°～90°），不等待底盘三帧回中解锁。无有效帧、丢帧、failsafe 或超过 80 ms 未收到有效帧时保持当前脉宽；恢复后首个指令只走一个正常步长，不补偿中断时间。
- **步进输出**：只要当前帧有效且未报告 failsafe，就按 CH2 原始值调用 `Stepper_SetSbusChannel()`；不等待底盘三帧回中解锁。中心 992、死区 ±80，有效行程到 ±820，目标速度范围 80～1200 pulse/s、加速度 2000 pulse/s²。PA1 / TIM2_CH2 输出 STEP，PA15 输出 DIR，DIR 建立等待 1 ms；默认按全步（200 步/圈、导程 4 mm）计算，实际速度取决于 DRV8825 细分。
- **失联与超时**：没有 `SBUS_FLAG_HAS_FRAME`、距离上一有效帧达到 50 ms，或状态标志包含帧丢失/failsafe 时，控制逻辑立即调用 `Servo_Stop()`、`ConveyorServo_Stop()` 和 `Chassis_Stop()`，并将步进目标置中，由 `Stepper_Update()` 平滑减速停车；夹爪由 `Gripper_Task()` 按自身 80 ms 超时和状态标志保持当前脉宽。有效帧恢复后，底盘、步进、传送带和夹爪直接跟随各自通道。
- **新帧判定**：只有 `frame_sequence` 发生变化的帧才会驱动底盘，避免主循环重复使用同一帧。

## 验证说明

2026-12-14 的记录显示用户报告 FS-ST16 底盘和 SWC 舵机测试通过，但具体用例清单以及失联/failsafe 专项覆盖范围尚未补充。2026-12-17 将 FS-ST16 步进升降模块和夹爪舵机模块迁移到分支 2；Keil 全量构建通过（0 错误、0 警告，Code=16,402 B、RO-data=422 B、RW-data=12 B、ZI-data=2,316 B），当前版本已复用现有 `sbus.c`，未合并 `servo-jiazhua` 自带的 `fsst16_sbus.c`。步进实际升降方向、DRV8825 细分/限流、失联停车和温升，以及夹爪实际角度、开合方向、失联保持行为仍需实车验证。当前验证状态见 [项目状态](../PROJECT_STATUS.md)。
