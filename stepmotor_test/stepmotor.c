/*
 * stepmotor.c
 */
#include "stepmotor.h"
#include "main.h"

#define SM_DIR_PORT GPIOA
#define SM_DIR_PIN GPIO_PIN_15

#define SM_DIR_UP_LEVEL GPIO_PIN_SET
#define SM_DIR_DOWN_LEVEL GPIO_PIN_RESET

typedef enum
{
    SM_MOTION_STOP = 0,
    SM_MOTION_UP,
    SM_MOTION_DOWN
} SM_Motion;

static TIM_HandleTypeDef *sm_htim = NULL;
static SM_Motion sm_motion = SM_MOTION_STOP;

static void sm_set_direction(SM_Motion motion)
{
    GPIO_PinState level = (motion == SM_MOTION_UP) ? SM_DIR_UP_LEVEL : SM_DIR_DOWN_LEVEL;

    HAL_GPIO_WritePin(SM_DIR_PORT, SM_DIR_PIN, level);
}

void StepMotor_SetHandle(TIM_HandleTypeDef *htim)
{
    if (htim == NULL)
    {
        Error_Handler();
    }

    sm_htim = htim;
}

void StepMotor_Init(void)
{
    if (sm_htim == NULL)
    {
        Error_Handler();
    }

    if (sm_motion != SM_MOTION_STOP)
    {
        StepMotor_Stop();
    }

    __HAL_TIM_SET_COUNTER(sm_htim, 0U);
    __HAL_TIM_SET_COMPARE(sm_htim, TIM_CHANNEL_2, 0U);
    sm_set_direction(SM_MOTION_DOWN);
    sm_motion = SM_MOTION_STOP;
}

static void sm_start(SM_Motion motion)
{
    if (sm_htim == NULL)
    {
        Error_Handler();
    }

    if (motion == sm_motion)
    {
        return;
    }

    if (sm_motion != SM_MOTION_STOP)
    {
        StepMotor_Stop();
    }

    sm_set_direction(motion);
    __HAL_TIM_SET_COUNTER(sm_htim, 0U);
    __HAL_TIM_SET_COMPARE(sm_htim, TIM_CHANNEL_2, STEPMOTOR_TIM_PULSE);

    if (HAL_TIM_PWM_Start(sm_htim, TIM_CHANNEL_2) != HAL_OK)
    {
        Error_Handler();
    }

    sm_motion = motion;
}

void StepMotor_Up(void)
{
    sm_start(SM_MOTION_UP);
}

void StepMotor_Down(void)
{
    sm_start(SM_MOTION_DOWN);
}

void StepMotor_Stop(void)
{
    if (sm_htim == NULL)
    {
        Error_Handler();
    }

    if (sm_motion != SM_MOTION_STOP &&
        HAL_TIM_PWM_Stop(sm_htim, TIM_CHANNEL_2) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_TIM_SET_COMPARE(sm_htim, TIM_CHANNEL_2, 0U);
    sm_motion = SM_MOTION_STOP;
}
