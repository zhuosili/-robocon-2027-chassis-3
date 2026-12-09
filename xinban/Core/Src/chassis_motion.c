#include "chassis_motion.h"
#include "chassis_config.h"

/* 中点为 128，正负半轴分别有 127、128 个计数。两端均映射到满量程。 */
static int32_t axis(uint8_t raw)
{
    int32_t delta = (int32_t)raw - 128;
    return delta * 1000 / (delta < 0 ? 128 : 127);
}

void Chassis_Mix(uint8_t lx, uint8_t ly, uint8_t rx, int16_t wheel[WHEEL_COUNT])
{
    static const int8_t sign[WHEEL_COUNT] = {
        CHASSIS_FR_SIGN, CHASSIS_RR_SIGN, CHASSIS_FL_SIGN, CHASSIS_RL_SIGN
    };
    int32_t forward = axis(ly) * CHASSIS_LY_SIGN;
    int32_t left = axis(lx) * CHASSIS_LX_SIGN;
    int32_t turn = axis(rx) * CHASSIS_RX_SIGN;
    const int32_t radius = CHASSIS_DEADZONE_PCT * 10;
    int32_t mix[WHEEL_COUNT], peak = 1000;
    unsigned i;

    /* 平移用圆形死区，在圆外保留原始比例。右杆仅使用水平分量。 */
    if (forward * forward + left * left <= radius * radius) {
        forward = 0;
        left = 0;
    }
    if (turn >= -radius && turn <= radius) {
        turn = 0;
    }
    /* X 型麦轮：前进时同向；左移时右前、左后正转；
     * 逆时针时右侧正转、左侧反转。各分量线性相加。 */
    mix[WHEEL_FR] = forward + left + turn;
    mix[WHEEL_RR] = forward - left + turn;
    mix[WHEEL_FL] = forward - left - turn;
    mix[WHEEL_RL] = forward + left - turn;
    for (i = 0; i < WHEEL_COUNT; ++i) {
        int32_t magnitude = mix[i] < 0 ? -mix[i] : mix[i];
        if (magnitude > peak) {
            peak = magnitude;
        }
    }
    /* 共同分母保留轮速比。未超限时分母维持 1000，小摇杆量仍是低速。 */
    for (i = 0; i < WHEEL_COUNT; ++i) {
        wheel[i] = (int16_t)(mix[i] * CHASSIS_MAX_PWM * sign[i] / peak);
    }
}

int16_t Chassis_Ramp(int16_t current, int16_t target, uint16_t step)
{
    int32_t delta;
    /* 反转先退到零，下一次更新才允许向相反方向加速。 */
    if ((current > 0 && target < 0) || (current < 0 && target > 0)) {
        target = 0;
    }
    delta = (int32_t)target - current;
    if (delta > (int32_t)step) return (int16_t)(current + step);
    if (delta < -(int32_t)step) return (int16_t)(current - step);
    return target;
}
