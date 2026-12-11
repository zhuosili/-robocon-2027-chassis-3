# 接线与引脚

依据 [原始需求](../具体信息.md)、[CubeMX 配置](../xinban/xinban.ioc)、[电机驱动源码](../xinban/Core/Src/chassis_drive.c)及 [PS2 源码](../xinban/Core/Src/ps2_pad.c)整理。资料记录了设计接线，实车方向校验见 [项目状态](../PROJECT_STATUS.md)。

## 接线图

```text
                         电机动力电源 12 V
                                 |
STM32 --- PWM / IN1 / IN2 ---> MD240A --- A/B/C/D ---> 四个电机
  |                             |
  |                             +--- 逻辑电源和 STBY 接 3.3 V
  +--- CLK / CS / CMD --------> PS2 接收器（3.3 V）
  +--- DAT -------------------< PS2 接收器

STM32 板卡电源输入 5 V。主控、驱动板、接收器及动力电源共地。
```

## 四轮驱动

| 驱动通道 | 电机和轮位 | PWM | IN1 | IN2 |
| --- | --- | --- | --- | --- |
| A | 1 号，右前 FR | PB6 / TIM4_CH1 | PA5 | PA4 |
| B | 2 号，右后 RR | PB1 / TIM3_CH4 | PA6 | PB3 |
| C | 3 号，左前 FL | PB9 / TIM4_CH4 | PB7 | PB8 |
| D | 4 号，左后 RL | PB0 / TIM3_CH3 | PB5 | PB4 |

按原始接线记录，各电机正端接对应通道的 O1。以 1、3 号电机所在一侧为车头。车体 X 轴朝前，Y 轴朝左，俯视逆时针为正。单轮正转时轮顶朝车头方向运动。

## PS2 接收器

| 信号 | STM32 引脚 | 相对 MCU 的方向 |
| --- | --- | --- |
| CLK | PB12 | 输出 |
| CS | PB13 | 输出，低电平选中 |
| CMD | PB14 | 输出 |
| DAT | PB15 | 输入 |

## 保留及外设引脚

| 引脚 | CubeMX 配置或用途 |
| --- | --- |
| PA0 | `TIM2_CH1_ETR`，队友保留 |
| PA7 | `TIM3_CH2`，队友保留 |
| PA13 / PA14 | SWDIO / SWCLK |
| PB10 / PB11 | I2C2 SCL / SDA |
| PA2 / PA3 | USART2 TX / RX 已在 CubeMX 分配。正式固件的主函数当前没有调用 USART2 初始化 |

I2C2 的实际外部设备连接和用途待确认。SWD 烧录验证状态见 [项目状态](../PROJECT_STATUS.md)。
