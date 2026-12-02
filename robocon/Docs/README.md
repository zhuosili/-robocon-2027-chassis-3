# ROBOCON 资料索引

## 接线、硬件、通信与考核资料

| 资料 | 位置或来源 | 确认情况 |
| --- | --- | --- |

| 当前代码与接口映射 | `../PROJECT_STATUS.md`、`../Current/diandiandian.ioc` | 可查工程配置。实物核对后补充最终接线表、外设型号及供电资料 |
| V003 四轮实物线束 | `四个轮位电机与驱动板连接方式.jpg`、`硬件接线方式.jpg`，项目负责人 2026-12-01 确认 | 驱动板 1 A/B 对应右前/右后，驱动板 2 A/B 对应左后/左前。MCU 方向脚和 PWM 与 `.ioc` 对应。单轮方向和滚子布局待复测。麦轮直径 8 cm |
| PCB 原理图 | `乙组小车板原理图（2）(1).pdf` | 方向脚和 PWM 与实车接线资料一致。实车 STBY 经负责人确认为 5 V，PCB 图标注 3.3 V，PCB 实物供电和轮位待核对 |
| PS2 手柄按键映射 | `按键映射方案.jpg` | V003 使用左摇杆前后与横移、右摇杆横轴原地转向、SELECT 刹车 |
| V002 历史轮位 | 项目负责人 2026-11-30 确认，见 V002 备份状态快照 | V002 把驱动板 1 A/B 标作左前/左后、驱动板 2 A/B 标作右后/右前 |
| PS2 与 ESP32 通信 | PS2 源码在 `../Current/Core/Src/ps2.c`。USART2 接口见状态文档 | PS2 实现可查。ESP32 帧格式和命令表待确认 |
| 电机 4 历史说明 | `../Current/MOTOR4_CHECK.txt`，同时包含在初始备份 | 文档明确适用于旧 `motor1234(left)`，所列诊断 HEX 和验证记录沿用其历史归属 |

其它信息可以看文件夹Docs

## 历史工程位置

以下目录均在 `C:\Users\ABC20\Desktop\diandiandian`，另有对应同名副本位于 `C:\Users\ABC20\Desktop\ok\diandiandian`。保留原路径，历史副本的开发先后和通过状态以原始证据为准。

| 目录 | 可确认的信息 |
| --- | --- |
| `ps2c - select - 3` | 当前打开的源工程，已作为 V000。与 `ok\diandiandian` 下的同名副本逐项比对，文件和目录一致 |
| `ps2c - select - 2` | 与 V000 的 CubeMX 和 Keil 主文件一致，`control.c` 的逐轴死区不同于 V000 的径向死区 |
| `ps2controldipan - select` | 含 Select 控制和底盘模块，`.ioc` 及底盘、电机源码与 V000 有差异 |
| `ps2controldipan` | 含 PS2 底盘控制，`.ioc`、Keil 工程和主程序与 V000 有差异 |
| `motor1`、`motor1234(forward)`、`motor1234(left)` | 电机试验副本。主程序各异，左移副本还包含不同的 CubeMX 配置 |

资料得到确认后，补记来源、日期、适用工程或赛事版本，以及相关接口改动。提供实测证据时，同时更新项目状态。
