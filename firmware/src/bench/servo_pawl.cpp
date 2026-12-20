// Bench test: DFRobot DF9GMS micro servo (lifts the pawl).
//
//   pio run -e bench_servo_pawl -t upload -t monitor
//
// Wiring: signal -> GPIO 27 (pins::SERVO_PAWL), red -> 5 V (DFR0379 buck),
//         brown/black -> GND shared with the ESP32.
// Small micro servo: do not hold it against an end stop. If it buzzes
// at an end, reduce the limit (min/max) until it is quiet.
// Goal: find the end points and note them in config.h (SERVO_PAWL_CAL).

#include <Arduino.h>
#include <ServoPwm.h>

#include "config.h"
#include "pins.h"
#include "servo_bench.h"

static ServoPwm pawl(pins::SERVO_PAWL, cfg::LEDC_CH_SERVO_PAWL,
                     cfg::SERVO_PAWL_CAL.usAt0, cfg::SERVO_PAWL_CAL.usAt180,
                     cfg::SERVO_PAWL_CAL.limitMin, cfg::SERVO_PAWL_CAL.limitMax);

void setup() { servo_bench::run("PAWL servo (DF9GMS)", pawl); }

void loop() {}
