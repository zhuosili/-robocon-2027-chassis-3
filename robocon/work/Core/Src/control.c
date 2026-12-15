#include "control.h"
#include "chassis.h"
#include "servo.h"
#include "stepper.h"

#include <math.h>
#include <stdbool.h>

/* Set to 1 only after the installed receiver passes the RF-loss and reconnect checks. */
#ifndef CONTROL_RECEIVER_LINK_VERIFIED
#define CONTROL_RECEIVER_LINK_VERIFIED 1
#endif

#define CONTROL_SELECT_MASK     0x0001U
#define CONTROL_CENTER          128
#define CONTROL_DEADZONE_RADIUS 0.10f /* Fraction of one-sided stick travel. */
#define CONTROL_CENTER_FRAMES   3U
#define CONTROL_TIMEOUT_MS      50U
#define CONTROL_PS2_MAX_DUTY_PERCENT 40U
#define CONTROL_DPAD_RIGHT_MASK 0x0020U
#define CONTROL_DPAD_LEFT_MASK  0x0080U

#define CONTROL_STEPPER_CENTER_FRAMES 3U

typedef struct
{
  uint8_t centered_frames;
  bool armed;
  bool receiver_verified;
} Control_State;

typedef struct
{
  int16_t x;
  int16_t y;
  bool centered;
} Control_Stick;

/* Keil Watch snapshot. The centered count is visible during receiver qualification. */
static volatile Control_State control_watch;
static uint32_t last_valid_ms;
static bool received_valid_frame;
static uint8_t stepper_centered_frames;
static uint8_t stepper_armed;
static uint8_t stepper_has_sbus_sequence;
static uint32_t last_sbus_sequence;

/* S.BUS 断联后先停车，收到三帧不同的回中帧才允许步进电机运行。 */
static void Control_UpdateStepper(const SBUS_State *sbus)
{
  if (sbus->valid == 0U)
  {
    stepper_armed = 0U;
    stepper_centered_frames = 0U;
    stepper_has_sbus_sequence = 0U;
    Stepper_Stop();
    return;
  }

  if (stepper_armed == 0U)
  {
    if (sbus->sequence != last_sbus_sequence)
    {
      if ((stepper_has_sbus_sequence != 0U) &&
          ((uint32_t)(sbus->sequence - last_sbus_sequence) != 1U))
      {
        stepper_centered_frames = 0U;
      }
      last_sbus_sequence = sbus->sequence;
      stepper_has_sbus_sequence = 1U;
      if ((sbus->channel2 >= STEPPER_SBUS_CENTER - STEPPER_SBUS_DEADBAND) &&
          (sbus->channel2 <= STEPPER_SBUS_CENTER + STEPPER_SBUS_DEADBAND))
      {
        if (stepper_centered_frames < CONTROL_STEPPER_CENTER_FRAMES)
        {
          ++stepper_centered_frames;
        }
      }
      else
      {
        stepper_centered_frames = 0U;
      }

      stepper_armed =
          (stepper_centered_frames >= CONTROL_STEPPER_CENTER_FRAMES) ? 1U : 0U;
    }

    Stepper_Stop();
    return;
  }

  Stepper_SetSbusChannel(sbus->channel2);
}

static float Control_NormalizeAxis(uint8_t axis)
{
  const int32_t offset = (int32_t)axis - CONTROL_CENTER;
  const int32_t travel = offset < 0 ? CONTROL_CENTER : UINT8_MAX - CONTROL_CENTER;
  return (float)offset / (float)travel;
}

static Control_Stick Control_ReadStick(uint8_t axis_x, uint8_t axis_y)
{
  const float x = Control_NormalizeAxis(axis_x);
  const float y = Control_NormalizeAxis(axis_y);
  /* 摇杆中心周围留一圈死区，小幅抖动按回中处理。 */
  const float distance_squared = x * x + y * y;
  if (distance_squared <= CONTROL_DEADZONE_RADIUS * CONTROL_DEADZONE_RADIUS)
  {
    return (Control_Stick){.centered = true};
  }

  const float distance = sqrtf(distance_squared);
  const float abs_x = fabsf(x);
  const float abs_y = fabsf(y);
  const float peak = abs_x > abs_y ? abs_x : abs_y;
  /* Rescale along the stick direction up to the edge of its square range. */
  const float scale = (distance - CONTROL_DEADZONE_RADIUS) /
                      (distance - CONTROL_DEADZONE_RADIUS * peak);
  return (Control_Stick){.x = (int16_t)lroundf(x * scale * CHASSIS_AXIS_MAX),
                         .y = (int16_t)lroundf(y * scale * CHASSIS_AXIS_MAX)};
}

void Control_Init(void)
{
  control_watch = (Control_State){.receiver_verified = CONTROL_RECEIVER_LINK_VERIFIED == 1};
  last_valid_ms = 0U;
  received_valid_frame = false;
  stepper_centered_frames = 0U;
  stepper_armed = 0U;
  stepper_has_sbus_sequence = 0U;
  last_sbus_sequence = 0U;
}

void Control_Update(uint32_t now, PS2_Event event, const PS2_State *pad,
                    const SBUS_State *sbus)
{
  Control_UpdateStepper(sbus);

  /* 收到坏帧或超过有效帧时限时停车，清空回中计数，等手柄重新就绪。 */
  const bool fresh_frame = (event == PS2_VALID_FRAME) &&
                           ((uint32_t)(now - pad->last_valid_ms) < CONTROL_TIMEOUT_MS);
  if (fresh_frame)
  {
    const bool left_pressed = (pad->buttons & CONTROL_DPAD_LEFT_MASK) != 0U;
    const bool right_pressed = (pad->buttons & CONTROL_DPAD_RIGHT_MASK) != 0U;

    if (left_pressed && !right_pressed)
    {
      Servo_SetCounterClockwisePercent(SERVO_TARGET_SPEED_PERCENT);
    }
    else if (right_pressed && !left_pressed)
    {
      Servo_SetClockwisePercent(SERVO_TARGET_SPEED_PERCENT);
    }
    else
    {
      Servo_Stop();
    }
  }
  else if ((event == PS2_INVALID_FRAME) ||
           ((uint32_t)(now - pad->last_valid_ms) >= CONTROL_TIMEOUT_MS))
  {
    Servo_Stop();
  }

  if ((event == PS2_INVALID_FRAME) ||
      ((event == PS2_VALID_FRAME) && !fresh_frame) ||
      ((control_watch.armed || (control_watch.centered_frames != 0U)) &&
       ((uint32_t)(now - last_valid_ms) >= CONTROL_TIMEOUT_MS)))
  {
    control_watch.armed = false;
    control_watch.centered_frames = 0U;
    Chassis_Stop(now);
  }

  if (!fresh_frame)
  {
    return;
  }
  last_valid_ms = pad->last_valid_ms;

  /* 开机后的第一帧有效数据可直接解锁，失联重连仍需回中。 */
  if (!received_valid_frame)
  {
    received_valid_frame = true;
    control_watch.armed = CONTROL_RECEIVER_LINK_VERIFIED == 1;
  }

  /* 按住 SELECT 时停止底盘；松键后的有效帧可以重新控制底盘。 */
  const bool select_pressed = (pad->buttons & CONTROL_SELECT_MASK) != 0U;
  if (select_pressed)
  {
    Chassis_Stop(now);
    if (control_watch.armed && (CONTROL_RECEIVER_LINK_VERIFIED == 1))
    {
      return;
    }
  }

  const Control_Stick left_stick = Control_ReadStick(pad->lx, pad->ly);
  /* 失联后，两个摇杆都要连续三帧回中。解锁这帧仍保持停车。 */
  if (!control_watch.armed || (CONTROL_RECEIVER_LINK_VERIFIED != 1))
  {
    const Control_Stick right_stick = Control_ReadStick(pad->rx, pad->ry);
    if (left_stick.centered && right_stick.centered)
    {
      if (control_watch.centered_frames < CONTROL_CENTER_FRAMES)
      {
        ++control_watch.centered_frames;
      }
      control_watch.armed = (CONTROL_RECEIVER_LINK_VERIFIED == 1) &&
                            (control_watch.centered_frames >= CONTROL_CENTER_FRAMES);
    }
    else
    {
      control_watch.centered_frames = 0U;
    }
    return;
  }

  /* 上推是前进，左拨左摇杆是左移，右拨右摇杆是车头顺时针转。 */
  const int16_t forward = -left_stick.y;
  const int16_t left = -left_stick.x;
  /* The right vertical axis participates only in the arming check above. */
  const int16_t right_turn = Control_ReadStick(pad->rx, CONTROL_CENTER).x;
  if ((forward == 0) && (left == 0) && (right_turn == 0))
  {
    Chassis_Stop(now);
  }
  else
  {
    Chassis_Drive(forward, left, right_turn, CONTROL_PS2_MAX_DUTY_PERCENT, now);
  }
}
