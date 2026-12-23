#include "Hardware.h"

#include "config.h"
#include "pins.h"

namespace {

constexpr uint16_t lo(uint16_t a, uint16_t b) { return a < b ? a : b; }
constexpr uint16_t hi(uint16_t a, uint16_t b) { return a > b ? a : b; }

// Linear interpolation between two pulses, f clamped to 0..1.
uint16_t lerpUs(uint16_t at0, uint16_t at1, float f) {
  if (f < 0.0f) f = 0.0f;
  if (f > 1.0f) f = 1.0f;
  return static_cast<uint16_t>(at0 + (float(at1) - float(at0)) * f + 0.5f);
}

}  // namespace

// Servo limits = the two configured positions: the program can never send
// a pulse outside them.
Hardware::Hardware()
    : pawl_(pins::SERVO_PAWL, cfg::LEDC_CH_SERVO_PAWL, cfg::SERVO_PAWL_CAL.usAt0,
            cfg::SERVO_PAWL_CAL.usAt180,
            lo(cfg::PAWL_US_ENGAGED, cfg::PAWL_US_LIFTED),
            hi(cfg::PAWL_US_ENGAGED, cfg::PAWL_US_LIFTED)),
      cam_(pins::SERVO_CAM, cfg::LEDC_CH_SERVO_CAM, cfg::SERVO_CAM_CAL.usAt0,
           cfg::SERVO_CAM_CAL.usAt180, lo(cfg::CAM_US_CLOSED, cfg::CAM_US_OPEN),
           hi(cfg::CAM_US_CLOSED, cfg::CAM_US_OPEN)),
      motor_(pins::MOTOR_PWM, pins::MOTOR_IN1, pins::MOTOR_IN2, pins::MOTOR_STBY,
             cfg::LEDC_CH_MOTOR, cfg::MOTOR_PWM_HZ, cfg::MOTOR_PWM_BITS),
      encoder_(pins::ENC_A, pins::ENC_B) {}

void Hardware::begin() {
  motor_.begin();  // standby, coasting
  motor_.setInverted(cfg::MOTOR_INVERTED);
  encoder_.begin();
  pawl_.attach(cfg::PAWL_US_ENGAGED);
  cam_.attach(cfg::CAM_US_CLOSED);
}

void Hardware::apply(const logic::Outputs& out) {
  pawl_.writeUs(lerpUs(cfg::PAWL_US_ENGAGED, cfg::PAWL_US_LIFTED, out.pawlLift));
  cam_.writeUs(lerpUs(cfg::CAM_US_CLOSED, cfg::CAM_US_OPEN, out.camOpen));
  motor_.drive(out.motorDuty);  // 0 -> coast (standby)
}
