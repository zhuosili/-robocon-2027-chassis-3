# 接线与引脚

依据 [CubeMX 配置](../robocon/work/diandiandian.ioc)、[FS-ST16/SBUS 协议](FS-ST16-SBUS.md)以及 [robocon/work 源码](../robocon/work/Core/Src/)整理。引脚和轮位以当前工程配置和 2026-12-14 实车点动记录为准，仍待逐项复测的项目见 [项目状态](../PROJECT_STATUS.md)。

## 接线图

```text
                           电机动力电源 12 V
                                   |
STM32 --- PWM / IN1 / IN2 ---> MD240A --- 电机通道 1～4 ---> 四个电机
  |                               |
  |                               +--- 逻辑电源、STBY（供电电压见硬件资料）
  +--- USART1 RX (PA10) <--------- FS-ST16 接收机 SBUS
  +--- PA8 / TIM1_CH1 -----------> 夹爪舵机信号
  +--- PA1 / PA15 ---------------> 步进电机接口预留（当前未启用）

STM32 板卡电源输入 5 V。主控、驱动板、接收机、舵机及动力电源共地。
```

## 四轮驱动

引脚与电机表来自 [motor.c](../robocon/work/Core/Src/motor.c) 和 [tim.c](../robocon/work/Core/Src/tim.c)。轮位映射按 2026-12-14 实车点动结果：电机通道 1、2、3、4 分别为右前、右后、左前、左后。

| 电机通道 | 轮位 | 驱动板通道 | PWM | IN1 | IN2 | 软件反转 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 右前 FR | 驱动板 1 A | PB6 / TIM4_CH1 | PA5 | PA4 | 否 |
| 2 | 右后 RR | 驱动板 1 B | PB1 / TIM3_CH4 | PA6 | PB3 | 是 |
| 3 | 左前 FL | 驱动板 2 A | PB9 / TIM4_CH4 | PB7 | PB8 | 是 |
| 4 | 左后 RL | 驱动板 2 B | PB0 / TIM3_CH3 | PB5 | PB4 | 否 |

各电机正端接对应驱动通道的 O1。PWM 约 10 kHz，反向指令前先等待 100 ms。车体 X 轴朝前，Y 轴朝左，俯视逆时针为正；单轮正转时轮顶朝车头方向运动。软件反转参数用于补偿电气方向，最终以实车校准为准。

## FS-ST16 接收机

| 信号 | STM32 引脚 | 配置 |
| --- | --- | --- |
| SBUS | PA10 / USART1_RX | USART1，100000 baud，8E2，中断接收 |
| USART1 TX | PA9 | 已配置，当前控制路径不使用 |

PB12～PB15 不再作为 PS2 接收器接口配置，当前保持未使用。FS-ST16 的通道映射、帧格式和阈值见 [FS-ST16/SBUS 协议](FS-ST16-SBUS.md)。

## 夹爪舵机

| 信号 | STM32 引脚 | 配置 |
| --- | --- | --- |
| 舵机信号 | PA8 / TIM1_CH1 | 50 Hz（周期 20 ms），停止 1500 us，两侧最大指令 500 us / 2500 us |

舵机由 SBUS CH7（SWC）控制：前推顺时针、后推逆时针、中位停止。当前目标速度指令为 100%，实际方向和速度需在负载下校准。

## 保留及外设引脚

| 引脚 | 当前用途 |
| --- | --- |
| PA1 / TIM2_CH2、PA15 | 步进电机 STEP / DIR 预留，CubeMX 已配置，当前无步进控制代码 |
| PA2 / PA3 | USART2 TX / RX，115200 8N1，预留给 ESP32 |
| PB10 / PB11 | I2C2 SCL / SDA |
| PA13 / PA14 | SWDIO / SWCLK |
| PA0、PA7 | 当前未配置，作为队友预留引脚，改动前需协调 |
| PB12～PB15 | 原 PS2 接口，当前未配置 |

I2C2 的实际外部设备连接和用途待确认。SWD 烧录验证状态见 [项目状态](../PROJECT_STATUS.md)。
