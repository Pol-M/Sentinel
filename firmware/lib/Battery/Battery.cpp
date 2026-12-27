#include "Battery.h"

Battery::Battery(const BatteryParams& p, const SocPoint* table, uint8_t tableLen)
    : p_(p), table_(table), n_(tableLen) {}

float Battery::batteryVoltsFromPin(float pinVolts) const {
  return pinVolts * (p_.rTopOhm + p_.rBottomOhm) / p_.rBottomOhm * p_.calGain;
}

void Battery::update(float pinVolts, float dtS) {
  raw_ = batteryVoltsFromPin(pinVolts);
  if (first_) {
    filtered_ = raw_;
    first_ = false;
    resetStats();
    return;
  }
  const float a = (p_.filterTauS > 0.0f) ? dtS / (p_.filterTauS + dtS) : 1.0f;
  filtered_ += a * (raw_ - filtered_);
  if (raw_ < min_) min_ = raw_;
  if (raw_ > max_) max_ = raw_;
}

void Battery::resetStats() {
  min_ = raw_;
  max_ = raw_;
}

float Battery::percentFromVolts(float v) const {
  if (n_ == 0) return 0.0f;
  if (v <= table_[0].volts) return table_[0].percent;
  if (v >= table_[n_ - 1].volts) return table_[n_ - 1].percent;
  for (uint8_t i = 1; i < n_; ++i) {
    if (v <= table_[i].volts) {
      const SocPoint& a = table_[i - 1];
      const SocPoint& b = table_[i];
      return a.percent + (v - a.volts) * (b.percent - a.percent) / (b.volts - a.volts);
    }
  }
  return table_[n_ - 1].percent;
}

float Battery::gainFor(float measuredVolts) const {
  if (filtered_ <= 0.1f) return p_.calGain;
  return p_.calGain * measuredVolts / filtered_;
}
