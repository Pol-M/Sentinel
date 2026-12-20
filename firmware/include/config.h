// Sentinel — firmware constants.
//
// Tags follow SENTINEL_PROJECT_OVERVIEW.md:
//   [DECIDED] chosen by the owner, [ASSUMED] working value, [OPEN] unknown.
// Nothing here is a validated safety threshold.
#pragma once

#include <stdint.h>

namespace cfg {

// --- LEDC (PWM) channel allocation ---------------------------------------
// Arduino core 2.x: channels 2n and 2n+1 share a timer.
constexpr uint8_t LEDC_CH_SERVO_CAM  = 0;  // timer 0, 50 Hz
constexpr uint8_t LEDC_CH_SERVO_PAWL = 1;  // timer 0, 50 Hz
constexpr uint8_t LEDC_CH_MOTOR      = 4;  // timer 2, motor frequency

// --- Motor PWM (TB6612FNG: up to 100 kHz) ---------------------------------
constexpr uint32_t MOTOR_PWM_HZ   = 20000;  // [ASSUMED] inaudible; tune on the bench
constexpr uint8_t  MOTOR_PWM_BITS = 10;

// --- Servo pulse calibration ---------------------------------------------
// usAt0 / usAt180: nominal mapping angle <-> pulse.  [ASSUMED, from datasheets]
// limitMin / limitMax: the firmware never sends pulses outside these.
// Start narrow; widen only after checking end points on the bench.
struct ServoCal {
  uint16_t usAt0;
  uint16_t usAt180;
  uint16_t limitMin;
  uint16_t limitMax;
};
// Parallax Standard Servo #900-00005 (cam, positional) [ASSUMED model]:
// datasheet 0.75-2.25 ms for ~0-180 deg [verify on bench].
constexpr ServoCal SERVO_CAM_CAL = {750, 2250, 1000, 2000};
// DFRobot DF9GMS (pawl, positional): nominal 0.5-2.5 ms assumed for
// 0-180 deg [verify on bench].
constexpr ServoCal SERVO_PAWL_CAL = {500, 2500, 1000, 2000};

// Absolute bounds a bench command may widen the limits to.
constexpr uint16_t SERVO_US_ABS_MIN = 500;
constexpr uint16_t SERVO_US_ABS_MAX = 2500;

// --- Motor encoder --------------------------------------------------------
// Counts per OUTPUT shaft revolution in x4 quadrature decoding.
// [OPEN] depends on encoder PPR and gearbox ratio. 0 = unknown; measure it
// with the bench_motor `z` command and one hand-turned output revolution.
constexpr uint32_t ENC_COUNTS_PER_OUTPUT_REV = 0;

// --- Bench-test limits (bench only, not device thresholds) ----------------
constexpr uint8_t  BENCH_MOTOR_MAX_DUTY_PCT = 60;
constexpr uint32_t BENCH_MOTOR_DEFAULT_MS   = 2000;
constexpr uint32_t BENCH_MOTOR_MAX_MS       = 10000;
// Bench motor tester stops a run when the encoder sees no motion for this
// long while the duty is at least this high (stall / encoder unplugged;
// the TB6612FNG has no current sensing). [ASSUMED, bench only - confirm]
constexpr uint32_t BENCH_MOTOR_STALL_MS            = 500;
constexpr uint8_t  BENCH_MOTOR_STALL_MIN_DUTY_PCT  = 20;

}  // namespace cfg
