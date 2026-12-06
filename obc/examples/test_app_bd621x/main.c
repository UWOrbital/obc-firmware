/**
 * Bench test for the ADCS Rev 1 magnetorquer H-bridges (BD6210F-E2), driven
 * from an RM46 LaunchPad through the bd621x driver.
 *
 * X axis wiring (pwm2/pwm3 reach LaunchPad header J4):
 *   FIN : pwm2 -> N2HET1[12] -> J4 pin 6 -> ADCS H1 pin 17 (FIN)
 *   RIN : pwm3 -> N2HET1[14] -> J4 pin 5 -> ADCS H1 pin 18 (RIN)
 *   5V  : bench supply       -> ADCS H1 pin 38
 *   GND : LaunchPad J5 pin 1 + bench supply return -> ADCS H1 pin 20
 *
 * Sequence per cycle: forward 50 % duty (PWM on FIN, RIN low), hold for
 * STEP_HOLD_MS, then reverse 50 % duty (PWM on RIN, FIN low). Watch FIN/RIN
 * on the scope, or the BD6210F outputs (MAG_X+/- on the ADCS J1 connector)
 * once the ADCS board is connected and powered.
 *
 * Debug output: 115200 baud, XDS110 "Class Application/User UART" COM port.
 * LED3 (GIOB[2]) toggles once per completed cycle.
 */

#include "obc_errors.h"
#include "obc_print.h"
#include "bd621x.h"

#include <FreeRTOS.h>
#include <os_task.h>

#include <sys_common.h>
#include <sys_core.h>
#include <gio.h>
#include <sci.h>
#include <het.h>

/* 50 us -> 20 kHz, the minimum PWM frequency the BD621x allows (20-100 kHz). */
#define MTQ_PWM_PERIOD_US 50.0

#define STEP_HOLD_MS 100000000U

static StaticTask_t taskBuffer;
static StackType_t taskStack[1024];

static void setAxis(const char *name, const DC_motor_t *mtq, float speed) {
  obc_error_code_t errCode = setMotorSpeed(mtq, speed, MTQ_PWM_PERIOD_US);
  sciPrintf("MTQ %s: duty %d%% -> %s (err %d)\r\n", name, (int32_t)(speed * 100.0f),
            (errCode == OBC_ERR_CODE_SUCCESS) ? "OK" : "FAILED", (int32_t)errCode);
}

static void testAxis(const char *name, const DC_motor_t *mtq) {
  //   static const float dutySteps[] = {0.25f, 0.5f, 0.75f, 1.0f};
  sciPrintf("---- Axis %s: forward (PWM on FIN, RIN low) ----\r\n", name);
  setAxis(name, mtq, 0.5f);

  vTaskDelay(pdMS_TO_TICKS(STEP_HOLD_MS));

  sciPrintf("---- Axis %s: reverse (PWM on RIN, FIN low) ----\r\n", name);
  setAxis(name, mtq, -0.5f);
}

static void vMtqTestTask(void *pvParameters) {
  const DC_motor_t mtqX = {.hetBase = hetRAM1, .finPwm = pwm2, .rinPwm = pwm3, .maxSpeed = 1.0f};

  sciPrintf("\r\nBD621x magnetorquer PWM bench test\r\n");
  //   sciPrintf("PWM: 50 us / 20 kHz, X axis on J4-6 (FIN) / J4-5 (RIN)\r\n");

  obc_error_code_t errCode = startMotor(&mtqX);
  sciPrintf("startMotor X: err %d\r\n", (int32_t)errCode);

  uint32_t led = 0;
  while (1) {
    testAxis("X", &mtqX);

    led ^= 1U;
    gioSetBit(gioPORTB, 2, led);
    sciPrintf("==== Cycle complete, restarting ====\r\n");
  }
}

int main(void) {
  gioInit();
  sciInit();
  hetInit();

  initSciPrint();

  /* hetInit() leaves every N2HET1 pin configured as an input (hetREG1->DIR == 0),
   * so the PWM instructions would run but never drive the pins. Force the six
   * PWM pins used here to output mode. */
  hetREG1->DIR |= (1U << 8) | (1U << 10) | (1U << 12) | (1U << 14) | (1U << 16) | (1U << 18);

  xTaskCreateStatic(vMtqTestTask, "mtq_test", 1024, NULL, 1, taskStack, &taskBuffer);

  vTaskStartScheduler();

  while (1)
    ;
}