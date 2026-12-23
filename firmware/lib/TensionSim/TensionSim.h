// TensionSim - simulated load cell, used until the real load cell (HX711)
// is installed. Plain C++ (no Arduino), unit-testable.
//
// NOT a physical model of the device: it only gives the control loop
// something that reacts, so the logic and the PID can be tried on the bench.
//
//   load      = tension the climber would put on the rope (set with keys),
//               plus a slow random drift when noise is on.
//   T_eq      = load                                 normally
//             = load * (1 - camRelease * camOpen)    while the cam is the
//               only thing holding the rope (LOWER): the more the cam
//               opens, the more rope slips and the lower the tension.
//   tension   follows T_eq with a first-order lag (time constant tau),
//   measured  = tension + white noise (when noise is on). Never below 0.
#pragma once

#include <stdint.h>

struct TensionSimParams {
  float tauS;        // lag of the tension, s
  float camRelease;  // tension reduction per unit of cam opening (0..1 of travel)
  float noiseN;      // measurement noise amplitude, N
  float driftN;      // max slow drift of the load, N
};

class TensionSim {
 public:
  explicit TensionSim(const TensionSimParams& p) : p_(p) {}

  void setLoad(float n) { load_ = n < 0.0f ? 0.0f : n; }
  float load() const { return load_; }
  void setNoise(bool on) { noise_ = on; }
  bool noise() const { return noise_; }

  // camOpen: cam opening as a fraction of its full travel (0 = closed).
  // releasing: true while the cam controls the rope (LOWER).
  void update(float dtS, float camOpen, bool releasing);

  float tension() const { return measured_; }  // what the "load cell" reads
  float drift() const { return drift_; }

 private:
  float rnd();  // uniform in [-1, 1], small deterministic generator

  TensionSimParams p_;
  float load_ = 0.0f;
  bool noise_ = true;
  float drift_ = 0.0f;
  float t_ = 0.0f;
  float measured_ = 0.0f;
  uint32_t seed_ = 12345u;
};
