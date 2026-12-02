#include "motor.h"
#include "tim.h"

#include <stdbool.h>

#define MOTOR_REVERSE_DELAY_MS 100U

/* Inversion values are inherited and still require per-wheel calibration. */
#define MOTOR1_DIRECTION_INVERT false
#define MOTOR2_DIRECTION_INVERT true
#define MOTOR3_DIRECTION_INVERT true
#define MOTOR4_DIRECTION_INVERT false

typedef struct
{
  GPIO_TypeDef *in1_port;
  uint16_t in1;
  GPIO_TypeDef *in2_port;
  uint16_t in2;
  TIM_HandleTypeDef *timer;
  uint32_t channel;
  bool invert;
} MotorConfig;

typedef struct
{
  uint32_t stopped_ms;
  int8_t last_direction;
  bool running;
  bool ready;
} MotorState;

static const MotorConfig motors[MOTOR_COUNT] =
{
  {GPIOA, GPIO_PIN_5, GPIOA, GPIO_PIN_4, &htim4, TIM_CHANNEL_1, MOTOR1_DIRECTION_INVERT}, /* RF PB6 */
  {MOTOR2_BIN1_GPIO_Port, MOTOR2_BIN1_Pin, MOTOR2_BIN2_GPIO_Port, MOTOR2_BIN2_Pin,
   &htim3, TIM_CHANNEL_4, MOTOR2_DIRECTION_INVERT}, /* RR PB1 */
  {GPIOB, GPIO_PIN_7, GPIOB, GPIO_PIN_8, &htim4, TIM_CHANNEL_4, MOTOR3_DIRECTION_INVERT}, /* LR PB9 */
  {GPIOB, GPIO_PIN_5, GPIOB, GPIO_PIN_4, &htim3, TIM_CHANNEL_3, MOTOR4_DIRECTION_INVERT}  /* LF PB0, BIN1 PB5, BIN2 PB4 */
};
static MotorState motor_state[MOTOR_COUNT];
static bool motor_gpio_ready;
static bool motors_initialized;

void Motor_EarlyStop(void)
{
  GPIO_InitTypeDef gpio = {0};
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_AFIO_REMAP_SWJ_NOJTAG(); /* Release PB3/PB4 and keep SWD. */
  CLEAR_BIT(DBGMCU->CR, DBGMCU_CR_TRACE_IOEN); /* Release PB3 from SWO. */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Preload low PWM and brake direction levels before enabling outputs. */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_6 | GPIO_PIN_9, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4 | GPIO_PIN_5 | MOTOR2_BIN1_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, MOTOR2_BIN2_Pin | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_7 | GPIO_PIN_8,
                    GPIO_PIN_SET);
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  gpio.Pin = GPIO_PIN_4 | GPIO_PIN_5 | MOTOR2_BIN1_Pin;
  HAL_GPIO_Init(GPIOA, &gpio);
  gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | MOTOR2_BIN2_Pin | GPIO_PIN_4 | GPIO_PIN_5 |
             GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9;
  HAL_GPIO_Init(GPIOB, &gpio);
  motor_gpio_ready = true;
}

static void Motor_WriteDuty(const MotorConfig *motor, uint32_t percent)
{
  /* Change only this CCR, including when another wheel shares the timer. */
  __HAL_TIM_SET_COMPARE(motor->timer, motor->channel,
                        ((__HAL_TIM_GET_AUTORELOAD(motor->timer) + 1U) * percent) / 100U);
}

void Motor_StopOne(uint32_t id, uint32_t now)
{
  if ((id < 1U) || (id > MOTOR_COUNT))
  {
    return;
  }
  if (!motor_gpio_ready)
  {
    Motor_EarlyStop();
  }

  const MotorConfig *motor = &motors[id - 1U];
  MotorState *state = &motor_state[id - 1U];
  if (motor->in1_port == motor->in2_port)
  {
    HAL_GPIO_WritePin(motor->in1_port, motor->in1 | motor->in2, GPIO_PIN_SET);
  }
  else
  {
    HAL_GPIO_WritePin(motor->in1_port, motor->in1, GPIO_PIN_SET);
    HAL_GPIO_WritePin(motor->in2_port, motor->in2, GPIO_PIN_SET);
  }
  if (state->ready)
  {
    Motor_WriteDuty(motor, 0U);
  }
  if (state->running)
  {
    state->stopped_ms = now;
    state->running = false;
  }
}

void Motor_Stop(uint32_t now)
{
  for (uint32_t id = 1U; id <= MOTOR_COUNT; ++id)
  {
    Motor_StopOne(id, now);
  }
}

void Motor_Init(void)
{
  Motor_Stop(HAL_GetTick());
  if (motors_initialized)
  {
    return;
  }
  if ((htim3.Instance != TIM3) || (htim4.Instance != TIM4))
  {
    Error_Handler();
    return;
  }

  for (uint32_t i = 0U; i < MOTOR_COUNT; ++i)
  {
    if (__HAL_TIM_GET_AUTORELOAD(motors[i].timer) >= 0xFFFFU)
    {
      Error_Handler();
      return;
    }
  }

  for (uint32_t i = 0U; i < MOTOR_COUNT; ++i)
  {
    const MotorConfig *motor = &motors[i];
    __HAL_TIM_DISABLE_OCxPRELOAD(motor->timer, motor->channel);
    Motor_WriteDuty(motor, 0U);
    if (HAL_TIM_PWM_Start(motor->timer, motor->channel) != HAL_OK)
    {
      Error_Handler();
      return;
    }
    motor_state[i].ready = true;
  }
  motors_initialized = true;
}

void Motor_SetWheelPercent(uint32_t id, int32_t percent, uint32_t now)
{
  if ((id < 1U) || (id > MOTOR_COUNT))
  {
    return;
  }
  if (!motors_initialized || (percent == 0))
  {
    Motor_StopOne(id, now);
    return;
  }
  if (percent > 100) percent = 100;
  if (percent < -100) percent = -100;

  const MotorConfig *motor = &motors[id - 1U];
  MotorState *state = &motor_state[id - 1U];
  const int8_t direction = percent > 0 ? 1 : -1;
  if ((state->last_direction != 0) && (state->last_direction != direction))
  {
    if (state->running)
    {
      Motor_StopOne(id, now);
    }
    /* Only a fresh command after the brake interval can start this wheel. */
    if ((uint32_t)(now - state->stopped_ms) < MOTOR_REVERSE_DELAY_MS)
    {
      return;
    }
  }

  if (!state->running)
  {
    const bool reverse_electrical = (direction < 0) != motor->invert;
    HAL_GPIO_WritePin(reverse_electrical ? motor->in1_port : motor->in2_port,
                      reverse_electrical ? motor->in1 : motor->in2, GPIO_PIN_RESET);
    state->last_direction = direction;
    state->running = true;
  }
  Motor_WriteDuty(motor, (uint32_t)(percent > 0 ? percent : -percent));
}
