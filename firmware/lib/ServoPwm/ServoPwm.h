// ServoPwm — hobby servo driven by the ESP32 LEDC peripheral (50 Hz).
// Written for Arduino-ESP32 core 2.x (ledcSetup / ledcAttachPin).
#pragma once

#include <Arduino.h>

class ServoPwm {
 public:
  // usAt0 / usAt180: pulse widths for 0 deg and 180 deg (linear mapping).
  // limitMin / limitMax: pulses are always clamped to this window.
  ServoPwm(uint8_t pin, uint8_t ledcChannel, uint16_t usAt0, uint16_t usAt180,
           uint16_t limitMin, uint16_t limitMax);

  // Starts sending pulses, beginning at startUs (clamped).
  void attach(uint16_t startUs);
  // Stops pulses and drives the pin low: the servo goes limp.
  void detach();
  bool attached() const { return attached_; }

  // Returns the pulse actually applied after clamping.
  uint16_t writeUs(uint16_t us);
  uint16_t writeDeg(float deg);

  void setLimits(uint16_t limitMin, uint16_t limitMax);
  uint16_t limitMin() const { return limitMin_; }
  uint16_t limitMax() const { return limitMax_; }
  uint16_t pulseUs() const { return pulseUs_; }
  float degForUs(uint16_t us) const;
  uint16_t usForDeg(float deg) const;

 private:
  static constexpr uint32_t kFreqHz = 50;
  static constexpr uint8_t kResBits = 16;
  static constexpr uint32_t kPeriodUs = 1000000UL / kFreqHz;

  uint16_t clamp(uint16_t us) const;
  void output(uint16_t us);

  uint8_t pin_;
  uint8_t ch_;
  uint16_t usAt0_;
  uint16_t usAt180_;
  uint16_t limitMin_;
  uint16_t limitMax_;
  uint16_t pulseUs_ = 0;
  bool attached_ = false;
};
