#include "gripper_servo.h"
#include "chassis_config.h"
#include "tim.h"

/* PS2 驱动交付当次按键，底盘轮询提供经过时间，本模块把两者换算成
 * 夹爪目标角，再写入 PA11 的脉宽。两次轮询之间由 TIM1 自动重复输出。
 * target_mdeg 是软件指令，单位为千分之一度；舵机没有向主控回传角度。 */
static int32_t target_mdeg;
static int8_t last_direction;  /* +1 张开，-1 闭合，0 表示没有连续动作。 */
static uint8_t pwm_started;

/* MG996R 的标称指令范围是 0～180°，实际夹爪碰到挡块时没有反馈。 */
#define SERVO_MAX_MDEG 180000

static void write_target(void)
{
    /* 商家给出的标称对应关系为 0° = 500 us，180° = 2500 us。
     * 方向相反时镜像舵机角度，L1 的逻辑含义始终是张开。
     * 加半个除数使换算得到的微秒数四舍五入。 */
    int32_t servo_mdeg = GRIPPER_OPEN_SIGN > 0 ? target_mdeg : SERVO_MAX_MDEG - target_mdeg;
    uint32_t pulse_us = 500U + ((uint32_t)servo_mdeg * 2000U + SERVO_MAX_MDEG / 2) / SERVO_MAX_MDEG;
    /* TIM1 以 1 us 为一个计数，CCR4 直接填写高电平持续的微秒数。
     * 保留 HAL 配置的比较值预装载，新脉宽随更新事件生效，避免截短当前脉冲。 */
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, pulse_us);
}

void Gripper_Init(void)
{
    target_mdeg = GRIPPER_START_DEG * 1000;
    last_direction = 0;
    /* 先装入 90° 的脉宽，再启动 CH4。即使手柄尚未连接，定时器也会
     * 每 20 ms 重发这个目标。只操作夹爪通道，不重置 TIM1 的公共计数器。 */
    write_target();
    pwm_started = HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) == HAL_OK;
}

void Gripper_Hold(void)
{
    last_direction = 0;
}

void Gripper_Update(uint8_t l1_pressed, uint8_t l2_pressed, uint32_t elapsed_ms)
{
    int8_t direction;

    if (l1_pressed == l2_pressed) {
        Gripper_Hold();
        return;
    }
    direction = l1_pressed ? 1 : -1;
    if (!pwm_started) {
        /* 上电启动失败时，起点脉宽仍已装入；有效单按时再尝试开启 CH4。 */
        if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) != HAL_OK) return;
        pwm_started = 1;
    }
    if (direction != last_direction) {
        /* 刚按下、换向或从故障恢复时，上一个时间段不能计入新方向。 */
        last_direction = direction;
        return;
    }

    /* 度/秒 × 毫秒 = 千分之一度。45 × 20 = 900，即一次移动 0.9°。
     * 小数一直保留在目标角里，只在换算硬件脉宽时取整。 */
    if (direction > 0) {
        target_mdeg += GRIPPER_OPEN_DEG_PER_S * (int32_t)elapsed_ms;
        if (target_mdeg > SERVO_MAX_MDEG) target_mdeg = SERVO_MAX_MDEG;
    } else {
        target_mdeg -= GRIPPER_CLOSE_DEG_PER_S * (int32_t)elapsed_ms;
        if (target_mdeg < 0) target_mdeg = 0;
    }
    write_target();
}
