#include "Pid.h"

void Pid::reset() {
  integ_ = 0.0f;
  prevMeas_ = 0.0f;
  dFilt_ = 0.0f;
  first_ = true;
  p_ = i_ = d_ = 0.0f;
  out_ = clamp(0.0f);
}

float Pid::update(float setpoint, float measurement, float dtS) {
  if (dtS <= 0.0f) return out_;
  const float e = reverse_ ? (measurement - setpoint) : (setpoint - measurement);

  p_ = g_.kp * e;

  // Derivative of the error, taken from the measurement only.
  float dErr = 0.0f;
  if (!first_) {
    const float dMeas = (measurement - prevMeas_) / dtS;
    dErr = reverse_ ? dMeas : -dMeas;
  }
  first_ = false;
  prevMeas_ = measurement;
  const float alpha = tauD_ > 0.0f ? dtS / (tauD_ + dtS) : 1.0f;
  dFilt_ += alpha * (dErr - dFilt_);
  d_ = g_.kd * dFilt_;

  // Integral with conditional integration (anti-windup).
  const float next = integ_ + g_.ki * e * dtS;
  const float uTry = p_ + next + d_;
  const bool pushingHigh = uTry > hi_ && e > 0.0f;
  const bool pushingLow = uTry < lo_ && e < 0.0f;
  if (!pushingHigh && !pushingLow) integ_ = next;
  integ_ = clamp(integ_);
  i_ = integ_;

  out_ = clamp(p_ + i_ + d_);
  return out_;
}
