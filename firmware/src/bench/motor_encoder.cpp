// Bench test: GM25-370 DC motor through the L298N + its hall encoder.
//
//   pio run -e bench_motor -t upload -t monitor
//
// Wiring (see docs/hardware/pinout.md):
//   L298N ENA -> GPIO 25 (remove the ENA jumper; 10 k pull-down to GND)
//   L298N IN1 -> GPIO 33, IN2 -> GPIO 32, L298N GND -> ESP32 GND
//   Encoder A -> GPIO 18, B -> GPIO 19, encoder VCC -> 3.3 V (NOT 5 V)
//   Motor supply 12 V battery through the fuse.
//
// Test with the motor free (no wheel, no rope). Every run stops on its own
// after the given time, and an empty line (Enter) stops it immediately.

#include <Arduino.h>
#include <Motor.h>
#include <MotorEncoder.h>
#include <stdlib.h>
#include <string.h>

#include "bench_common.h"
#include "config.h"
#include "pins.h"

static Motor motor(pins::MOTOR_ENA, pins::MOTOR_IN1, pins::MOTOR_IN2,
                   cfg::LEDC_CH_MOTOR, cfg::MOTOR_PWM_HZ, cfg::MOTOR_PWM_BITS);
static MotorEncoder encoder(pins::ENC_A, pins::ENC_B);
static LineReader reader;

static bool running = false;
static uint32_t runStopAt = 0;
static uint32_t printUntil = 0;  // keep printing a moment after stopping
static uint32_t lastPrint = 0;
static int32_t lastCount = 0;

static void printHelp() {
  Serial.printf(
      "Commands:\n"
      "  f <duty%%> [ms]   run forward  (duty 1..%u %%, default %lu ms, max %lu ms)\n"
      "  r <duty%%> [ms]   run reverse\n"
      "  s  or  Enter      stop (coast)\n"
      "  b                 brake (short motor terminals)\n"
      "  z                 zero the encoder count\n"
      "  i                 invert motor direction\n"
      "  e                 print encoder count once\n"
      "  ?                 help\n"
      "Calibrating counts/rev: `z`, turn the OUTPUT shaft one turn by hand\n"
      "(motor coasting), then `e`. Put the value in config.h.\n",
      cfg::BENCH_MOTOR_MAX_DUTY_PCT, (unsigned long)cfg::BENCH_MOTOR_DEFAULT_MS,
      (unsigned long)cfg::BENCH_MOTOR_MAX_MS);
}

static void printEncoder() {
  Serial.printf("count=%ld  errors=%lu\n", (long)encoder.count(),
                (unsigned long)encoder.errors());
}

static void stopMotor(bool brake) {
  if (brake) {
    motor.brake();
  } else {
    motor.coast();
  }
  if (running) printUntil = millis() + 500;
  running = false;
  Serial.println(brake ? F("BRAKE") : F("STOP (coast)"));
}

static void startRun(int dirSign, long dutyPct, long ms) {
  if (dutyPct < 1 || dutyPct > cfg::BENCH_MOTOR_MAX_DUTY_PCT) {
    Serial.printf("Duty must be 1..%u %%.\n", cfg::BENCH_MOTOR_MAX_DUTY_PCT);
    return;
  }
  if (ms <= 0) ms = cfg::BENCH_MOTOR_DEFAULT_MS;
  if (ms > (long)cfg::BENCH_MOTOR_MAX_MS) ms = cfg::BENCH_MOTOR_MAX_MS;
  motor.drive(dirSign * dutyPct / 100.0f);
  running = true;
  runStopAt = millis() + ms;
  lastPrint = millis();
  lastCount = encoder.count();
  Serial.printf("RUN %s %ld %% for %ld ms\n", dirSign > 0 ? "forward" : "reverse",
                dutyPct, ms);
  Serial.println(F("t_ms\tduty\tcount\tcounts/s\tout_rpm"));
}

static void handle(const char* line) {
  while (*line == ' ') ++line;
  if (*line == '\0' || !strcmp(line, "s")) {
    stopMotor(false);
    return;
  }
  const char cmd = line[0];
  char* p = nullptr;
  const long a = strtol(line + 1, &p, 10);
  const long b = strtol(p, nullptr, 10);
  switch (cmd) {
    case 'f': startRun(+1, a, b); break;
    case 'r': startRun(-1, a, b); break;
    case 'b': stopMotor(true); break;
    case 'z': encoder.reset(); lastCount = 0; printEncoder(); break;
    case 'e': printEncoder(); break;
    case 'i':
      motor.coast();
      running = false;
      motor.setInverted(!motor.inverted());
      Serial.printf("Direction inverted: %s\n", motor.inverted() ? "yes" : "no");
      break;
    case '?': printHelp(); break;
    default: Serial.println(F("Unknown command. Send ? for help."));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  motor.begin();  // coasting
  encoder.begin();
  Serial.println(F("\n=== Sentinel bench: motor + encoder ==="));
  printHelp();
}

void loop() {
  if (reader.poll()) handle(reader.line());

  const uint32_t now = millis();
  if (running && (int32_t)(now - runStopAt) >= 0) stopMotor(false);

  if ((running || (int32_t)(printUntil - now) > 0) && now - lastPrint >= 100) {
    const int32_t c = encoder.count();
    const float dt = (now - lastPrint) / 1000.0f;
    const float cps = (c - lastCount) / dt;
    Serial.printf("%lu\t%.2f\t%ld\t%.0f\t", (unsigned long)now, motor.duty(),
                  (long)c, cps);
    const float countsPerRev = static_cast<float>(cfg::ENC_COUNTS_PER_OUTPUT_REV);
    if (countsPerRev > 0.0f) {
      Serial.printf("%.1f\n", cps * 60.0f / countsPerRev);
    } else {
      Serial.println(F("n/a"));
    }
    lastPrint = now;
    lastCount = c;
  }
  delay(1);
}
