#ifndef STEPPER_H
#define STEPPER_H

#include <stdint.h>

/* 可调参数：按 FS-ST16 S.BUS 11 位通道和 DRV8825 全步（200 步/圈、导程 4 mm）设置。 */
#define STEPPER_SBUS_CENTER 992U
#define STEPPER_SBUS_DEADBAND 80U
#define STEPPER_SBUS_MAX_TRAVEL 820U

/* 全步时 80 pulse/s 约 1.6 mm/s，1200 pulse/s 约 24 mm/s。 */
#define STEPPER_MIN_SPEED_SPS 80U
#define STEPPER_MAX_SPEED_SPS 1200U
#define STEPPER_ACCELERATION_SPS_PER_SEC 2000U

/* 方向写入后至少等待的毫秒数，保证 DRV8825 的 DIR 建立时间。 */
#define STEPPER_DIR_SETTLE_MS 1U

/* 0 表示 DIR=SET 为上升；如果实测上推下降、下拉上升，改为 1。 */
#define STEPPER_DIR_INVERT 0U

void Stepper_Init(uint32_t now);
/* channel_value 是接收机解码出的 S.BUS 11 位通道原始值；上推时数值增大。 */
void Stepper_SetSbusChannel(uint16_t channel_value);
void Stepper_Stop(void);
void Stepper_Update(uint32_t now);

#endif
