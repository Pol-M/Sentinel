// Older line-command bench test for the CAM servo. Prefer `bench_servos`
// (servo_tester.cpp): both servos, single-key control.
//
//   pio run -e bench_servo_cam -t upload -t monitor
//
// Parallax Standard Servo (positional): each pulse = one angle.
// Wiring: signal -> GPIO 26 (pins::SERVO_CAM), red -> 5 V (DFR0379 buck),
//         black -> GND shared with the ESP32.
// Do not hold it against an end stop. Goal: find the end points and note
// them in config.h (SERVO_CAM_CAL).

#include <Arduino.h>
#include <ServoPwm.h>

#include "config.h"
#include "pins.h"
#include "servo_bench.h"

static ServoPwm cam(pins::SERVO_CAM, cfg::LEDC_CH_SERVO_CAM,
                    cfg::SERVO_CAM_CAL.usAt0, cfg::SERVO_CAM_CAL.usAt180,
                    cfg::SERVO_CAM_CAL.limitMin, cfg::SERVO_CAM_CAL.limitMax);

void setup() { servo_bench::run("CAM servo (Parallax Standard)", cam); }

void loop() {}
