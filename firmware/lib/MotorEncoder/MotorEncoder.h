// MotorEncoder — 2-channel hall quadrature encoder, x4 decoding with
// GPIO interrupts on both edges of A and B.
//
// The GM25-370 encoder board must be powered from 3.3 V: its outputs are
// pulled up to its supply, and ESP32 inputs are NOT 5 V tolerant.
#pragma once

#include <Arduino.h>

class MotorEncoder {
 public:
  MotorEncoder(uint8_t pinA, uint8_t pinB);

  void begin();
  void end();

  int32_t count() const;
  void reset();
  // Transitions where A and B changed at once (missed edge / noise).
  uint32_t errors() const;

 private:
  static void IRAM_ATTR isr(void* arg);

  uint8_t pinA_, pinB_;
  volatile int32_t count_ = 0;
  volatile uint32_t errors_ = 0;
  volatile uint8_t state_ = 0;
  mutable portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
};
