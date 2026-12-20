// Bench test: GM25-370 DC motor through the SparkFun TB6612FNG (channel A)
// + its hall encoder. One screen, single-key control (no Enter needed).
//
//   pio run -e bench_motor -t upload -t monitor
//
// Wiring (full guide: docs/bench/motor_tester.md, docs/hardware/bench_wiring.md):
//   TB6612 PWMA -> GPIO 25, AIN1 -> GPIO 33, AIN2 -> GPIO 32
//   TB6612 STBY -> GPIO 23 (10 k pull-down to GND)
//   TB6612 VCC -> ESP32 3.3 V, GND -> common GND, VM -> 12 V (fused)
//   TB6612 A01 / A02 -> motor terminals
//   Encoder A -> GPIO 18, B -> GPIO 19, encoder VCC -> 3.3 V (NOT 5 V)
//
// Bench protections (bench only, not device thresholds, config.h):
//   - duty limited to BENCH_MOTOR_MAX_DUTY_PCT,
//   - every run stops on its own after BENCH_MOTOR_MAX_MS,
//   - a run stops if the encoder sees no motion for BENCH_MOTOR_STALL_MS
//     while the duty is >= BENCH_MOTOR_STALL_MIN_DUTY_PCT (stalled motor or
//     encoder not connected; the TB6612 has no current sensing).
// Test with the motor free (no wheel, no rope). The motor starts stopped.

#include <Arduino.h>
#include <Motor.h>
#include <MotorEncoder.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "config.h"
#include "pins.h"

namespace {

// ---------------------------------------------------------------- settings
constexpr int MAX_DUTY = cfg::BENCH_MOTOR_MAX_DUTY_PCT;  // %
constexpr uint8_t STEPS[] = {1, 5, 10};
constexpr uint8_t STEP_COUNT = sizeof(STEPS) / sizeof(STEPS[0]);
constexpr uint8_t STEP_DEFAULT = 1;      // 5 %
constexpr uint32_t SPEED_WINDOW_MS = 100;  // encoder speed measured over this
constexpr uint32_t REDRAW_MIN_MS = 100;
constexpr uint8_t BAR_HALF = 20;  // bar characters per direction

Motor motor(pins::MOTOR_PWM, pins::MOTOR_IN1, pins::MOTOR_IN2, pins::MOTOR_STBY,
            cfg::LEDC_CH_MOTOR, cfg::MOTOR_PWM_HZ, cfg::MOTOR_PWM_BITS);
MotorEncoder encoder(pins::ENC_A, pins::ENC_B);

enum class State { Stopped, Running, Brake };
State state = State::Stopped;

int dutySet = 0;  // %, signed: + = forward. Applied while running.
uint8_t stepIdx = STEP_DEFAULT;
uint32_t runStartMs = 0;
uint32_t runLimitMs = cfg::BENCH_MOTOR_MAX_MS;  // this run's length
int32_t runStartCount = 0;
int32_t lastRunCounts = 0;  // counts of the last finished run
uint32_t lastRunMs = 0;

// Encoder speed.
int32_t speedLastCount = 0;
uint32_t speedLastMs = 0;
float countsPerSec = 0.0f;
float peakCountsPerSec = 0.0f;  // |max| during the current / last run
uint32_t lastMotionMs = 0;      // last time the encoder moved

char message[100] = "Set a duty with <- / ->, then SPACE to run.";
uint8_t escState = 0;  // arrow keys: ESC [ A..D
bool dirty = true;
bool fullRedraw = true;
uint32_t lastDrawMs = 0;

// ---------------------------------------------------------------- helpers
void setMessage(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void setMessage(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(message, sizeof(message), fmt, ap);
  va_end(ap);
  dirty = true;
}

void finishRun() {
  if (state == State::Running) {
    lastRunCounts = encoder.count() - runStartCount;
    lastRunMs = millis() - runStartMs;
  }
}

void coast() {
  finishRun();
  motor.coast();
  state = State::Stopped;
  dirty = true;
}

void brake() {
  finishRun();
  motor.brake();
  state = State::Brake;
  dirty = true;
}

void startRun(uint32_t limitMs) {
  if (dutySet == 0) {
    setMessage("Duty is 0 %%: set one with <- (reverse) or -> (forward) first.");
    return;
  }
  runLimitMs = limitMs;
  runStartMs = millis();
  runStartCount = encoder.count();
  lastMotionMs = runStartMs;
  peakCountsPerSec = 0.0f;
  motor.drive(dutySet / 100.0f);
  state = State::Running;
  setMessage("Running %s at %d %% (stops by itself after %.1f s).",
             dutySet > 0 ? "forward" : "reverse", abs(dutySet),
             runLimitMs / 1000.0f);
}

// Arrows: change the signed duty. Crossing zero stops at 0 first, so the
// direction never flips in a single key press.
void changeDuty(int delta) {
  int next = dutySet + delta;
  if ((dutySet > 0 && next < 0) || (dutySet < 0 && next > 0)) next = 0;
  if (next > MAX_DUTY) next = MAX_DUTY;
  if (next < -MAX_DUTY) next = -MAX_DUTY;
  if (next == dutySet && abs(next) == MAX_DUTY) {
    setMessage("Bench duty limit is %d %% (config.h BENCH_MOTOR_MAX_DUTY_PCT).",
               MAX_DUTY);
    return;
  }
  dutySet = next;
  if (state == State::Running) {
    if (dutySet == 0) {
      coast();
      setMessage("Duty 0 %%: motor stopped (coast).");
      return;
    }
    motor.drive(dutySet / 100.0f);
  }
  message[0] = '\0';
  dirty = true;
}

void updateSpeed() {
  const uint32_t now = millis();
  if (now - speedLastMs < SPEED_WINDOW_MS) return;
  const int32_t c = encoder.count();
  countsPerSec = (c - speedLastCount) * 1000.0f / (now - speedLastMs);
  if (c != speedLastCount) lastMotionMs = now;
  speedLastCount = c;
  speedLastMs = now;
  if (state == State::Running && fabsf(countsPerSec) > peakCountsPerSec) {
    peakCountsPerSec = fabsf(countsPerSec);
  }
  dirty = true;
}

void safetyTick() {
  if (state != State::Running) return;
  const uint32_t now = millis();
  if (now - runStartMs >= runLimitMs) {
    coast();
    setMessage("Run finished (%.1f s). Motor coasting.", runLimitMs / 1000.0f);
    return;
  }
  if (abs(dutySet) >= cfg::BENCH_MOTOR_STALL_MIN_DUTY_PCT &&
      now - lastMotionMs >= cfg::BENCH_MOTOR_STALL_MS) {
    coast();
    setMessage("STOPPED: no encoder counts for %lu ms at %d %%. Stalled, or "
               "encoder not wired?",
               (unsigned long)cfg::BENCH_MOTOR_STALL_MS, abs(dutySet));
  }
}

float outputRpm(float cps) {
  if (cfg::ENC_COUNTS_PER_OUTPUT_REV == 0) return NAN;
  return cps * 60.0f / static_cast<float>(cfg::ENC_COUNTS_PER_OUTPUT_REV);
}

// ---------------------------------------------------------------- keys
void handleKey(char k) {
  // Arrow keys arrive as ESC [ A..D.
  if (escState == 1) {
    escState = (k == '[') ? 2 : 0;
    if (escState == 2) return;
  } else if (escState == 2) {
    escState = 0;
    switch (k) {
      case 'C': k = 'd'; break;  // right
      case 'D': k = 'a'; break;  // left
      case 'A': k = 'w'; break;  // up
      case 'B': k = 's'; break;  // down
      default: return;
    }
  }
  if (k == 27) {
    escState = 1;
    return;
  }

  switch (k) {
    case 'd': case 'D': case '+': changeDuty(STEPS[stepIdx]); break;
    case 'a': case 'A': case '-': changeDuty(-int(STEPS[stepIdx])); break;
    case 'w': case 'W':
      if (stepIdx + 1 < STEP_COUNT) ++stepIdx;
      setMessage("Step: %u %%.", STEPS[stepIdx]);
      break;
    case 's': case 'S':
      if (stepIdx > 0) --stepIdx;
      setMessage("Step: %u %%.", STEPS[stepIdx]);
      break;
    case ' ':
      if (state == State::Running) {
        coast();
        setMessage("Stopped (coast).");
      } else {
        startRun(cfg::BENCH_MOTOR_MAX_MS);
      }
      break;
    case 'g': case 'G':
      if (state == State::Running) coast();
      startRun(cfg::BENCH_MOTOR_DEFAULT_MS);
      break;
    case '\r': case '\n': case 'x': case 'X': case 'c': case 'C':
      coast();
      setMessage("Stopped (coast): driver in standby, motor turns freely.");
      break;
    case 'b': case 'B':
      brake();
      setMessage("BRAKE: motor terminals shorted. SPACE runs, x releases.");
      break;
    case '0':
      dutySet = 0;
      if (state == State::Running) coast();
      setMessage("Duty set to 0 %%.");
      break;
    case 'z': case 'Z':
      encoder.reset();
      speedLastCount = 0;
      runStartCount = 0;
      setMessage("Encoder count set to 0.");
      break;
    case 'i': case 'I':
      coast();
      motor.setInverted(!motor.inverted());
      setMessage("Motor direction inverted: %s.", motor.inverted() ? "yes" : "no");
      break;
    case 'r': case 'R': fullRedraw = true; dirty = true; break;
    default: break;
  }
}

// ---------------------------------------------------------------- screen
constexpr uint8_t PANEL_ROW = 13;

void drawStatic() {
  Serial.print(F("\x1b[2J\x1b[H"));
  Serial.print(F(
      " SENTINEL - motor tester   GM25-370 + SparkFun TB6612FNG (channel A)   encoder GPIO 18 / 19\r\n"
      " --------------------------------------------------------------------------------------------\r\n"
      "  <-  ->      duty towards REVERSE / FORWARD (also a d)     SPACE   run / stop\r\n"
      "  up  down    bigger / smaller step: 1, 5, 10 %  (w s)      g       timed run (2 s)\r\n"
      "  0           duty to 0 %                                   x Enter stop (coast)\r\n"
      "  z           zero the encoder count                        b       BRAKE (short)\r\n"
      "  i           invert the motor direction                    r       redraw\r\n"
      "\r\n"
      "  Counts per output revolution: z, turn the OUTPUT shaft exactly 1 turn by hand\r\n"
      "  (motor stopped), read 'count'. Put it in config.h ENC_COUNTS_PER_OUTPUT_REV.\r\n"
      " --------------------------------------------------------------------------------------------\r\n"));
}

void line(uint8_t row, const char* text) {
  Serial.printf("\x1b[%u;1H%s\x1b[K", row, text);
}

// REV [====|    ] FWD : centre = 0, '=' fills towards the set duty,
// '#' when running, 'o' when stopped.
void dutyBar(char* out) {
  const uint8_t width = 2 * BAR_HALF + 1;
  for (uint8_t i = 0; i < width; ++i) out[i] = ' ';
  out[BAR_HALF] = '|';
  const int cells = (abs(dutySet) * BAR_HALF + MAX_DUTY / 2) / MAX_DUTY;
  for (int i = 1; i <= cells; ++i) {
    out[BAR_HALF + (dutySet > 0 ? i : -i)] =
        (i == cells) ? (state == State::Running ? '#' : 'o') : '=';
  }
  out[width] = '\0';
}

void fmtRpm(float cps, char* out, size_t n) {
  const float rpm = outputRpm(cps);
  if (isnan(rpm)) {
    snprintf(out, n, "?  (counts/rev not set)");
  } else {
    snprintf(out, n, "%6.1f rpm", rpm);
  }
}

void drawPanel() {
  char buf[160], bar[2 * BAR_HALF + 2], rpm[32];
  uint8_t row = PANEL_ROW;
  const uint32_t now = millis();

  const char* st = state == State::Running ? "\x1b[7m RUNNING \x1b[0m"
                   : state == State::Brake ? "\x1b[7m  BRAKE  \x1b[0m"
                                           : " stopped ";
  if (state == State::Running) {
    snprintf(buf, sizeof(buf), " State: %s   duty %+4d %%   time %4.1f / %4.1f s",
             st, dutySet, (now - runStartMs) / 1000.0f, runLimitMs / 1000.0f);
  } else {
    snprintf(buf, sizeof(buf), " State: %s   duty %+4d %% (set, not applied)",
             st, dutySet);
  }
  line(row++, buf);

  dutyBar(bar);
  snprintf(buf, sizeof(buf), "   REV -%d %% [%s] +%d %% FWD      step %u %%   inverted: %s",
           MAX_DUTY, bar, MAX_DUTY, STEPS[stepIdx], motor.inverted() ? "yes" : "no");
  line(row++, buf);
  line(row++, "");

  fmtRpm(countsPerSec, rpm, sizeof(rpm));
  snprintf(buf, sizeof(buf), " Encoder: count %9ld    speed %8.0f counts/s    output %s",
           (long)encoder.count(), countsPerSec, rpm);
  line(row++, buf);
  fmtRpm(peakCountsPerSec, rpm, sizeof(rpm));
  snprintf(buf, sizeof(buf), "          peak  %8.0f counts/s (%s)    errors %lu",
           peakCountsPerSec, rpm, (unsigned long)encoder.errors());
  line(row++, buf);
  if (lastRunMs > 0) {
    snprintf(buf, sizeof(buf), "          last run: %ld counts in %.2f s",
             (long)lastRunCounts, lastRunMs / 1000.0f);
  } else {
    snprintf(buf, sizeof(buf), "          last run: -");
  }
  line(row++, buf);
  line(row++, "");

  snprintf(buf, sizeof(buf), " > %s", message);
  line(row++, buf);
  snprintf(buf, sizeof(buf),
           "   (bench limits: duty <= %d %%, run <= %.0f s, stop if no encoder "
           "motion for %lu ms at >= %d %%)",
           MAX_DUTY, cfg::BENCH_MOTOR_MAX_MS / 1000.0f,
           (unsigned long)cfg::BENCH_MOTOR_STALL_MS,
           cfg::BENCH_MOTOR_STALL_MIN_DUTY_PCT);
  line(row++, buf);

  Serial.printf("\x1b[%u;1H", row + 1);
}

void redraw() {
  if (fullRedraw) {
    drawStatic();
    fullRedraw = false;
  }
  drawPanel();
  dirty = false;
  lastDrawMs = millis();
}

}  // namespace

void setup() {
  motor.begin();  // standby, coasting
  encoder.begin();
  Serial.begin(115200);
  delay(300);
  while (Serial.available() > 0) Serial.read();
  speedLastMs = millis();
  fullRedraw = true;
  redraw();
}

void loop() {
  while (Serial.available() > 0) handleKey(static_cast<char>(Serial.read()));
  updateSpeed();
  safetyTick();
  if (dirty && millis() - lastDrawMs >= REDRAW_MIN_MS) redraw();
  delay(1);
}
