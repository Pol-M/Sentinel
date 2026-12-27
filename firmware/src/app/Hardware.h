// Hardware - owns the drivers (servos, motor, encoder, battery ADC) and
// turns the controller's fractions into pulses and duty. The only place
// where the main program touches pins. Also used by bench_system.
#pragma once

#include <Battery.h>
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

  // Reads the battery divider (GPIO 35, averaged) and updates battery().
  // Call every cfg::BATT_PERIOD_MS; dtS = time since the last call.
  void updateBattery(float dtS);
  Battery& battery() { return battery_; }
  const Battery& battery() const { return battery_; }

  uint16_t pawlUs() const { return pawl_.pulseUs(); }
  uint16_t camUs() const { return cam_.pulseUs(); }
  float motorDuty() const { return motor_.duty(); }

 private:
  ServoPwm pawl_;
  ServoPwm cam_;
  Motor motor_;
  MotorEncoder encoder_;
  Battery battery_;
};
