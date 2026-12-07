/*
 * stepmotor.c
 *
 *  Created on: Dec 7, 2026
 *      Author: 59977
 */
#include "stepmotor.h"

/* ---------- 私有宏 ---------- */
#define SM_DIR_PORT GPIOA
#define SM_DIR_PIN GPIO_PIN_15

#define SM_DIR_H() (SM_DIR_PORT->BSRR = SM_DIR_PIN)
#define SM_DIR_L() (SM_DIR_PORT->BRR = SM_DIR_PIN)

/* 1/32 细分，200步/圈，导程 4mm */
#define SM_PULSE_PER_MM 1600
#define SM_TRAVEL_MM 195
#define SM_MAX_STEPS (SM_TRAVEL_MM * SM_PULSE_PER_MM)
#define SM_SAFE_STEPS 300000

/* ---------- 内部状态 ---------- */
static TIM_HandleTypeDef *sm_htim = NULL;
static int32_t sm_pos = 0;
static uint8_t sm_busy = 0;
static uint8_t sm_dir = 1;
static uint32_t sm_last_tick = 0;

/* ---------- 接口 ---------- */
void StepMotor_SetHandle(TIM_HandleTypeDef *htim)
{
    sm_htim = htim;
}

void StepMotor_Init(void)
{
    StepMotor_Stop();
    sm_pos = 0;
    sm_dir = 1;
    sm_last_tick = HAL_GetTick();
    SM_DIR_L();
}

static void sm_start(uint8_t dir)
{
    if (sm_htim == NULL)
        return;
    if (sm_busy)
        return;
    if (dir && sm_pos >= SM_SAFE_STEPS)
        return;
    if (!dir && sm_pos <= 0)
        return;

    if (dir)
        SM_DIR_H();
    else
        SM_DIR_L();
    sm_dir = dir;

    __HAL_TIM_SET_COUNTER(sm_htim, 0);
    HAL_TIM_PWM_Start(sm_htim, TIM_CHANNEL_2);

    sm_busy = 1;
    sm_last_tick = HAL_GetTick();
}

static void sm_stop(void)
{
    if (sm_htim == NULL)
        return;
    HAL_TIM_PWM_Stop(sm_htim, TIM_CHANNEL_2);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
    sm_busy = 0;
}

void StepMotor_Up(void) { sm_start(1); }
void StepMotor_Down(void) { sm_start(0); }
void StepMotor_Stop(void) { sm_stop(); }

uint8_t StepMotor_IsBusy(void) { return sm_busy; }
int32_t StepMotor_GetPos(void) { return sm_pos; }

void StepMotor_Tick(void)
{
    uint32_t now = HAL_GetTick();

    if (!sm_busy)
    {
        sm_last_tick = now;
        return;
    }

    if (now > sm_last_tick)
    {
        int32_t d = (int32_t)(now - sm_last_tick) * 32;
        if (sm_dir)
            sm_pos += d;
        else
            sm_pos -= d;

        if (sm_pos < 0)
            sm_pos = 0;
        if (sm_pos > SM_MAX_STEPS)
            sm_pos = SM_MAX_STEPS;

        sm_last_tick = now;
    }

    if (sm_dir && sm_pos >= SM_SAFE_STEPS)
        sm_stop();
    else if (!sm_dir && sm_pos <= 0)
        sm_stop();
}
