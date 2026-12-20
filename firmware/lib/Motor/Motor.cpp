#include "Motor.h"

Motor::Motor(uint8_t pinPwm, uint8_t pinIn1, uint8_t pinIn2, uint8_t pinStby,
             uint8_t ledcChannel, uint32_t pwmHz, uint8_t pwmBits)
    : pwm_(pinPwm), in1_(pinIn1), in2_(pinIn2), stby_(pinStby),
      ch_(ledcChannel), hz_(pwmHz), bits_(pwmBits) {}

void Motor::begin() {
  pinMode(stby_, OUTPUT);
  digitalWrite(stby_, LOW);
  pinMode(in1_, OUTPUT);
  pinMode(in2_, OUTPUT);
  ledcSetup(ch_, hz_, bits_);
  ledcAttachPin(pwm_, ch_);
  coast();
}

void Motor::drive(float duty) {
  if (duty > 1.0f) duty = 1.0f;
  if (duty < -1.0f) duty = -1.0f;
  if (duty == 0.0f) {
    coast();
    return;
  }
  int dir = duty > 0.0f ? 1 : -1;
  if (inverted_) dir = -dir;
  if (dir != dir_) {
    writeDuty(0.0f);  // never switch direction while driving
    digitalWrite(in1_, dir > 0 ? HIGH : LOW);
    digitalWrite(in2_, dir < 0 ? HIGH : LOW);
    dir_ = dir;
  }
  digitalWrite(stby_, HIGH);
  writeDuty(duty > 0.0f ? duty : -duty);
  duty_ = duty;
}

void Motor::coast() {
  writeDuty(0.0f);
  digitalWrite(in1_, LOW);
  digitalWrite(in2_, LOW);
  digitalWrite(stby_, LOW);
  dir_ = 0;
  duty_ = 0.0f;
}

void Motor::brake() {
  digitalWrite(in1_, HIGH);
  digitalWrite(in2_, HIGH);
  writeDuty(1.0f);
  digitalWrite(stby_, HIGH);
  dir_ = 0;
  duty_ = 0.0f;
}

void Motor::writeDuty(float magnitude) {
  const uint32_t maxDuty = (1UL << bits_) - 1;
  ledcWrite(ch_, static_cast<uint32_t>(magnitude * maxDuty + 0.5f));
}
