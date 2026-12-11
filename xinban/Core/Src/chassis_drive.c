#include "chassis_drive.h"
#include "chassis_config.h"
#include "gripper_servo.h"
#include "chassis_motion.h"
#include "ps2_pad.h"
#include "tim.h"

/* 移植时集中核对本表。两根方向脚可以分属不同 GPIO 端口。 */
typedef struct {
    TIM_HandleTypeDef *timer;
    uint32_t channel;
    GPIO_TypeDef *in1_port;
    uint16_t in1;
    GPIO_TypeDef *in2_port;
    uint16_t in2;
} Motor;

static const Motor motors[WHEEL_COUNT] = {
    {&htim4, TIM_CHANNEL_1, GPIOA, GPIO_PIN_5, GPIOA, GPIO_PIN_4}, /* A 右前 */
    {&htim3, TIM_CHANNEL_4, GPIOA, GPIO_PIN_6, GPIOB, GPIO_PIN_3}, /* B 右后 */
    {&htim4, TIM_CHANNEL_4, GPIOB, GPIO_PIN_7, GPIOB, GPIO_PIN_8}, /* C 左前 */
    {&htim3, TIM_CHANNEL_3, GPIOB, GPIO_PIN_5, GPIOB, GPIO_PIN_4}  /* D 左后 */
};
static int16_t applied[WHEEL_COUNT];
static uint32_t last_poll;
/* 看门狗复位后，先收一次回中指令，再允许重新起步。常规上电无需解锁。 */
static uint8_t wait_for_center;

/* 仅切换指定通道的比较模式。其他通道和计数周期由原 CubeMX 工程管理。
 * ARR 已经是 65535，16 位 CCR 无法用 ARR+1 产生恒高，所以停车采用
 * “强制有效”模式；当前四路输出的有效电平在工程中均为高。 */
static void set_mode(const Motor *m, uint32_t mode)
{
    TIM_TypeDef *tim = m->timer->Instance;
    volatile uint32_t *ccmr = (m->channel < TIM_CHANNEL_3) ? &tim->CCMR1 : &tim->CCMR2;
    uint32_t shift = (m->channel == TIM_CHANNEL_2 || m->channel == TIM_CHANNEL_4) ? 8U : 0U;
    MODIFY_REG(*ccmr, TIM_CCMR1_OC1M << shift, mode << shift);
}

static void coast(const Motor *m)
{
    /* 先撤销方向，再把 PWM 脚置为恒高。STBY 接高时此组合让输出高阻。
     * 顺序不能颠倒，否则从行驶切换到停车时可能短暂全速驱动。 */
    HAL_GPIO_WritePin(m->in1_port, m->in1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(m->in2_port, m->in2, GPIO_PIN_RESET);
    set_mode(m, TIM_OCMODE_FORCED_ACTIVE);
}

static void stop_all(void)
{
    unsigned i;
    for (i = 0; i < WHEEL_COUNT; ++i) {
        coast(&motors[i]);
        applied[i] = 0;
    }
}

static void drive(const Motor *m, int16_t duty)
{
    uint32_t magnitude, counts;
    if (duty == 0) {
        coast(m);
        return;
    }
    magnitude = (uint32_t)(duty < 0 ? -duty : duty);
    counts = (__HAL_TIM_GET_AUTORELOAD(m->timer) + 1U) * magnitude / 1000U;
    /* 先设比较值和 PWM 模式，再给方向脚电平，防止把停车时的恒高
     * 用到驱动期间。反向时上层斜坡保证中间至少有一次零输出。 */
    if (counts > __HAL_TIM_GET_AUTORELOAD(m->timer)) {
        counts = __HAL_TIM_GET_AUTORELOAD(m->timer);
    }
    __HAL_TIM_SET_COMPARE(m->timer, m->channel, counts);
    set_mode(m, TIM_OCMODE_PWM1);
    HAL_GPIO_WritePin(m->in1_port, m->in1, duty > 0 ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(m->in2_port, m->in2, duty < 0 ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Chassis_Init(void)
{
    unsigned i;
    wait_for_center = (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET);
    __HAL_RCC_CLEAR_RESET_FLAGS();
    stop_all();
    /* 独立看门狗自带低速时钟。先启动，再允许写入分频和重载值。
     * 即使主循环或 SysTick 卡死，它仍会让 MCU 复位。 */
    IWDG->KR = 0xCCCCU;
    IWDG->KR = 0x5555U;
    IWDG->PR = IWDG_PR_PR_1 | IWDG_PR_PR_0; /* 32 分频 */
    IWDG->RLR = (LSI_VALUE / 1000U) * CHASSIS_IWDG_MS / 32U - 1U;
    while (IWDG->SR != 0U) { /* 等待低速时钟域更新 */ }
    IWDG->KR = 0xAAAAU;
    for (i = 0; i < WHEEL_COUNT; ++i) {
        const Motor *m = &motors[i];
        /* 仅关掉本通道 CCR 预装载，使恢复 PWM 前写入的比较值立即生效。 */
        __HAL_TIM_DISABLE_OCxPRELOAD(m->timer, m->channel);
        if (HAL_TIM_PWM_Start(m->timer, m->channel) != HAL_OK) {
            Error_Handler(); /* 此时四路方向均已撤销，看门狗将自动重试。 */
        }
    }
    PS2_Init();
    Gripper_Init();
    last_poll = HAL_GetTick();
}

void Chassis_Task(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - last_poll;
    PS2_Axes axes;
    PS2_Result result;
    int16_t target[WHEEL_COUNT];
    unsigned i;
    if (elapsed < PS2_POLL_MS) return;
    last_poll = now;
    if (elapsed >= CHASSIS_TIMEOUT_MS) {
        stop_all();
        Gripper_Hold();
    } else {
        result = PS2_Read(&axes);
        if (result != PS2_ANALOG_OK || HAL_GetTick() - now >= CHASSIS_TIMEOUT_MS) {
            stop_all();
            Gripper_Hold();
        } else {
            /* 每次只使用刚完成的轮询；失联后的第一帧从零缓升，
             * 既不复用故障前的指令，也无需额外按钮解锁。 */
            uint16_t step = (uint16_t)(CHASSIS_RAMP_PER_SEC * elapsed / 1000U);
            Gripper_Update(axes.l1_pressed, axes.l2_pressed, elapsed);
            Chassis_Mix(axes.lx, axes.ly, axes.rx, target);
            if (wait_for_center && target[WHEEL_FR] == 0 && target[WHEEL_RR] == 0 &&
                target[WHEEL_FL] == 0 && target[WHEEL_RL] == 0) {
                wait_for_center = 0;
            }
            for (i = 0; i < WHEEL_COUNT; ++i) {
                applied[i] = wait_for_center ? 0 : Chassis_Ramp(applied[i], target[i], step);
                drive(&motors[i], applied[i]);
            }
        }
    }
    /* 正常调速或故障停车完成之后才喂狗。把喂狗放到中断里会掩盖主循环卡死。 */
    IWDG->KR = 0xAAAAU;
}
