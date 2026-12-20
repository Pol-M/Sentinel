// Sentinel — main firmware entry point.
//
// Not implemented yet: the state machine, control loop and serial console
// will live in src/app/ and src/console/ (see firmware/README.md).
// For now this only puts every actuator output in a defined idle state.
// Bench tests for individual parts are in src/bench/ (own PlatformIO envs).

#include <Arduino.h>

#include "pins.h"

void setup() {
  // Actuator outputs low: motor bridge disabled, no servo pulses.
  const uint8_t outputs[] = {pins::MOTOR_STBY, pins::MOTOR_PWM, pins::MOTOR_IN1,
                             pins::MOTOR_IN2,
                             pins::SERVO_CAM, pins::SERVO_PAWL};
  for (uint8_t pin : outputs) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  Serial.begin(115200);
  Serial.println(F("Sentinel firmware skeleton — no control logic yet."));
}

void loop() {}
