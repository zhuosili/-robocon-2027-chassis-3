#ifndef PS2_PAD_H
#define PS2_PAD_H
#include <stdint.h>

typedef struct {
    uint8_t lx, ly, rx;
    uint8_t l1_pressed, l2_pressed; /* 同一帧的肩键，1 为按下。 */
} PS2_Axes;

typedef enum {
    PS2_ANALOG_OK, PS2_NO_REPLY, PS2_WRONG_MODE, PS2_BAD_FRAME
} PS2_Result;

/* 在 CubeMX 完成 GPIO 初始化之后调用，设置总线空闲电平。 */
void PS2_Init(void);
/* 只在收到有效模拟帧时交付摇杆和按键数据。调用者须检查返回状态。 */
PS2_Result PS2_Read(PS2_Axes *axes);
#endif
