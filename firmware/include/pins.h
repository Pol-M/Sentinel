// Sentinel — GPIO assignment for the ESP32-WROOM-32D DevKit (38-pin, USB-C).
//
// Single source of truth for pins. Keep docs/hardware/pinout.md in sync.
//
// Pins deliberately NOT used:
//   GPIO 6-11  : internal SPI flash (CLK, D0, D1, D2, D3, CMD on the silkscreen)
//   GPIO 0, 2, 5, 12, 15 : strapping pins (boot mode / flash voltage)
//   GPIO 1, 3  : UART0 TX/RX (USB serial console)
//   GPIO 14    : outputs a PWM burst during boot -> not used for actuators
//   GPIO 34, 35, 36 (VP), 39 (VN) : input-only, no internal pull-ups
#pragma once

#include <stdint.h>

namespace pins {

// --- Servos (signal only; 5 V from the DFR0379 buck, common GND) ----------
constexpr uint8_t SERVO_CAM  = 26;  // Parallax Standard Servo (positional) -> cam
constexpr uint8_t SERVO_PAWL = 27;  // DF9GMS micro servo -> lifts the pawl

// --- DC motor through TB6612FNG (channel A) -------------------------------
constexpr uint8_t MOTOR_PWM  = 25;  // PWMA (speed)
constexpr uint8_t MOTOR_IN1  = 33;  // AIN1 (direction)
constexpr uint8_t MOTOR_IN2  = 32;  // AIN2 (direction)
constexpr uint8_t MOTOR_STBY = 23;  // STBY, high = enabled. Add a 10 k pull-down to GND.

// --- GM25-370 hall encoder (power the encoder from 3.3 V, NOT 5 V) -------
constexpr uint8_t ENC_A = 18;
constexpr uint8_t ENC_B = 19;

// --- Battery voltage divider (47 k from battery +, 10 k to GND) -----------
constexpr uint8_t BATTERY_ADC = 35; // ADC1_CH7, input-only (silkscreen may read "25")

// --- Planned, not used yet ------------------------------------------------
constexpr uint8_t HX711_DOUT  = 16; // load cell amplifier data
constexpr uint8_t HX711_SCK   = 17; // load cell amplifier clock

// Free for later: 4, 13, 21 (SDA), 22 (SCL), 34, 36, 39.

}  // namespace pins
