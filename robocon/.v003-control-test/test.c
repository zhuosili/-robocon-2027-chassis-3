#include "tim.h"
#include "motor.h"
#include "../Current/Core/Src/control.c"

#include <stdio.h>
#include <stdlib.h>

GPIO_TypeDef gpio_a, gpio_b;
TestDebug mock_debug;
TestTimer tim3 = {.ARR = 99}, tim4 = {.ARR = 99};
TIM_HandleTypeDef htim3 = {&tim3}, htim4 = {&tim4};
unsigned started3, started4;
static unsigned checks, failures;
static uint32_t tick;

void HAL_GPIO_WritePin(GPIO_TypeDef *gpio, uint16_t mask, GPIO_PinState value)
{
  if (value == GPIO_PIN_SET) gpio->output |= mask;
  else gpio->output &= (uint16_t)~mask;
}

void HAL_GPIO_Init(GPIO_TypeDef *gpio, GPIO_InitTypeDef *config)
{
  (void)gpio;
  (void)config;
}

int HAL_TIM_PWM_Start(TIM_HandleTypeDef *timer, uint32_t channel)
{
  if (timer == &htim3) started3 |= 1U << channel;
  else if (timer == &htim4) started4 |= 1U << channel;
  else abort();
  return HAL_OK;
}

uint32_t HAL_GetTick(void) { return tick; }
void Error_Handler(void) { abort(); }

static void Check(const char *label, bool pass)
{
  ++checks;
  failures += !pass;
  printf("%s %s\n", pass ? "PASS" : "FAIL", label);
}

static int ReadWheel(uint32_t ccr, GPIO_TypeDef *in1, unsigned pin1,
                     GPIO_TypeDef *in2, unsigned pin2, bool invert)
{
  const bool first = (in1->output & pin1) != 0;
  const bool second = (in2->output & pin2) != 0;
  if (ccr == 0) return first && second ? 0 : 999;
  if (first == second) return 999;
  return first != invert ? (int)ccr : -(int)ccr;
}

static void ReadWheels(int out[4])
{
  /* Independent physical expectations, in LF/LR/RF/RR order. */
  out[0] = ReadWheel(tim3.CCR[2], GPIOB, GPIO_PIN_5, GPIOB, GPIO_PIN_4, false);
  out[1] = ReadWheel(tim4.CCR[3], GPIOB, GPIO_PIN_7, GPIOB, GPIO_PIN_8, true);
  out[2] = ReadWheel(tim4.CCR[0], GPIOA, GPIO_PIN_5, GPIOA, GPIO_PIN_4, false);
  out[3] = ReadWheel(tim3.CCR[3], GPIOA, GPIO_PIN_6, GPIOB, GPIO_PIN_3, true);
}

static void Expect(const char *label, int lf, int lr, int rf, int rr)
{
  int out[4];
  ReadWheels(out);
  const bool match = out[0] == lf && out[1] == lr && out[2] == rf && out[3] == rr;
  Check(label, match);
  if (!match) printf("  actual [%d %d %d %d], expected [%d %d %d %d]\n",
                     out[0], out[1], out[2], out[3], lf, lr, rf, rr);
}

static void Send(uint8_t lx, uint8_t ly, uint8_t rx, uint8_t ry, unsigned buttons)
{
  tick += 10U;
  const PS2_State frame = {.last_valid_ms = tick, .status = PS2_VALID,
                           .lx = lx, .ly = ly, .rx = rx, .ry = ry, .buttons = buttons};
  Control_Update(tick, PS2_VALID_FRAME, &frame);
}

static void Center(void) { Send(128, 128, 128, 128, 0); }
static void Forward(void) { Send(128, 0, 128, 128, 0); }

static void ResetControl(void)
{
  Motor_Stop(tick);
  tick += 120U;
  Control_Init();
}

static void Arm(void)
{
  ResetControl();
  Center();
  Center();
  Center();
}

static void TestLocked(void)
{
  Arm();
  Check("qualification build reports receiver unverified", !control_watch.receiver_verified);
  Check("qualification build counts centered frames but stays locked",
        !control_watch.armed && control_watch.centered_frames == 3U);
  Forward();
  Expect("qualification build ignores maximum motion", 0, 0, 0, 0);
  control_watch.receiver_verified = true;
  control_watch.armed = true;
  Forward();
  Expect("qualification lock is enforced by build setting", 0, 0, 0, 0);
}

static void TestEnabled(void)
{
  ResetControl();
  Check("enabled build reports receiver verified and starts locked",
        control_watch.receiver_verified && !control_watch.armed);
  Forward();
  Expect("power-on off-center lock", 0, 0, 0, 0);
  Center();
  Center();
  Send(128, 128, 128, 0, 0);
  Check("off-center right vertical interrupts arming", control_watch.centered_frames == 0);
  Center();
  Center();
  Check("two centered frames stay locked", !control_watch.armed);
  Center();
  Check("third centered frame arms", control_watch.armed);
  Expect("arming frame stays stopped", 0, 0, 0, 0);
  Forward();
  Expect("forward", 40, 40, 40, 40);
  Arm();
  Send(128, 255, 128, 128, 0);
  Expect("backward", -40, -40, -40, -40);
  Arm();
  Send(0, 128, 128, 128, 0);
  Expect("left strafe", -40, 40, 40, -40);
  Arm();
  Send(255, 128, 128, 128, 0);
  Expect("right strafe", 40, -40, -40, 40);
  Arm();
  Send(128, 128, 0, 128, 0);
  Expect("left turn", -40, -40, 40, 40);
  Arm();
  Send(128, 128, 255, 128, 0);
  Expect("right turn", 40, 40, -40, -40);
  Arm();
  Send(0, 0, 255, 128, 0);
  Expect("mixed axes uniformly limited", 13, 40, 13, -13);
  Arm();
  Send(136, 136, 128, 128, 0);
  Expect("left diagonal within dead zone", 0, 0, 0, 0);
  Send(144, 144, 128, 128, 0);
  Expect("left diagonal outside dead zone", 0, -4, -4, 0);
  Arm();
  Send(128, 99, 128, 128, 0);
  Expect("small forward deflection gives small duty", 5, 5, 5, 5);
  Arm();
  Send(128, 128, 140, 255, 0);
  Expect("right horizontal dead zone independent of vertical", 0, 0, 0, 0);
  Send(128, 128, 196, 128, 0);
  Expect("partial right turn", 19, 19, -19, -19);
  Send(128, 128, 196, 255, 0);
  Expect("right vertical does not change a partial turn", 19, 19, -19, -19);
  Send(128, 128, 128, 0, 0);
  Expect("right vertical alone does not drive", 0, 0, 0, 0);
  Arm();
  Forward();
  Center();
  Expect("return to center brakes four wheels", 0, 0, 0, 0);
  Forward();
  Send(128, 0, 128, 128, 1);
  Expect("SELECT brakes with stick still forward", 0, 0, 0, 0);
  Send(128, 0, 128, 128, 1);
  Expect("held SELECT continues braking", 0, 0, 0, 0);
  Forward();
  Expect("SELECT release resumes current forward command", 40, 40, 40, 40);
  ++tick;
  Control_Update(tick, PS2_INVALID_FRAME, NULL);
  Expect("invalid frame brakes immediately", 0, 0, 0, 0);
  Forward();
  Expect("off-center reconnection remains locked", 0, 0, 0, 0);
  Center();
  Center();
  Forward();
  Expect("two centered reconnection frames are insufficient", 0, 0, 0, 0);
  Center();
  Center();
  Center();
  Forward();
  Expect("three centered reconnection frames restore commands", 40, 40, 40, 40);
  tick += 49U;
  Control_Update(tick, PS2_NO_UPDATE, NULL);
  Expect("valid frame age 49 ms still permits drive", 40, 40, 40, 40);
  ++tick;
  Control_Update(tick, PS2_NO_UPDATE, NULL);
  Expect("valid frame age 50 ms brakes", 0, 0, 0, 0);
  Forward();
  Expect("timeout requires centering again", 0, 0, 0, 0);
  Arm();
  Forward();
  const PS2_State stale = {.last_valid_ms = tick - 50U, .lx = 128, .ly = 0,
                           .rx = 128, .ry = 128, .status = PS2_VALID};
  Control_Update(tick, PS2_VALID_FRAME, &stale);
  Expect("already stale event also disarms and brakes", 0, 0, 0, 0);
  Check("stale event clears arming state", !control_watch.armed);
}

static void TestMotor(void)
{
  ResetControl();
  Motor_SetWheelPercent(MOTOR_WHEEL_LEFT_FRONT, 11, tick);
  Motor_SetWheelPercent(MOTOR_WHEEL_LEFT_REAR, 22, tick);
  Motor_SetWheelPercent(MOTOR_WHEEL_RIGHT_FRONT, 33, tick);
  Motor_SetWheelPercent(MOTOR_WHEEL_RIGHT_REAR, 39, tick);
  Expect("four named wheels write distinct CCR and GPIO pairs", 11, 22, 33, 39);
  Motor_StopOne(MOTOR_WHEEL_RIGHT_REAR, ++tick);
  Expect("TIM3 CH3 survives stopping TIM3 CH4", 11, 22, 33, 0);
  Motor_StopOne(MOTOR_WHEEL_LEFT_REAR, ++tick);
  Expect("TIM4 CH1 survives stopping TIM4 CH4", 11, 0, 33, 0);
  Motor_SetWheelPercent(MOTOR_WHEEL_LEFT_FRONT, -11, ++tick);
  Expect("first reversal command brakes only selected wheel", 0, 0, 33, 0);
  tick += 99U;
  Motor_SetWheelPercent(MOTOR_WHEEL_LEFT_FRONT, -11, tick);
  Expect("reversal blocked at 99 ms", 0, 0, 33, 0);
  Motor_SetWheelPercent(MOTOR_WHEEL_LEFT_FRONT, -11, ++tick);
  Expect("fresh reversal allowed at 100 ms", -11, 0, 33, 0);
}

int main(void)
{
  Motor_EarlyStop();
  Motor_Init();
  printf("Receiver build setting: %d\n", CONTROL_RECEIVER_LINK_VERIFIED);
  Check("all four physical PWM channels start", started3 == 12U && started4 == 9U);
  Expect("startup direction pins brake and PWM is zero", 0, 0, 0, 0);
  if (CONTROL_RECEIVER_LINK_VERIFIED == 1) TestEnabled();
  else TestLocked();
  TestMotor();
  printf("%u checks, %u failures\n", checks, failures);
  return failures != 0U;
}
