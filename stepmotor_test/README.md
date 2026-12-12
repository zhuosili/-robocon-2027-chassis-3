# PS2 Stepper Motor Controller

This STM32CubeIDE project targets the STM32F103C8T6 and uses the existing
CubeMX configuration in `stepmotor_test.ioc`.

## Build and flash

Import this directory into STM32CubeIDE as an existing project. Build the
`stepmotor_test` project, then use its ST-Link/SWD Debug configuration to
download and run the firmware.

## Signal mapping

| Signal | MCU pin |
| --- | --- |
| PS2 CLK | PB12 |
| PS2 CS | PB13 |
| PS2 CMD | PB14 |
| PS2 DAT | PB15 |
| DRV8825 STEP | PA1 / TIM2_CH2 |
| DRV8825 DIR | PA15 |

The right joystick Y axis moves the motor up/down. Holding the triangle button
stops step pulses; after releasing it, return the joystick to center before
motion is enabled again. This software stop depends on the wireless controller
and is not a substitute for a hardware emergency stop. The project has no
travel-limit switch handling; supervise initial motion tests.

CubeIDE `Debug/` and `Release/` outputs are intentionally excluded from Git.
