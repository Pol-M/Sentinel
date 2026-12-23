#include "TensionSim.h"

float TensionSim::rnd() {
  seed_ = seed_ * 1664525u + 1013904223u;  // LCG
  return (seed_ >> 8) * (2.0f / 16777215.0f) - 1.0f;
}

void TensionSim::update(float dtS, float camOpen, bool releasing) {
  if (dtS <= 0.0f) return;

  // Slow random walk of the load, bounded to +-driftN.
  if (noise_) {
    drift_ += rnd() * p_.driftN * dtS;
    if (drift_ > p_.driftN) drift_ = p_.driftN;
    if (drift_ < -p_.driftN) drift_ = -p_.driftN;
  } else {
    drift_ = 0.0f;
  }
  float load = load_ + drift_;
  if (load < 0.0f) load = 0.0f;

  float teq = load;
  if (releasing) {
    if (camOpen < 0.0f) camOpen = 0.0f;
    teq = load * (1.0f - p_.camRelease * camOpen);
    if (teq < 0.0f) teq = 0.0f;
  }

  const float a = p_.tauS > 0.0f ? dtS / (p_.tauS + dtS) : 1.0f;
  t_ += a * (teq - t_);

  measured_ = t_ + (noise_ ? rnd() * p_.noiseN : 0.0f);
  if (measured_ < 0.0f) measured_ = 0.0f;
}
