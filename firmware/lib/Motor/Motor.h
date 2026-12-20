// Motor — brushed DC motor on one channel of a TB6612FNG dual H-bridge.
//
// Truth table (TB6612FNG datasheet), with STBY high:
//   IN1 IN2 PWM  -> output
//    H   L   H   -> forward (PWM on the PWM pin sets speed)
//    L   H   H   -> reverse
//    H   H   x   -> short brake
//    L   L   H   -> stop (outputs off, motor coasts)
//   STBY low     -> standby, both channels off
// Written for Arduino-ESP32 core 2.x (ledcSetup / ledcAttachPin).
#pragma once

#include <Arduino.h>

class Motor {
 public:
  Motor(uint8_t pinPwm, uint8_t pinIn1, uint8_t pinIn2, uint8_t pinStby,
        uint8_t ledcChannel, uint32_t pwmHz, uint8_t pwmBits);

  // Configures the pins, leaves the driver in standby (motor coasting).
  void begin();

  // duty in [-1, 1]; the sign selects the direction (+ = IN1 high).
  void drive(float duty);
  // Outputs off: the motor spins freely. Driver goes to standby.
  void coast();
  // Both motor terminals shorted: dynamic braking.
  void brake();

  // Swap the meaning of + and - (wiring polarity).
  void setInverted(bool inverted) { inverted_ = inverted; }
  bool inverted() const { return inverted_; }
  float duty() const { return duty_; }

 private:
  void writeDuty(float magnitude);

  uint8_t pwm_, in1_, in2_, stby_, ch_;
  uint32_t hz_;
  uint8_t bits_;
  bool inverted_ = false;
  float duty_ = 0.0f;
  int dir_ = 0;
};
