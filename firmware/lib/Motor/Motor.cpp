#include "Motor.h"

Motor::Motor(uint8_t pinEn, uint8_t pinIn1, uint8_t pinIn2, uint8_t ledcChannel,
             uint32_t pwmHz, uint8_t pwmBits)
    : en_(pinEn), in1_(pinIn1), in2_(pinIn2), ch_(ledcChannel), hz_(pwmHz),
      bits_(pwmBits) {}

void Motor::begin() {
  pinMode(in1_, OUTPUT);
  pinMode(in2_, OUTPUT);
  ledcSetup(ch_, hz_, bits_);
  ledcAttachPin(en_, ch_);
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
    writeDuty(0.0f);  // never switch direction with the bridge enabled
    setDirection(dir);
  }
  duty_ = duty;
  writeDuty(duty > 0.0f ? duty : -duty);
}

void Motor::coast() {
  writeDuty(0.0f);
  setDirection(0);
  duty_ = 0.0f;
}

void Motor::brake() {
  writeDuty(0.0f);
  digitalWrite(in1_, HIGH);
  digitalWrite(in2_, HIGH);
  dir_ = 0;
  duty_ = 0.0f;
  writeDuty(1.0f);  // EN high with IN1 == IN2 -> terminals shorted
}

void Motor::setDirection(int dir) {
  digitalWrite(in1_, dir > 0 ? HIGH : LOW);
  digitalWrite(in2_, dir < 0 ? HIGH : LOW);
  dir_ = dir;
}

void Motor::writeDuty(float magnitude) {
  const uint32_t maxDuty = (1UL << bits_) - 1;
  ledcWrite(ch_, static_cast<uint32_t>(magnitude * maxDuty + 0.5f));
}
