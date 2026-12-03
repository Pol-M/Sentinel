#include "ServoPwm.h"

ServoPwm::ServoPwm(uint8_t pin, uint8_t ledcChannel, uint16_t usAt0,
                   uint16_t usAt180, uint16_t limitMin, uint16_t limitMax)
    : pin_(pin), ch_(ledcChannel), usAt0_(usAt0), usAt180_(usAt180) {
  setLimits(limitMin, limitMax);
  pulseUs_ = clamp((limitMin_ + limitMax_) / 2);
}

void ServoPwm::attach(uint16_t startUs) {
  ledcSetup(ch_, kFreqHz, kResBits);
  ledcAttachPin(pin_, ch_);
  attached_ = true;
  output(clamp(startUs));
}

void ServoPwm::detach() {
  if (attached_) {
    ledcWrite(ch_, 0);
    ledcDetachPin(pin_);
  }
  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, LOW);
  attached_ = false;
}

uint16_t ServoPwm::writeUs(uint16_t us) {
  const uint16_t applied = clamp(us);
  pulseUs_ = applied;
  if (attached_) output(applied);
  return applied;
}

uint16_t ServoPwm::writeDeg(float deg) { return writeUs(usForDeg(deg)); }

void ServoPwm::setLimits(uint16_t limitMin, uint16_t limitMax) {
  if (limitMin > limitMax) {
    const uint16_t t = limitMin;
    limitMin = limitMax;
    limitMax = t;
  }
  limitMin_ = limitMin;
  limitMax_ = limitMax;
  if (pulseUs_ != 0) writeUs(pulseUs_);  // re-clamp current position
}

float ServoPwm::degForUs(uint16_t us) const {
  return (float(us) - usAt0_) * 180.0f / (float(usAt180_) - usAt0_);
}

uint16_t ServoPwm::usForDeg(float deg) const {
  const float us = usAt0_ + deg * (float(usAt180_) - usAt0_) / 180.0f;
  if (us < 0.0f) return 0;
  if (us > 65535.0f) return 65535;
  return static_cast<uint16_t>(us + 0.5f);
}

uint16_t ServoPwm::clamp(uint16_t us) const {
  if (us < limitMin_) return limitMin_;
  if (us > limitMax_) return limitMax_;
  return us;
}

void ServoPwm::output(uint16_t us) {
  pulseUs_ = us;
  const uint32_t maxDuty = (1UL << kResBits) - 1;
  const uint32_t duty = (uint32_t(us) * maxDuty) / kPeriodUs;
  ledcWrite(ch_, duty);
}
