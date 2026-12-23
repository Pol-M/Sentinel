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
// Speed: the encoder sits on the MOTOR shaft (before the gearbox).
//   output rpm = counts/s * 60 / counts per OUTPUT turn  (config.h, key k)
//   motor  rpm = counts/s * 60 / counts per MOTOR turn   (config.h, key m / e)
//   gear ratio = counts per output turn / counts per motor turn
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

#include <AnsiScreen.h>
#include "config.h"
#include "pins.h"

namespace {

// ---------------------------------------------------------------- settings
constexpr int MAX_DUTY = cfg::BENCH_MOTOR_MAX_DUTY_PCT;  // %
constexpr uint8_t STEPS[] = {1, 5, 10};
constexpr uint8_t STEP_COUNT = sizeof(STEPS) / sizeof(STEPS[0]);
constexpr uint8_t STEP_DEFAULT = 1;        // 5 %
constexpr uint32_t SPEED_WINDOW_MS = 100;  // encoder speed sampled every 100 ms
constexpr uint8_t AVG_N = 10;              // 10 samples = 1 s average
constexpr uint32_t REDRAW_PERIOD_MS = 250; // periodic screen update (speeds)
constexpr uint32_t REDRAW_KEY_MS = 40;     // after a key press
constexpr uint32_t REFRESH_ALL_MS = 3000;  // re-send all rows (repairs the terminal)
constexpr uint8_t BAR_HALF = 20;           // bar characters per direction

Motor motor(pins::MOTOR_PWM, pins::MOTOR_IN1, pins::MOTOR_IN2, pins::MOTOR_STBY,
            cfg::LEDC_CH_MOTOR, cfg::MOTOR_PWM_HZ, cfg::MOTOR_PWM_BITS);
MotorEncoder encoder(pins::ENC_A, pins::ENC_B);
ansi::Screen screen;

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
float countsPerSec = 0.0f;      // over the last 100 ms
float avgCountsPerSec = 0.0f;   // over the last ~1 s
float peakCountsPerSec = 0.0f;  // |max| during the current / last run
uint32_t lastMotionMs = 0;      // last time the encoder moved
int32_t avgCount[AVG_N];
uint32_t avgMs[AVG_N];
uint8_t avgIdx = 0;
bool avgFull = false;

// Encoder calibration. Values typed / measured here are lost on reset:
// the panel shows the config.h lines to copy.
enum class Src { None, Config, Turns, Ppr };
struct Cal {
  float counts;  // counts per turn (0 = unknown)
  Src src;
  int n;         // turns used, or PPR typed
};
Cal outCal = {float(cfg::ENC_COUNTS_PER_OUTPUT_REV),
              cfg::ENC_COUNTS_PER_OUTPUT_REV ? Src::Config : Src::None, 0};
Cal motCal = {float(cfg::ENC_COUNTS_PER_MOTOR_REV),
              cfg::ENC_COUNTS_PER_MOTOR_REV ? Src::Config : Src::None, 0};

char numBuf[5] = "";  // number typed before k / m / e
uint8_t numLen = 0;

char message[110] = "Set a duty with <- / ->, then SPACE to run.";
uint8_t escState = 0;  // arrow keys: ESC [ A..D
bool dirty = true;     // something to show (periodic)
bool keyDirty = false; // a key changed something (show quickly)
bool fullRedraw = true;
uint32_t lastDrawMs = 0;
uint32_t lastRefreshMs = 0;

// ---------------------------------------------------------------- helpers
void setMessage(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void setMessage(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(message, sizeof(message), fmt, ap);
  va_end(ap);
  keyDirty = true;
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
  keyDirty = true;
}

void brake() {
  finishRun();
  motor.brake();
  state = State::Brake;
  keyDirty = true;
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
  keyDirty = true;
}

void resetSpeedAverage() {
  avgIdx = 0;
  avgFull = false;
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
  // 1 s average: compare with the oldest sample in the ring.
  const uint8_t oldest = avgFull ? avgIdx : 0;
  if (avgFull || avgIdx > 0) {
    avgCountsPerSec = (c - avgCount[oldest]) * 1000.0f / (now - avgMs[oldest]);
  }
  avgCount[avgIdx] = c;
  avgMs[avgIdx] = now;
  avgIdx = (avgIdx + 1) % AVG_N;
  if (avgIdx == 0) avgFull = true;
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

float rpm(float cps, const Cal& cal) {
  if (cal.counts <= 0.0f) return NAN;
  return cps * 60.0f / cal.counts;
}

bool ratioKnown() { return outCal.counts > 0.0f && motCal.counts > 0.0f; }
float gearRatio() { return outCal.counts / motCal.counts; }

void clearNumber() {
  numLen = 0;
  numBuf[0] = '\0';
  keyDirty = true;
}

int takeNumber(int dflt) {
  const int v = numLen ? atoi(numBuf) : dflt;
  clearNumber();
  return v;
}

// k (output shaft) / m (motor shaft): counts per turn = |count| / N turns,
// after z and N hand turns of that shaft.
void calibrateTurns(Cal& cal, const char* shaft) {
  const int turns = takeNumber(1);
  if (state == State::Running) {
    setMessage("Stop the motor first (x), then turn the %s shaft by hand.", shaft);
    return;
  }
  if (turns < 1) {
    setMessage("Number of turns must be at least 1.");
    return;
  }
  const long c = labs(encoder.count());
  if (c < 4) {
    setMessage("Count is %ld: press z, turn the %s shaft %d turn(s) by hand, "
               "type %d, then the key again.", c, shaft, turns, turns);
    return;
  }
  cal = {float(c) / turns, Src::Turns, turns};
  setMessage("Counts per %s turn = %.1f (%ld counts / %d turn%s).", shaft,
             cal.counts, c, turns, turns == 1 ? "" : "s");
}

// e: encoder PPR from the label / datasheet (pulses per motor turn on one
// channel). x4 decoding -> counts per motor turn = 4 * PPR.
void setPpr() {
  const int ppr = takeNumber(0);
  if (ppr < 1) {
    setMessage("Type the encoder PPR first (pulses per motor turn), then e. "
               "Example: 11 e.");
    return;
  }
  motCal = {4.0f * ppr, Src::Ppr, ppr};
  setMessage("Encoder %d PPR -> %d counts per motor turn (x4 decoding).", ppr,
             4 * ppr);
}

// ---------------------------------------------------------------- keys
void handleKey(char k) {
  keyDirty = true;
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
    if (numLen) clearNumber();
    return;
  }

  // Number for k / m / e ('0' alone = duty to 0).
  if (k >= '0' && k <= '9' && !(k == '0' && numLen == 0)) {
    if (numLen < sizeof(numBuf) - 1) {
      numBuf[numLen++] = k;
      numBuf[numLen] = '\0';
    }
    return;
  }
  if (k == '\b' || k == 127) {
    if (numLen) numBuf[--numLen] = '\0';
    return;
  }
  switch (k) {
    case 'k': case 'K': calibrateTurns(outCal, "OUTPUT"); return;
    case 'm': case 'M': calibrateTurns(motCal, "MOTOR"); return;
    case 'e': case 'E': setPpr(); return;
    default: break;
  }
  if (numLen) clearNumber();  // any other key cancels the typed number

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
      resetSpeedAverage();
      setMessage("Encoder count set to 0.");
      break;
    case 'i': case 'I':
      coast();
      motor.setInverted(!motor.inverted());
      setMessage("Motor direction inverted: %s.", motor.inverted() ? "yes" : "no");
      break;
    case 'r': case 'R': fullRedraw = true; break;
    default: break;
  }
}

// ---------------------------------------------------------------- screen
constexpr uint8_t PANEL_ROW = 16;

void drawStatic() {
  screen.clear();
  Serial.print(F(
      " SENTINEL - motor tester   GM25-370 + SparkFun TB6612FNG (channel A)   encoder GPIO 18 / 19\r\n"
      " --------------------------------------------------------------------------------------------\r\n"
      "  <-  ->      duty towards REVERSE / FORWARD (also a d)     SPACE   run / stop\r\n"
      "  up  down    bigger / smaller step: 1, 5, 10 %  (w s)      g       timed run (2 s)\r\n"
      "  0           duty to 0 %                                   x Enter stop (coast)\r\n"
      "  z           zero the encoder count                        b       BRAKE (short)\r\n"
      "  i           invert the motor direction                    r       redraw\r\n"
      "\r\n"
      "  Calibration (motor stopped, z first, then turn the shaft N turns by hand):\r\n"
      "  N k         counts per OUTPUT shaft turn        (k alone = 1 turn)\r\n"
      "  N m         counts per MOTOR shaft turn: turn the encoder magnet disc at the back\r\n"
      "  N e         or type the encoder PPR from its label (pulses per motor turn), e.g. 11 e\r\n"
      "  The encoder is on the MOTOR shaft: gear ratio = counts per output turn / per motor turn.\r\n"
      " --------------------------------------------------------------------------------------------\r\n"));
}

void line(uint8_t row, const char* text) { screen.line(row, text); }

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

void fmtRpm(float cps, const Cal& cal, char* out, size_t n) {
  const float r = rpm(cps, cal);
  if (isnan(r)) {
    snprintf(out, n, "      ?  ");
  } else {
    snprintf(out, n, "%7.1f  ", r);
  }
}

void speedRow(uint8_t row, const char* label, float cps) {
  char buf[160], outR[24], motR[24];
  fmtRpm(cps, outCal, outR, sizeof(outR));
  fmtRpm(cps, motCal, motR, sizeof(motR));
  snprintf(buf, sizeof(buf), "   %-8s %9.0f      %s    %s", label, cps, outR, motR);
  line(row, buf);
}

void calRow(uint8_t row, const char* name, const Cal& cal) {
  char buf[160];
  switch (cal.src) {
    case Src::None:
      snprintf(buf, sizeof(buf), " Counts per %s turn:  not set", name);
      break;
    case Src::Config:
      snprintf(buf, sizeof(buf), " Counts per %s turn: %7.1f  (config.h)", name,
               cal.counts);
      break;
    case Src::Turns:
      snprintf(buf, sizeof(buf), " Counts per %s turn: %7.1f  (measured now, %d turn%s)",
               name, cal.counts, cal.n, cal.n == 1 ? "" : "s");
      break;
    case Src::Ppr:
      snprintf(buf, sizeof(buf), " Counts per %s turn: %7.1f  (typed: %d PPR x 4)",
               name, cal.counts, cal.n);
      break;
  }
  line(row, buf);
}

void drawPanel() {
  char buf[160], bar[2 * BAR_HALF + 2];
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

  // Encoder position.
  const int32_t count = encoder.count();
  int n = snprintf(buf, sizeof(buf), " Encoder count %9ld", (long)count);
  if (outCal.counts > 0.0f) {
    n += snprintf(buf + n, sizeof(buf) - n, "   = %9.2f output turns", count / outCal.counts);
  }
  if (motCal.counts > 0.0f) {
    n += snprintf(buf + n, sizeof(buf) - n, "   = %9.1f motor turns", count / motCal.counts);
  }
  snprintf(buf + n, sizeof(buf) - n, "     errors %lu", (unsigned long)encoder.errors());
  line(row++, buf);
  line(row++, "");

  // Speeds.
  line(row++, " Speed               counts/s     OUTPUT rpm    MOTOR rpm");
  speedRow(row++, "now", countsPerSec);
  speedRow(row++, "1 s avg", avgCountsPerSec);
  speedRow(row++, "peak", peakCountsPerSec);
  if (lastRunMs > 0) {
    const float cps = lastRunCounts * 1000.0f / lastRunMs;
    char tmp[40];
    snprintf(tmp, sizeof(tmp), "last run (%.2f s, %ld counts)", lastRunMs / 1000.0f,
             (long)lastRunCounts);
    speedRow(row++, "run avg", cps);
    snprintf(buf, sizeof(buf), "            %s", tmp);
    line(row++, buf);
  } else {
    line(row++, "   run avg  -");
    line(row++, "");
  }
  line(row++, "");

  // Calibration and gear ratio.
  calRow(row++, "OUTPUT", outCal);
  calRow(row++, "MOTOR ", motCal);
  if (ratioKnown()) {
    snprintf(buf, sizeof(buf),
             " Gear ratio: 1 : %.2f   (%.1f motor turns per output turn; encoder %.2f PPR)",
             gearRatio(), gearRatio(), motCal.counts / 4.0f);
  } else {
    snprintf(buf, sizeof(buf),
             " Gear ratio: ?   set counts per MOTOR turn (N m, or PPR e)");
  }
  line(row++, buf);
  snprintf(buf, sizeof(buf), " Typed number: %s", numLen ? numBuf : "-");
  line(row++, buf);
  line(row++, "");

  // config.h lines for values measured / typed here.
  if (outCal.src == Src::Turns || motCal.src == Src::Turns || motCal.src == Src::Ppr) {
    line(row++, " Copy into config.h:");
    snprintf(buf, sizeof(buf), "   constexpr uint32_t ENC_COUNTS_PER_OUTPUT_REV = %lu;",
             (unsigned long)lroundf(outCal.counts));
    line(row++, buf);
    snprintf(buf, sizeof(buf), "   constexpr uint32_t ENC_COUNTS_PER_MOTOR_REV  = %lu;",
             (unsigned long)lroundf(motCal.counts));
    line(row++, buf);
  } else {
    line(row++, "");
    line(row++, "");
    line(row++, "");
  }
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

  screen.park(row + 1);
}

void redraw() {
  if (fullRedraw) {
    drawStatic();
    fullRedraw = false;
  }
  drawPanel();
  dirty = false;
  keyDirty = false;
  lastDrawMs = millis();
}

}  // namespace

void setup() {
  motor.begin();  // standby, coasting
  encoder.begin();
  ansi::beginSerial(115200);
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
  const uint32_t now = millis();
  if (now - lastRefreshMs >= REFRESH_ALL_MS) {
    lastRefreshMs = now;
    screen.invalidate();
    dirty = true;
  }
  if (fullRedraw || (keyDirty && now - lastDrawMs >= REDRAW_KEY_MS) ||
      (dirty && now - lastDrawMs >= REDRAW_PERIOD_MS)) {
    redraw();
  }
  delay(1);
}
