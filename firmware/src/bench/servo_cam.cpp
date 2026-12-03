// Bench test: Parallax Standard Servo #900-00005 (drives the cam).
//
//   pio run -e bench_servo_cam -t upload -t monitor
//
// Wiring: signal -> GPIO 26 (pins::SERVO_CAM), red -> servo 5 V buck,
//         black -> GND shared with the ESP32.
// Goal: check it moves, find the real end points (min/max us) and note them
// in config.h (SERVO_CAM_CAL).

#include <Arduino.h>
#include <ServoPwm.h>

#include "config.h"
#include "pins.h"
#include "servo_bench.h"

static ServoPwm cam(pins::SERVO_CAM, cfg::LEDC_CH_SERVO_CAM,
                    cfg::SERVO_CAM_CAL.usAt0, cfg::SERVO_CAM_CAL.usAt180,
                    cfg::SERVO_CAM_CAL.limitMin, cfg::SERVO_CAM_CAL.limitMax);

void setup() { servo_bench::run("CAM servo (Parallax)", cam); }

void loop() {}
