# Project instructions

## Repository

- This is a bare STM32CubeMX firmware project for an STM32F103C8T6 (`STM32F1`, Cortex-M3).
- Work primarily in `firmware/`; application code is in `firmware/Src` and `firmware/Inc`.
- The main Keil uVision project is `firmware/MDK-ARM/firmware.uvprojx`.
- Build configuration is for ARM-ADS/Keil and the target currently uses the internal HSI clock at 8 MHz with no PLL.

## STM32CubeMX and generated code

- Treat `firmware/firmware.ioc` as the source of truth for pin and peripheral configuration.
- Prefer making pin, clock, peripheral, and interrupt changes in STM32CubeMX, then regenerate the project.
- Keep custom application code inside CubeMX `/* USER CODE BEGIN ... */` / `/* USER CODE END ... */` sections in generated files.
- Do not edit vendor CMSIS or HAL sources under `firmware/Drivers/CMSIS` and `firmware/Drivers/STM32F1xx_HAL_Driver`.
- Review generated diffs after CubeMX regeneration; preserve custom code and keep `firmware.uvprojx` source and include entries aligned with generated files.

## Application conventions

- Use the existing STM32 HAL style and definitions from `main.h` and `stm32f1xx_hal.h`.
- Check HAL function return values and report failures through `Error_Handler()` where appropriate.
- Use volatile variables and short critical sections for data shared with interrupt handlers.
- Add peripheral initialization and application logic to the existing `MX_*_Init`/`USER CODE` structure rather than replacing generated setup unexpectedly.
- Place interrupt implementations and callback code in `stm32f1xx_it.c` or the corresponding CubeMX `USER CODE` sections, not in vendor files.
- Use include guards or `#ifdef __cplusplus` extern blocks consistent with the existing headers.

## C style

- Use 4-space indentation, braces on the same line as declarations and control statements, and clear local names.
- Initialize variables explicitly and avoid mixing sign/width-sensitive integer conversions.
- Be especially careful with interrupt priorities, peripheral clocks, register widths, null pointers, and blocking loops on this constrained MCU.

## Build and verification

- No VS Code build task or unit-test suite is currently configured.
- Build `firmware/MDK-ARM/firmware.uvprojx` with Keil uVision 5. If `UV4.exe` is available in PATH, the usual command is:
  `UV4.exe -b firmware/MDK-ARM/firmware.uvprojx -j0`
- After changing the ioc or generated code, regenerate in CubeMX and build before considering the change complete.
- State clearly when a fix cannot be hardware-tested; do not claim hardware behavior was verified without running the target.
- Do not commit Keil build output or local Keil workspace files. Respect `.gitignore` exclusions under `firmware/MDK-ARM/`.
