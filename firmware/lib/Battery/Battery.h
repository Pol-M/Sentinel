// Battery - battery voltage and estimated charge from a resistor divider.
// Pure C++ (no Arduino): the caller reads the ADC and passes the voltage
// measured at the pin, so this can be tested on the PC.
//
//   battery + --- R_top ---+--- R_bottom --- GND
//                          |
//                       ADC pin  (V_pin = V_bat * R_bottom / (R_top + R_bottom))
//
// V_bat = V_pin * (R_top + R_bottom) / R_bottom * calGain
//
// The percentage comes from a RESTING-voltage table (open-circuit voltage
// of the battery). Under load the voltage sags, so the percentage reads
// LOW while the motor or the servos draw current and recovers afterwards.
// It is an estimate for display, not a validated threshold.
#pragma once

#include <stdint.h>

struct BatteryParams {
  float rTopOhm;      // divider resistor from battery + to the pin
  float rBottomOhm;   // divider resistor from the pin to GND
  float calGain;      // correction factor (multimeter / reading), 1 = none
  float filterTauS;   // low-pass time constant of the shown voltage
  float presentMinV;  // below this: no battery / divider not connected
};

// Resting voltage -> state of charge, points sorted by rising voltage.
struct SocPoint {
  float volts;
  float percent;
};

class Battery {
 public:
  Battery(const BatteryParams& p, const SocPoint* table, uint8_t tableLen);

  // pinVolts: voltage measured at the ADC pin. dtS: time since last call.
  void update(float pinVolts, float dtS);

  float volts() const { return filtered_; }    // filtered battery voltage
  float rawVolts() const { return raw_; }      // last reading, unfiltered
  float percent() const { return percentFromVolts(filtered_); }
  bool present() const { return filtered_ >= p_.presentMinV; }

  // Lowest / highest raw reading since resetStats() (load sag).
  float minVolts() const { return min_; }
  float maxVolts() const { return max_; }
  void resetStats();

  float percentFromVolts(float v) const;
  float batteryVoltsFromPin(float pinVolts) const;

  void setCalGain(float g) { p_.calGain = g; }
  float calGain() const { return p_.calGain; }
  // Gain that makes the current reading equal to a multimeter value.
  float gainFor(float measuredVolts) const;

 private:
  BatteryParams p_;
  const SocPoint* table_;
  uint8_t n_;
  float raw_ = 0.0f;
  float filtered_ = 0.0f;
  float min_ = 0.0f;
  float max_ = 0.0f;
  bool first_ = true;
};
