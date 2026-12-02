#ifndef TEST_TIM_H
#define TEST_TIM_H

#include <stdint.h>

typedef struct { uint16_t output; } GPIO_TypeDef;
typedef struct { uint32_t Pin, Mode, Pull, Speed; } GPIO_InitTypeDef;
typedef enum { GPIO_PIN_RESET, GPIO_PIN_SET } GPIO_PinState;
typedef struct { uint32_t CR; } TestDebug;
typedef struct { uint32_t ARR, CCR[4]; } TestTimer;
typedef struct { TestTimer *Instance; } TIM_HandleTypeDef;

extern GPIO_TypeDef gpio_a, gpio_b;
extern TestDebug mock_debug;
extern TestTimer tim3, tim4;
extern TIM_HandleTypeDef htim3, htim4;
extern unsigned started3, started4;

#define GPIOA (&gpio_a)
#define GPIOB (&gpio_b)
#define DBGMCU (&mock_debug)
#define DBGMCU_CR_TRACE_IOEN 1U
#define TIM3 (&tim3)
#define TIM4 (&tim4)
#define TIM_CHANNEL_1 0U
#define TIM_CHANNEL_3 2U
#define TIM_CHANNEL_4 3U
#define GPIO_PIN_0 (1U << 0)
#define GPIO_PIN_1 (1U << 1)
#define GPIO_PIN_3 (1U << 3)
#define GPIO_PIN_4 (1U << 4)
#define GPIO_PIN_5 (1U << 5)
#define GPIO_PIN_6 (1U << 6)
#define GPIO_PIN_7 (1U << 7)
#define GPIO_PIN_8 (1U << 8)
#define GPIO_PIN_9 (1U << 9)
#define MOTOR2_BIN1_GPIO_Port GPIOA
#define MOTOR2_BIN1_Pin GPIO_PIN_6
#define MOTOR2_BIN2_GPIO_Port GPIOB
#define MOTOR2_BIN2_Pin GPIO_PIN_3
#define GPIO_MODE_OUTPUT_PP 1U
#define GPIO_NOPULL 0U
#define GPIO_SPEED_FREQ_LOW 0U
#define HAL_OK 0
#define __HAL_RCC_AFIO_CLK_ENABLE() ((void)0)
#define __HAL_AFIO_REMAP_SWJ_NOJTAG() ((void)0)
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOB_CLK_ENABLE() ((void)0)
#define CLEAR_BIT(reg, mask) ((reg) &= ~(mask))
#define __HAL_TIM_DISABLE_OCxPRELOAD(timer, ch) ((void)0)
#define __HAL_TIM_GET_AUTORELOAD(timer) ((timer)->Instance->ARR)
#define __HAL_TIM_SET_COMPARE(timer, ch, count) ((timer)->Instance->CCR[(ch)] = (count))

void HAL_GPIO_WritePin(GPIO_TypeDef *gpio, uint16_t mask, GPIO_PinState value);
void HAL_GPIO_Init(GPIO_TypeDef *gpio, GPIO_InitTypeDef *config);
int HAL_TIM_PWM_Start(TIM_HandleTypeDef *timer, uint32_t channel);
uint32_t HAL_GetTick(void);
void Error_Handler(void);

#endif
