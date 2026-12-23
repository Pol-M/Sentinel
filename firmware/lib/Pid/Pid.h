// Pid - discrete PID controller. Plain C++ (no Arduino), unit-testable.
//
//   u = Kp*e + Ki*integral(e dt) + Kd*de/dt,   u clamped to [outMin, outMax]
//
// - Direct action:  e = setpoint - measurement (output rises when the
//   measurement is BELOW the setpoint).
//   Reverse action: e = measurement - setpoint (output rises when the
//   measurement is ABOVE the setpoint). Sentinel's cam uses reverse action:
//   more tension than wanted -> open the cam more.
// - Derivative on the measurement (no kick when the setpoint changes), with
//   a first-order low-pass filter (time constant tauD) against noise.
// - Anti-windup: the integral stops growing while the output is saturated
//   and is kept inside the output limits.
// - The integral is stored already multiplied by Ki, so changing Ki while
//   running does not make the output jump.
#pragma once

struct PidGains {
  float kp;
  float ki;  // 1/s
  float kd;  // s
};

class Pid {
 public:
  Pid(const PidGains& gains, float outMin, float outMax, bool reverse,
      float tauD = 0.05f)
      : g_(gains), lo_(outMin), hi_(outMax), reverse_(reverse), tauD_(tauD) {}

  void setGains(const PidGains& g) { g_ = g; }
  const PidGains& gains() const { return g_; }

  // Clears the integral and the derivative memory; output back to outMin.
  void reset();

  // One control step. dtS = time since the previous call, in seconds.
  float update(float setpoint, float measurement, float dtS);

  // Last terms, for display / logging.
  float p() const { return p_; }
  float i() const { return i_; }
  float d() const { return d_; }
  float output() const { return out_; }

 private:
  float clamp(float v) const { return v < lo_ ? lo_ : (v > hi_ ? hi_ : v); }

  PidGains g_;
  float lo_, hi_;
  bool reverse_;
  float tauD_;
  float integ_ = 0.0f;  // = Ki * integral(e dt)
  float prevMeas_ = 0.0f;
  float dFilt_ = 0.0f;
  bool first_ = true;
  float p_ = 0.0f, i_ = 0.0f, d_ = 0.0f, out_ = 0.0f;
};
