#include "control.h"
#include "chassis.h"
#include "servo.h"
#include "stepper.h"

#include <stdbool.h>

#define CONTROL_SBUS_MIN        172U
#define CONTROL_SBUS_CENTER     992U
#define CONTROL_SBUS_MAX        1811U
#define CONTROL_SERVO_SBUS_CHANNEL       7U
#define CONTROL_SERVO_SWC_FORWARD_MAX    ((CONTROL_SBUS_MIN + CONTROL_SBUS_CENTER) / 2U)
#define CONTROL_SERVO_SWC_BACKWARD_MIN  ((CONTROL_SBUS_CENTER + CONTROL_SBUS_MAX) / 2U)
#define CONTROL_CONVEYOR_SBUS_CHANNEL    6U
#define CONTROL_CONVEYOR_REVERSE_MAX    ((CONTROL_SBUS_MIN + CONTROL_SBUS_CENTER) / 2U)
#define CONTROL_CONVEYOR_FORWARD_MIN    ((CONTROL_SBUS_CENTER + CONTROL_SBUS_MAX) / 2U)
#define CONTROL_STEPPER_SBUS_CHANNEL    2U
#define CONTROL_MODE_SBUS_CHANNEL       10U  /* SWF: low = remote, high = ESP32. */
#define CONTROL_KEY2_SBUS_CHANNEL       12U
#define CONTROL_KEY2_PRESSED            1024U
#define CONTROL_MODE_CONFIRM_FRAMES     3U
#define CONTROL_DEADZONE        0.10f /* Fraction of one-sided stick travel. */
#define CONTROL_TIMEOUT_MS      50U
#define CONTROL_SBUS_MAX_DUTY_PERCENT 40U

typedef struct
{
  bool esp32;
  bool candidate;
  uint8_t frames;
  bool key2_down;
  bool key2_event;
} Control_ModeState;

static Control_ModeState control_mode;
static uint32_t last_frame_sequence;

static float Control_NormalizeAxis(uint16_t channel)
{
  if (channel < CONTROL_SBUS_MIN)
  {
    channel = CONTROL_SBUS_MIN;
  }
  else if (channel > CONTROL_SBUS_MAX)
  {
    channel = CONTROL_SBUS_MAX;
  }

  const int32_t offset = (int32_t)channel - (int32_t)CONTROL_SBUS_CENTER;
  const int32_t travel = offset < 0 ?
                         (int32_t)CONTROL_SBUS_CENTER - (int32_t)CONTROL_SBUS_MIN :
                         (int32_t)CONTROL_SBUS_MAX - (int32_t)CONTROL_SBUS_CENTER;
  return (float)offset / (float)travel;
}

/* Digital axis: outside the deadzone gives full +/-CHASSIS_AXIS_MAX, so wheel speed is fixed. */
static int16_t Control_ReadAxis(uint16_t channel)
{
  const float value = Control_NormalizeAxis(channel);
  if (value > CONTROL_DEADZONE)
  {
    return CHASSIS_AXIS_MAX;
  }
  if (value < -CONTROL_DEADZONE)
  {
    return -CHASSIS_AXIS_MAX;
  }
  return 0;
}

void Control_Init(void)
{
  control_mode = (Control_ModeState){.esp32 = false, .candidate = false, .frames = 0U,
                                     .key2_down = false, .key2_event = false};
  last_frame_sequence = 0U;
}

bool Control_IsEsp32Mode(void)
{
  return control_mode.esp32;
}

bool Control_TakeKey2(void)
{
  const bool event = control_mode.key2_event;
  control_mode.key2_event = false;
  return event;
}

/* SWF（CH10）连续 3 帧确认后切换遥控/ESP32 模式；KEY2（CH12）仅在 ESP32 模式产生事件。 */
static void Control_UpdateMode(uint32_t now, const SBUS_State *receiver)
{
  const bool want_esp32 = receiver->channels[CONTROL_MODE_SBUS_CHANNEL - 1U] >
                          CONTROL_SBUS_CENTER;
  if (want_esp32 == control_mode.candidate)
  {
    if (control_mode.frames < CONTROL_MODE_CONFIRM_FRAMES)
    {
      ++control_mode.frames;
    }
  }
  else
  {
    control_mode.candidate = want_esp32;
    control_mode.frames = 1U;
  }
  if ((control_mode.frames >= CONTROL_MODE_CONFIRM_FRAMES) &&
      (want_esp32 != control_mode.esp32))
  {
    control_mode.esp32 = want_esp32;
    Chassis_Stop(now);
  }

  const bool key2_down = receiver->channels[CONTROL_KEY2_SBUS_CHANNEL - 1U] >
                         CONTROL_KEY2_PRESSED;
  if (key2_down && !control_mode.key2_down && control_mode.esp32)
  {
    control_mode.key2_event = true;
  }
  control_mode.key2_down = key2_down;
}

void Control_Update(uint32_t now, const SBUS_State *receiver)
{
  const bool has_frame = (receiver->flags & SBUS_FLAG_HAS_FRAME) != 0U;
  const bool fresh_frame = has_frame &&
                           ((uint32_t)(now - receiver->last_frame_ms) < CONTROL_TIMEOUT_MS);
  const bool failsafe = (receiver->flags & (SBUS_FLAG_FRAME_LOST | SBUS_FLAG_FAILSAFE)) != 0U;
  if (!fresh_frame || failsafe)
  {
    Servo_Stop();
    ConveyorServo_Stop();
    /* ESP32 模式下底盘由 Chassis_Command 控制，失联时不在此抢占。 */
    if (!control_mode.esp32)
    {
      Chassis_Stop(now);
    }
    /* 无效帧或失控时目标回中，由 Stepper_Update 平滑减速停车。 */
    Stepper_SetSbusChannel(STEPPER_SBUS_CENTER);
    return;
  }

  const bool new_frame = receiver->frame_sequence != last_frame_sequence;
  if (new_frame)
  {
    last_frame_sequence = receiver->frame_sequence;
    Control_UpdateMode(now, receiver);
  }

  /* ESP32 模式下忽略遥控摇杆和开关，底盘由 Chassis_Command 控制。 */
  if (control_mode.esp32)
  {
    Servo_Stop();
    ConveyorServo_Stop();
    Stepper_SetSbusChannel(STEPPER_SBUS_CENTER);
    return;
  }

  /* CH2 右摇杆上下直接控制步进升降，不等待底盘回中解锁。 */
  Stepper_SetSbusChannel(receiver->channels[CONTROL_STEPPER_SBUS_CHANNEL - 1U]);

  /* SWC（CH7）控制 PA8 旋转底座：前推顺时针、后推逆时针、中间停止。 */
  const uint16_t swc_channel = receiver->channels[CONTROL_SERVO_SBUS_CHANNEL - 1U];
  if (swc_channel < CONTROL_SERVO_SWC_FORWARD_MAX)
  {
    Servo_SetClockwisePercent(SERVO_TARGET_SPEED_PERCENT);
  }
  else if (swc_channel > CONTROL_SERVO_SWC_BACKWARD_MIN)
  {
    Servo_SetCounterClockwisePercent(SERVO_TARGET_SPEED_PERCENT);
  }
  else
  {
    Servo_Stop();
  }

  /* SWB（CH6）上推为正：顺时针送料；下推为负：逆时针退料。 */
  const uint16_t swb_channel = receiver->channels[CONTROL_CONVEYOR_SBUS_CHANNEL - 1U];
  if (swb_channel > CONTROL_CONVEYOR_FORWARD_MIN)
  {
    ConveyorServo_SetClockwisePercent(CONVEYOR_SERVO_TARGET_SPEED_PERCENT);
  }
  else if (swb_channel < CONTROL_CONVEYOR_REVERSE_MAX)
  {
    ConveyorServo_SetCounterClockwisePercent(CONVEYOR_SERVO_TARGET_SPEED_PERCENT);
  }
  else
  {
    ConveyorServo_Stop();
  }

  if (!new_frame)
  {
    return;
  }

  /* CH3 up is forward; CH4 left is strafe-left; CH1 right is clockwise. */
  const int16_t forward = Control_ReadAxis(receiver->channels[2]);
  const int16_t left = -Control_ReadAxis(receiver->channels[3]);
  const int16_t right_turn = Control_ReadAxis(receiver->channels[0]);
  if ((forward == 0) && (left == 0) && (right_turn == 0))
  {
    Chassis_Stop(now);
  }
  else
  {
    Chassis_Drive(forward, left, right_turn, CONTROL_SBUS_MAX_DUTY_PERCENT, now);
  }
}
