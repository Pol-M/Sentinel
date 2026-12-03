// Motor — brushed DC motor on one L298N channel (ENA = PWM, IN1/IN2 = direction).
// Written for Arduino-ESP32 core 2.x (ledcSetup / ledcAttachPin).
#pragma once

#include <Arduino.h>

class Motor {
 public:
  Motor(uint8_t pinEn, uint8_t pinIn1, uint8_t pinIn2, uint8_t ledcChannel,
        uint32_t pwmHz, uint8_t pwmBits);

  // Configures the pins and leaves the motor coasting.
  void begin();

  // duty in [-1, 1]; the sign selects the direction (+ = IN1 high).
  void drive(float duty);
  // EN low: the bridge is off and the motor spins freely.
  void coast();
  // Both motor terminals tied together: dynamic braking.
  void brake();

  // Swap the meaning of + and - (wiring polarity).
  void setInverted(bool inverted) { inverted_ = inverted; }
  bool inverted() const { return inverted_; }
  float duty() const { return duty_; }

 private:
  void setDirection(int dir);  // +1, -1, 0 (both low)
  void writeDuty(float magnitude);

  uint8_t en_, in1_, in2_, ch_;
  uint32_t hz_;
  uint8_t bits_;
  bool inverted_ = false;
  float duty_ = 0.0f;
  int dir_ = 0;
};
