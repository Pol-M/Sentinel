// Bench test: everything at once - both servos AND the motor moving at the
// same time, with the battery voltage on screen. Answers "can the power
// supply run all actuators together?": watch the battery sag, the encoder,
// and whether the ESP32 resets (brown-out) when the servos jump while the
// motor runs.
//
//   pio run -e bench_system -t upload -t monitor
//
// Guide: docs/bench/system_tester.md. Wiring: docs/hardware/bench_wiring.md
// section 4 (everything on 12 V) + section 6 (battery divider on GPIO 35).
//
// Uses the main program's Hardware layer (src/app/Hardware): the servos only
// move between the positions in config.h (PAWL_US_*, CAM_US_*), exactly as
// in the main program.
//
// Bench protections (bench only, config.h): motor duty <= 60 %, every run
// stops after 10 s, a run stops if the encoder sees no motion for 500 ms at
// >= 20 % duty. Test with the motor free (no wheel, no rope) and the servo
// horns free or on the mechanism without rope.

#include <Arduino.h>
#include <esp_system.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include <AnsiScreen.h>
#include "app/Hardware.h"
#include "config.h"

namespace {

// ---------------------------------------------------------------- settings
constexpr int MAX_DUTY = cfg::BENCH_MOTOR_MAX_DUTY_PCT;  // %
constexpr int DUTY_STEP = 5;                             // % per arrow key
constexpr uint32_t CYCLE_MIN_MS = 200;                   // servo jump period limits
constexpr uint32_t CYCLE_MAX_MS = 3000;
constexpr uint32_t CYCLE_STEP_MS = 100;
constexpr uint32_t CYCLE_DEFAULT_MS = 600;
constexpr uint32_t BATT_TEST_PERIOD_MS = 20;  // battery sampled at 50 Hz here (see sag)
constexpr uint32_t SPEED_WINDOW_MS = 100;
constexpr uint32_t REDRAW_PERIOD_MS = 250;
constexpr uint32_t REDRAW_KEY_MS = 40;
constexpr uint32_t REFRESH_ALL_MS = 3000;
constexpr uint8_t PANEL_ROW = 13;

// Survives a brown-out / watchdog / software reset (not a power-on).
RTC_NOINIT_ATTR uint32_t rtcMagic;
RTC_NOINIT_ATTR uint32_t rtcResets;
RTC_NOINIT_ATTR uint32_t rtcBrownouts;
constexpr uint32_t MAGIC = 0x53454E54;  // "SENT"

Hardware hw;
ansi::Screen screen;

// Requested actuator state (fractions, as the main program uses them).
float camOpen = 0.0f;   // 0 closed, 1 open
float pawlLift = 0.0f;  // 0 engaged, 1 lifted
float motorDuty = 0.0f; // applied duty (-1..1)

int dutySet = 0;        // %, signed, used when the motor runs
bool running = false;   // motor running
bool stress = false;    // the current run is a stress run (servos cycling too)
uint32_t runStartMs = 0;
uint32_t lastMotionMs = 0;
int32_t lastMotionCount = 0;

bool cycling = false;   // servos jump between their two positions
uint32_t cycleMs = CYCLE_DEFAULT_MS;
uint32_t lastJumpMs = 0;
uint32_t jumps = 0;

// Encoder speed.
int32_t speedLastCount = 0;
uint32_t speedLastMs = 0;
float countsPerSec = 0.0f;

// Battery around a run.
float vBefore = 0.0f;     // filtered voltage just before the last run
float runMinV = 0.0f;     // lowest raw reading during the last run
bool haveRun = false;
uint32_t lastBattMs = 0;

// Loop timing (a blocked loop shows up here).
uint32_t lastLoopUs = 0;
uint32_t maxLoopUs = 0;

esp_reset_reason_t bootReason;

char numBuf[8] = "";
uint8_t numLen = 0;
char message[120] = "Press q / w / j to move the servos, <- -> for a duty, SPACE to run, s for STRESS.";
uint8_t escState = 0;
bool keyDirty = true;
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

const char* reasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "power-on";
    case ESP_RST_EXT:      return "external pin";
    case ESP_RST_SW:       return "software (upload / restart)";
    case ESP_RST_PANIC:    return "CRASH (panic)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "watchdog";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_BROWNOUT: return "BROWN-OUT (supply voltage dropped!)";
    case ESP_RST_SDIO:     return "SDIO";
    default:               return "unknown";
  }
}

void apply() {
  logic::Outputs out = {pawlLift, camOpen, motorDuty};
  hw.apply(out);
}

void stopMotor(const char* why) {
  if (running) {
    runMinV = hw.battery().minVolts();
    haveRun = true;
    running = false;
    if (stress) cycling = false;
    stress = false;
    if (why) {
      setMessage("Stopped (%s). Battery %.2f V before -> lowest %.2f V during the run (sag %.2f V).",
                 why, vBefore, runMinV, vBefore - runMinV);
    }
  }
  motorDuty = 0.0f;
  apply();
  keyDirty = true;
}

void startRun(bool withServos) {
  if (dutySet == 0) {
    setMessage("Duty is 0 %%: set one with -> (forward) or <- (reverse) first.");
    return;
  }
  vBefore = hw.battery().volts();
  hw.battery().resetStats();
  runStartMs = millis();
  lastMotionMs = runStartMs;
  lastMotionCount = hw.encoderCount();
  maxLoopUs = 0;
  running = true;
  stress = withServos;
  if (withServos) {
    cycling = true;
    lastJumpMs = 0;  // first jump right away
  }
  motorDuty = dutySet / 100.0f;
  apply();
  setMessage("%s: motor %s %d %%%s. Stops by itself after %.0f s. x = stop.",
             withServos ? "STRESS run" : "Motor run", dutySet > 0 ? "forward" : "reverse",
             abs(dutySet), withServos ? " + both servos jumping" : "",
             cfg::BENCH_MOTOR_MAX_MS / 1000.0f);
}

void jumpBoth() {
  camOpen = camOpen > 0.5f ? 0.0f : 1.0f;
  pawlLift = pawlLift > 0.5f ? 0.0f : 1.0f;
  ++jumps;
  apply();
}

void setDuty(int d) {
  if (d > MAX_DUTY) d = MAX_DUTY;
  if (d < -MAX_DUTY) d = -MAX_DUTY;
  // Crossing zero stops at 0 first (no direct reversal).
  if ((dutySet > 0 && d < 0) || (dutySet < 0 && d > 0)) d = 0;
  dutySet = d;
  if (running) {
    if (dutySet == 0) {
      stopMotor("duty set to 0");
    } else {
      motorDuty = dutySet / 100.0f;
      apply();
    }
  }
  keyDirty = true;
}

void calibrateBattery() {
  const float meas = atof(numBuf);
  if (meas < 5.0f || meas > 16.0f) {
    setMessage("Type the multimeter voltage of the battery first, e.g. 12.48 v");
    return;
  }
  if (!hw.battery().present()) {
    setMessage("No battery reading on GPIO 35: check the divider before calibrating.");
    return;
  }
  const float g = hw.battery().gainFor(meas);
  hw.battery().setCalGain(g);
  setMessage("Calibrated: gain %.4f. Copy to config.h: constexpr float BATT_CAL_GAIN = %.4ff;", g, g);
}

// ---------------------------------------------------------------- keys
void handleKey(char k) {
  if (escState == 1) { escState = (k == '[') ? 2 : 0; return; }
  if (escState == 2) {
    escState = 0;
    if (k == 'C') setDuty(dutySet + DUTY_STEP);       // right
    else if (k == 'D') setDuty(dutySet - DUTY_STEP);  // left
    else if (k == 'A') setDuty(dutySet + DUTY_STEP);  // up
    else if (k == 'B') setDuty(dutySet - DUTY_STEP);  // down
    return;
  }
  if (k == 0x1b) {
    escState = 1;
    if (numLen) { numLen = 0; numBuf[0] = '\0'; keyDirty = true; }
    return;
  }

  // Digits and '.' build a number (used by v).
  if ((k >= '0' && k <= '9') || k == '.') {
    if (numLen < sizeof(numBuf) - 1) { numBuf[numLen++] = k; numBuf[numLen] = '\0'; }
    keyDirty = true;
    return;
  }
  if (k == 0x08 || k == 0x7f) {
    if (numLen) numBuf[--numLen] = '\0';
    keyDirty = true;
    return;
  }

  switch (k) {
    case 'q':
      camOpen = camOpen > 0.5f ? 0.0f : 1.0f;
      apply();
      setMessage("Cam -> %s", camOpen > 0.5f ? "OPEN" : "CLOSED");
      break;
    case 'w':
      pawlLift = pawlLift > 0.5f ? 0.0f : 1.0f;
      apply();
      setMessage("Pawl -> %s", pawlLift > 0.5f ? "LIFTED" : "ENGAGED");
      break;
    case 'j':
      jumpBoth();
      setMessage("Both servos jumped at the same time.");
      break;
    case 'c':
      cycling = !cycling;
      lastJumpMs = 0;
      if (!cycling && stress) stress = false;
      setMessage(cycling ? "Servos cycling: both jump every %lu ms. c = stop cycling."
                         : "Servos stopped cycling (period %lu ms).",
                 (unsigned long)cycleMs);
      break;
    case '[':
      if (cycleMs > CYCLE_MIN_MS) cycleMs -= CYCLE_STEP_MS;
      setMessage("Jump period %lu ms.", (unsigned long)cycleMs);
      break;
    case ']':
      if (cycleMs < CYCLE_MAX_MS) cycleMs += CYCLE_STEP_MS;
      setMessage("Jump period %lu ms.", (unsigned long)cycleMs);
      break;
    case ' ':
      if (running) stopMotor("SPACE");
      else startRun(false);
      break;
    case 's':
      if (running) stopMotor("s");
      else startRun(true);
      break;
    case 'x':
    case '\r':
    case '\n':
      cycling = false;
      stopMotor("x");
      setMessage("All stopped: motor off, servos hold their position.");
      break;
    case 'o':
      setDuty(0);
      break;
    case 'm':
      hw.battery().resetStats();
      maxLoopUs = 0;
      haveRun = false;
      setMessage("Min/max battery and loop time cleared.");
      break;
    case 'z':
      rtcResets = 0;
      rtcBrownouts = 0;
      setMessage("Reset counters cleared.");
      break;
    case 'v':
      calibrateBattery();
      numLen = 0;
      numBuf[0] = '\0';
      break;
    case 'r':
    case 0x0c:
      fullRedraw = true;
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------- screen
void drawStatic() {
  screen.clear();
  Serial.print(F(
      " SENTINEL - bench_system: servos + motor at the same time   guide: docs/bench/system_tester.md\r\n"
      " ------------------------------------------------------------------------------------------\r\n"
      "  q  cam open/close     w  pawl lift/engage     j  both jump now\r\n"
      "  c  servos cycle on/off (both jump every period)     [ ]  period -/+ 100 ms\r\n"
      "  <- ->  (or down/up)  motor duty -/+ 5 %     o  duty 0\r\n"
      "  SPACE  motor run/stop     s  STRESS: motor + servos cycling together (10 s)\r\n"
      "  x / Enter  stop all     m  clear min/max     z  clear reset counters     r  redraw\r\n"
      "  Battery calibration: type the multimeter voltage, then v   (e.g. 12.48 v)\r\n"
      " ------------------------------------------------------------------------------------------\r\n"));
}

void drawPanel() {
  char buf[180];
  uint8_t row = PANEL_ROW - 3;
  const uint32_t now = millis();
  const Battery& bat = hw.battery();

  snprintf(buf, sizeof(buf), " Last reset: %s    resets since power-on %lu, brown-outs %lu",
           reasonName(bootReason), (unsigned long)rtcResets, (unsigned long)rtcBrownouts);
  screen.line(row++, buf);
  screen.line(row++, "");
  row = PANEL_ROW;

  // Battery.
  if (bat.present()) {
    snprintf(buf, sizeof(buf), " BATTERY  %5.2f V   ~%3.0f %%    now %5.2f V   min %5.2f V   max %5.2f V   (gain %.4f)",
             bat.volts(), bat.percent(), bat.rawVolts(), bat.minVolts(), bat.maxVolts(),
             bat.calGain());
  } else {
    snprintf(buf, sizeof(buf), " BATTERY  no reading (%.2f V): divider on GPIO 35 not connected, or USB only",
             bat.volts());
  }
  screen.line(row++, buf);
  if (haveRun) {
    snprintf(buf, sizeof(buf), "   last run: %5.2f V before -> lowest %5.2f V  (sag %.2f V)",
             vBefore, runMinV, vBefore - runMinV);
  } else if (running) {
    snprintf(buf, sizeof(buf), "   this run: %5.2f V before -> lowest so far %5.2f V  (sag %.2f V)",
             vBefore, bat.minVolts(), vBefore - bat.minVolts());
  } else {
    snprintf(buf, sizeof(buf), "   %% = estimate from the RESTING voltage: it reads low while things move");
  }
  screen.line(row++, buf);
  screen.line(row++, "");

  // Servos.
  snprintf(buf, sizeof(buf), " Cam    %-7s (%4u us)      Pawl  %-8s (%4u us)",
           camOpen > 0.5f ? "OPEN" : "CLOSED", hw.camUs(), pawlLift > 0.5f ? "LIFTED" : "ENGAGED",
           hw.pawlUs());
  screen.line(row++, buf);
  snprintf(buf, sizeof(buf), "   cycling %-3s   period %4lu ms   jumps %lu",
           cycling ? "ON" : "off", (unsigned long)cycleMs, (unsigned long)jumps);
  screen.line(row++, buf);
  screen.line(row++, "");

  // Motor.
  const float rpm = cfg::ENC_COUNTS_PER_OUTPUT_REV
                        ? countsPerSec * 60.0f / cfg::ENC_COUNTS_PER_OUTPUT_REV
                        : 0.0f;
  if (running) {
    snprintf(buf, sizeof(buf), " Motor  %s %s %3d %%   %4.1f s left",
             stress ? "STRESS" : "RUN   ", dutySet > 0 ? "fwd" : "rev", abs(dutySet),
             (cfg::BENCH_MOTOR_MAX_MS - (now - runStartMs)) / 1000.0f);
  } else {
    snprintf(buf, sizeof(buf), " Motor  stopped     duty set %+4d %%", dutySet);
  }
  screen.line(row++, buf);
  snprintf(buf, sizeof(buf), "   encoder %9ld   output %7.1f rpm   errors %lu",
           (long)hw.encoderCount(), rpm, (unsigned long)hw.encoderErrors());
  screen.line(row++, buf);
  screen.line(row++, "");

  snprintf(buf, sizeof(buf), " Loop time max %lu us   (a large value = something blocked the program)",
           (unsigned long)maxLoopUs);
  screen.line(row++, buf);
  snprintf(buf, sizeof(buf), " Typed: %s", numLen ? numBuf : "-");
  screen.line(row++, buf);
  snprintf(buf, sizeof(buf), " > %s", message);
  screen.line(row++, buf);
  screen.park(row + 1);
}

}  // namespace

// ---------------------------------------------------------------- main
void setup() {
  bootReason = esp_reset_reason();
  if (bootReason == ESP_RST_POWERON || rtcMagic != MAGIC) {
    rtcMagic = MAGIC;
    rtcResets = 0;
    rtcBrownouts = 0;
  } else {
    ++rtcResets;
    if (bootReason == ESP_RST_BROWNOUT) ++rtcBrownouts;
  }

  hw.begin();  // motor off, pawl engaged, cam closed, battery read once
  apply();
  ansi::beginSerial(115200);
  delay(200);
  speedLastMs = lastBattMs = millis();
  speedLastCount = hw.encoderCount();
  if (bootReason == ESP_RST_BROWNOUT) {
    setMessage("The last reset was a BROWN-OUT: the 3.3/5 V supply dipped. See the guide.");
  }
  lastLoopUs = micros();
}

void loop() {
  const uint32_t nowUs = micros();
  const uint32_t loopUs = nowUs - lastLoopUs;
  lastLoopUs = nowUs;
  if (loopUs > maxLoopUs) maxLoopUs = loopUs;

  while (Serial.available()) handleKey(static_cast<char>(Serial.read()));

  const uint32_t now = millis();

  if (now - lastBattMs >= BATT_TEST_PERIOD_MS) {
    hw.updateBattery((now - lastBattMs) / 1000.0f);
    lastBattMs = now;
  }

  if (now - speedLastMs >= SPEED_WINDOW_MS) {
    const int32_t c = hw.encoderCount();
    countsPerSec = (c - speedLastCount) * 1000.0f / (now - speedLastMs);
    speedLastCount = c;
    speedLastMs = now;
  }

  if (cycling && (lastJumpMs == 0 || now - lastJumpMs >= cycleMs)) {
    jumpBoth();
    lastJumpMs = now;
  }

  if (running) {
    const int32_t c = hw.encoderCount();
    if (c != lastMotionCount) {
      lastMotionCount = c;
      lastMotionMs = now;
    }
    if (now - runStartMs >= cfg::BENCH_MOTOR_MAX_MS) {
      stopMotor("time limit");
    } else if (abs(dutySet) >= cfg::BENCH_MOTOR_STALL_MIN_DUTY_PCT &&
               now - lastMotionMs >= cfg::BENCH_MOTOR_STALL_MS) {
      stopMotor("NO ENCODER MOTION: stalled or encoder unplugged");
    }
  }

  if (fullRedraw) {
    drawStatic();
    fullRedraw = false;
    keyDirty = true;
    lastRefreshMs = now;
  }
  if (now - lastRefreshMs >= REFRESH_ALL_MS) {
    screen.invalidate();
    lastRefreshMs = now;
  }
  if ((keyDirty && now - lastDrawMs >= REDRAW_KEY_MS) || now - lastDrawMs >= REDRAW_PERIOD_MS) {
    drawPanel();
    keyDirty = false;
    lastDrawMs = now;
  }
  delay(1);
}
