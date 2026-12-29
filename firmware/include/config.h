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
constexpr uint16_t SERVO_US_ABS_MAX = 2600;

// --- Motor encoder --------------------------------------------------------
// The encoder is on the MOTOR shaft (before the gearbox); x4 decoding.
// Counts per OUTPUT shaft revolution: measured by hand with bench_motor
// (key k) on 2026-12-21: 920 and 925 -> mean 922.5, rounded. [MEASURED]
constexpr uint32_t ENC_COUNTS_PER_OUTPUT_REV = 923;
// Counts per MOTOR shaft revolution = 4 x encoder PPR. [OPEN] 0 = unknown;
// set from the encoder label (bench_motor `N e`) or measure (`N m`).
// Gear ratio = ENC_COUNTS_PER_OUTPUT_REV / ENC_COUNTS_PER_MOTOR_REV.
constexpr uint32_t ENC_COUNTS_PER_MOTOR_REV = 0;

// --- Bench-test limits (bench only, not device thresholds) ----------------
constexpr uint8_t  BENCH_MOTOR_MAX_DUTY_PCT = 60;
constexpr uint32_t BENCH_MOTOR_DEFAULT_MS   = 2000;
constexpr uint32_t BENCH_MOTOR_MAX_MS       = 10000;
// Bench motor tester stops a run when the encoder sees no motion for this
// long while the duty is at least this high (stall / encoder unplugged;
// the TB6612FNG has no current sensing). [ASSUMED, bench only - confirm]
constexpr uint32_t BENCH_MOTOR_STALL_MS            = 500;
constexpr uint8_t  BENCH_MOTOR_STALL_MIN_DUTY_PCT  = 20;

// --- Battery monitor (GPIO 35, divider 47 k / 10 k) -----------------------
// Biltema 80-424, 12 V 1.2 Ah VRLA. Max pin voltage at 14.7 V (charging)
// = 2.58 V, inside the ESP32 ADC range at 11 dB (~0.15-3.1 V).
constexpr float BATT_R_TOP_OHM    = 47000.0f;  // battery + -> pin [DECIDED, overview]
constexpr float BATT_R_BOTTOM_OHM = 10000.0f;  // pin -> GND
// Correction so the reading matches a multimeter (resistor tolerance, ADC
// error). Measure with bench_system: type the multimeter value + v.
constexpr float BATT_CAL_GAIN     = 0.9233f;   // [MEASURED 2026-12-29: multimeter 12.39 V vs 13.41 V read]
constexpr float BATT_FILTER_TAU_S = 1.0f;      // smoothing of the shown voltage
constexpr float BATT_PRESENT_MIN_V = 6.0f;     // below: "no battery" (USB only)
constexpr uint8_t BATT_ADC_SAMPLES = 16;       // averaged per reading
constexpr uint32_t BATT_PERIOD_MS = 100;       // 10 Hz (FIRMWARE_LOGIC.md)
// Resting voltage -> charge, typical 12 V lead-acid / AGM values
// (docs/hardware/bench_wiring.md 5.1). Display only: the low / critical
// thresholds and what the device does then are still [OPEN].
struct SocRow {
  float volts;
  float percent;
};
constexpr SocRow BATT_SOC_TABLE[] = {
    {11.8f, 0.0f}, {12.0f, 25.0f}, {12.2f, 50.0f}, {12.4f, 75.0f}, {12.7f, 100.0f},
};
constexpr uint8_t BATT_SOC_LEN = sizeof(BATT_SOC_TABLE) / sizeof(BATT_SOC_TABLE[0]);

// =========================================================================
// Main program v0.1 (simple version, simulated tension). Guide:
// docs/MAIN_PROGRAM.md. None of these values is validated: they are
// [ASSUMED] working values to try the logic on the bench, not safety
// thresholds.
// =========================================================================

// --- Servo positions ------------------------------------------------------
// [ASSUMED placeholders] Replace with the positions measured with
// bench_servos on the real mechanism. Both must lie inside the servo's
// config limits above.
constexpr uint16_t PAWL_US_ENGAGED = 1000;  // pawl down, ratchet locked
constexpr uint16_t PAWL_US_LIFTED  = 2000;  // pawl up, wheel free
constexpr uint16_t CAM_US_CLOSED   = 1000;  // cam pinching the rope
constexpr uint16_t CAM_US_OPEN     = 2000;  // cam fully open

// --- Motor ----------------------------------------------------------------
// Set to true if a positive duty makes the encoder count go DOWN, so that
// "+ duty" always means "pay out rope" and the count goes up. [verify]
constexpr bool MOTOR_INVERTED = false;

// --- Control loop ---------------------------------------------------------
constexpr uint32_t CONTROL_PERIOD_MS = 20;  // 50 Hz (servo pulse rate)

// --- CLIMB / FEED ---------------------------------------------------------
constexpr int32_t  FEED_TRIGGER_COUNTS = 46;   // ~1/20 output turn (~18 deg) [ASSUMED]
constexpr uint8_t  FEED_TURNS          = 5;    // output turns per feed [owner, 2026-12-21]
constexpr uint8_t  FEED_DUTY_PCT       = 30;   // [ASSUMED]
constexpr uint32_t FEED_TIMEOUT_MS     = 8000; // [ASSUMED]
constexpr uint32_t FEED_STALL_MS       = 500;  // [ASSUMED] same as the bench stall stop

// --- LOWER (cam PID on tension) --------------------------------------------
constexpr uint32_t LOWER_SETTLE_MS     = 300;   // servos close before the PID starts [ASSUMED]
constexpr float    CAM_LOWER_MAX_OPEN  = 0.25f; // max cam opening in LOWER, fraction of travel [ASSUMED]
constexpr float    LOWER_SETPOINT_N    = 300.0f; // target tension [ASSUMED, simulation]
// Initial PID gains (change them at run time from the console).
// Output u = 0..1 (fraction of CAM_LOWER_MAX_OPEN); error in N.
constexpr float LOWER_PID_KP = 0.003f;  // 1/N
constexpr float LOWER_PID_KI = 0.004f;  // 1/(N s)
constexpr float LOWER_PID_KD = 0.0f;    // s/N

// --- Simulated load cell (until the HX711 is installed) -------------------
constexpr float SIM_TAU_S        = 0.3f;   // tension lag
constexpr float SIM_CAM_RELEASE  = 3.0f;   // tension drop per unit cam opening (LOWER)
constexpr float SIM_NOISE_N      = 5.0f;   // measurement noise amplitude
constexpr float SIM_DRIFT_N      = 30.0f;  // max slow drift of the load
constexpr float SIM_LOAD_STEP_N  = 50.0f;  // up / down arrow
constexpr float SIM_LOAD_FINE_N  = 10.0f;  // left / right arrow

}  // namespace cfg
