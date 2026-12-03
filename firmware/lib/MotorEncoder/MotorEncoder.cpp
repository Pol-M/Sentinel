#include "MotorEncoder.h"

#include <driver/gpio.h>

namespace {
// Index = (previous AB << 2) | current AB, with A as bit 1 and B as bit 0.
// Sequence 00 -> 01 -> 11 -> 10 -> 00 counts +1. 2 marks an invalid jump.
constexpr int8_t kInvalid = 2;
DRAM_ATTR const int8_t kTable[16] = {
    0, +1, -1, kInvalid,
    -1, 0, kInvalid, +1,
    +1, kInvalid, 0, -1,
    kInvalid, -1, +1, 0,
};
}  // namespace

MotorEncoder::MotorEncoder(uint8_t pinA, uint8_t pinB) : pinA_(pinA), pinB_(pinB) {}

void MotorEncoder::begin() {
  pinMode(pinA_, INPUT_PULLUP);
  pinMode(pinB_, INPUT_PULLUP);
  state_ = (gpio_get_level((gpio_num_t)pinA_) << 1) |
           gpio_get_level((gpio_num_t)pinB_);
  attachInterruptArg(digitalPinToInterrupt(pinA_), isr, this, CHANGE);
  attachInterruptArg(digitalPinToInterrupt(pinB_), isr, this, CHANGE);
}

void MotorEncoder::end() {
  detachInterrupt(digitalPinToInterrupt(pinA_));
  detachInterrupt(digitalPinToInterrupt(pinB_));
}

int32_t MotorEncoder::count() const {
  portENTER_CRITICAL(&mux_);
  const int32_t c = count_;
  portEXIT_CRITICAL(&mux_);
  return c;
}

void MotorEncoder::reset() {
  portENTER_CRITICAL(&mux_);
  count_ = 0;
  errors_ = 0;
  portEXIT_CRITICAL(&mux_);
}

uint32_t MotorEncoder::errors() const {
  portENTER_CRITICAL(&mux_);
  const uint32_t e = errors_;
  portEXIT_CRITICAL(&mux_);
  return e;
}

void IRAM_ATTR MotorEncoder::isr(void* arg) {
  MotorEncoder* self = static_cast<MotorEncoder*>(arg);
  const uint8_t now = (gpio_get_level((gpio_num_t)self->pinA_) << 1) |
                      gpio_get_level((gpio_num_t)self->pinB_);
  portENTER_CRITICAL_ISR(&self->mux_);
  const int8_t step = kTable[(self->state_ << 2) | now];
  if (step == kInvalid) {
    self->errors_ = self->errors_ + 1;
  } else {
    self->count_ = self->count_ + step;
  }
  self->state_ = now;
  portEXIT_CRITICAL_ISR(&self->mux_);
}
