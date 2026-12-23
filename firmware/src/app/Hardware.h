// Hardware - owns the drivers (servos, motor, encoder) and turns the
// controller's fractions into pulses and duty. The only place where the
// main program touches pins.
#pragma once

#include <Controller.h>
#include <Motor.h>
#include <MotorEncoder.h>
#include <ServoPwm.h>

class Hardware {
 public:
  Hardware();

  // Safe state: pawl engaged, cam closed, motor in standby.
  void begin();

  int32_t encoderCount() const { return encoder_.count(); }
  uint32_t encoderErrors() const { return encoder_.errors(); }

  void apply(const logic::Outputs& out);

  uint16_t pawlUs() const { return pawl_.pulseUs(); }
  uint16_t camUs() const { return cam_.pulseUs(); }
  float motorDuty() const { return motor_.duty(); }

 private:
  ServoPwm pawl_;
  ServoPwm cam_;
  Motor motor_;
  MotorEncoder encoder_;
};
