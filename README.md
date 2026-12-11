# -robocon-2027-chassis-3

神秘乙组电控组

加油加油

本仓库包含两块独立控制板的 STM32F103C8T6 固件：[xinban/](xinban/) 是四轮 X 型麦克纳姆底盘工程，[stepper-board/](stepper-board/) 是爪夹丝杆步进电机工程。两者各自使用独立 MCU 和 Keil/CubeMX 工程，不要把一个工程的外设配置合并到另一个工程。

## 目录

| 路径 | 用途 |
| --- | --- |
| [xinban/](xinban/) | 正式固件工程，包含应用代码、HAL/CMSIS、CubeMX 配置、Keil 工程和 VS Code 任务 |
| [stepper-board/](stepper-board/) | 独立步进电机控制板工程；PS2 右摇杆 Y 轴控制爪夹升降 |
| [AGENTS.md](AGENTS.md) | 团队协作和 AI 辅助开发约定 |
| [CHANGELOG.md](CHANGELOG.md) | 仓库变更记录 |
| [PROJECT_STATUS.md](PROJECT_STATUS.md) | 功能进度、证据和待验证项 |
| [Docs/](Docs/) | [硬件资料](Docs/Hardware.md)、[接线和引脚](Docs/Wiring.md)、[PS2 通信协议](Docs/PS2-Protocol.md) |
| [具体信息.md](具体信息.md)、[具体信息.assets/](具体信息.assets/) | 原始需求和电机参数图 |

旧工程及其资料可从 [整理前的 Git 快照](https://github.com/zhuosili/-robocon-2027-chassis-3/tree/b5296812c5daf5eb03b0d5135523110f023132b1/robocon) 查阅。

## 开发方式

1. 在 VS Code 中把仓库内的 `xinban/` 文件夹作为工作区打开，使任务中的 `${workspaceFolder}` 指向正式工程。STM32CubeMX 配置入口为 [xinban.ioc](xinban/xinban.ioc)，其中记录了 CubeMX 6.18.1 和 STM32Cube FW_F1 V1.8.7。
2. 在 Keil MDK v5 中打开 [xinban.uvprojx](xinban/MDK-ARM/xinban.uvprojx)，选择 `xinban` 目标。工程配置使用 ARM Compiler 5，已有编译记录使用 AC5 5.06 update 7。
3. 使用现有 `Build xinban (Keil AC5)` 任务，或在 PowerShell 中向 [build-ac5-lite.cmd](xinban/MDK-ARM/build-ac5-lite.cmd) 传入本机 `UV4.exe` 路径。VS Code 任务和 IntelliSense 的本机路径可分别查看 [tasks.json](xinban/.vscode/tasks.json) 和 [c_cpp_properties.json](xinban/.vscode/c_cpp_properties.json)。路径不匹配时可直接使用命令行或 Keil。
4. 使用 ST-Link 烧录前，先在 Keil 中确认 SWD 能连接目标。VS Code 的 `Flash xinban (ST-Link)` 任务会先编译再烧录。构建的 HEX 位于 [xinban/MDK-ARM/xinban/xinban.hex](xinban/MDK-ARM/xinban/xinban.hex)，构建可能覆盖该文件。
5. 步进电机控制板使用独立配置：CubeMX 文件为 [firmware.ioc](stepper-board/firmware.ioc)，Keil 工程为 [firmware.uvprojx](stepper-board/MDK-ARM/firmware.uvprojx)。该板的 PS2 接收器使用 PB12–PB15，STEP 为 PA1/TIM2_CH2，DIR 为 PA15；这些引脚只对应步进电机控制板。

从仓库根目录运行时，将示例里的 Keil 安装路径换成本机路径。

```powershell
& '.\xinban\MDK-ARM\build-ac5-lite.cmd' 'C:\Keil_v5\UV4\UV4.exe'
```

底盘参数集中在 [chassis_config.h](xinban/Core/Inc/chassis_config.h)。步进电机工程的参数和行为见其源码及 [stepmotor.h](stepper-board/Inc/stepmotor.h)。步进电机工程没有行程限位，初次测试需人工看护。协作时可从 `1` 分支建立任务分支，完成后在变更记录中注明影响范围和验证结果。
