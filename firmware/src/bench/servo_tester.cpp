// Bench test: both servos, one screen, single-key control (no Enter needed).
//
//   pio run -e bench_servos -t upload -t monitor
//
// Both servos are POSITIONAL (standard, not continuous rotation): each pulse
// width is one angle, the servo goes there and holds it.
//   CAM  = Parallax Standard Servo on GPIO 26 (pins::SERVO_CAM)
//   PAWL = DFRobot DF9GMS micro servo on GPIO 27 (pins::SERVO_PAWL)
//
// Goals, for each servo:
//   - find the pulse widths of its useful end positions (marks n / m),
//   - check the travel between them (in us and nominal degrees),
//   - check slow motion (g = sweep) and fast motion (j = jump between marks).
// The screen shows the config.h lines to copy. User guide:
// docs/bench/servo_tester.md.
//
// The screen is drawn with ANSI escape codes; the PlatformIO monitor (also
// inside VS Code) supports them. Keys are sent as you press them, so this
// env sets `monitor_echo = no`. Both servos start OFF (no pulses).

#include <Arduino.h>
#include <ServoPwm.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include <AnsiScreen.h>
#include "config.h"
#include "pins.h"

namespace {

// ---------------------------------------------------------------- settings
// Bench-tester range only (not device limits): the config.h limits are
// shown on screen but never block a key press.
constexpr uint16_t POS_MIN = cfg::SERVO_US_ABS_MIN;  // 500
constexpr uint16_t POS_MAX = cfg::SERVO_US_ABS_MAX;  // 2600
constexpr uint16_t POS_CENTRE = 1500;

constexpr uint16_t STEPS[] = {1, 5, 10, 25, 50, 100};
constexpr uint8_t STEP_COUNT = sizeof(STEPS) / sizeof(STEPS[0]);
constexpr uint8_t STEP_DEFAULT = 2;  // 10 us
constexpr uint16_t SWEEP_STEP_US = 10;
constexpr uint32_t SWEEP_STEP_MS = 30;
constexpr uint32_t REDRAW_MIN_MS = 40;
constexpr uint32_t REFRESH_ALL_MS = 3000;  // re-send all rows (repairs the terminal)
constexpr uint8_t BAR_WIDTH = 41;

// ---------------------------------------------------------------- servos
struct Channel {
  const char* name;
  const char* model;
  const char* cfgName;  // config.h constant to copy
  uint8_t gpio;
  const cfg::ServoCal& cal;
  ServoPwm servo;
  int markMin;  // marked ends in us (-1 = not set)
  int markMax;
};

// ServoPwm limits = tester range; usAt0 / usAt180 from config.h give the
// nominal angle shown on screen.
Channel channels[2] = {
    {"CAM ", "Parallax Std", "SERVO_CAM_CAL ", pins::SERVO_CAM,
     cfg::SERVO_CAM_CAL,
     ServoPwm(pins::SERVO_CAM, cfg::LEDC_CH_SERVO_CAM, cfg::SERVO_CAM_CAL.usAt0,
              cfg::SERVO_CAM_CAL.usAt180, POS_MIN, POS_MAX),
     -1, -1},
    {"PAWL", "DF9GMS      ", "SERVO_PAWL_CAL", pins::SERVO_PAWL,
     cfg::SERVO_PAWL_CAL,
     ServoPwm(pins::SERVO_PAWL, cfg::LEDC_CH_SERVO_PAWL,
              cfg::SERVO_PAWL_CAL.usAt0, cfg::SERVO_PAWL_CAL.usAt180, POS_MIN,
              POS_MAX),
     -1, -1},
};

uint8_t sel = 0;  // selected channel
uint8_t stepIdx = STEP_DEFAULT;
char message[100] = "TAB = change servo, SPACE = switch it ON.";

char numBuf[6] = "";  // number typed for "go to" (digits + Enter)
uint8_t numLen = 0;

// Sweep on the selected servo; any key stops it.
bool sweeping = false;
int sweepDir = 1;
uint16_t sweepLo = 0, sweepHi = 0;
uint32_t sweepLastMs = 0;

uint8_t escState = 0;       // arrow keys: ESC [ A..D
bool swallowArrow = false;  // arrow key that only stopped a sweep

ansi::Screen screen;
bool dirty = true;
bool fullRedraw = true;
uint32_t lastDrawMs = 0;
uint32_t lastRefreshMs = 0;

// ---------------------------------------------------------------- helpers
Channel& cur() { return channels[sel]; }

void setMessage(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void setMessage(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(message, sizeof(message), fmt, ap);
  va_end(ap);
  dirty = true;
}

uint16_t bound(long us) {
  if (us < POS_MIN) return POS_MIN;
  if (us > POS_MAX) return POS_MAX;
  return static_cast<uint16_t>(us);
}

bool bothMarks(const Channel& c) { return c.markMin >= 0 && c.markMax >= 0; }

// Nominal angle between two pulses (from config.h usAt0 / usAt180).
float degBetween(const Channel& c, int usA, int usB) {
  return fabsf(c.servo.degForUs(usB) - c.servo.degForUs(usA));
}

void powerOn(Channel& c) {
  if (!c.servo.attached()) c.servo.attach(c.servo.pulseUs());
}

// Moves the selected servo; switches it on if it was off.
void goTo(long us) {
  Channel& c = cur();
  const uint16_t target = bound(us);
  const bool wasOff = !c.servo.attached();
  c.servo.writeUs(target);
  powerOn(c);
  if (target != us) {
    setMessage("Tester range is %u-%u us: stopped at %u us.", POS_MIN, POS_MAX,
               target);
  } else if (wasOff) {
    setMessage("%s switched ON at %u us.", c.name, target);
  } else {
    message[0] = '\0';
  }
  dirty = true;
}

void moveBy(int delta) { goTo(long(cur().servo.pulseUs()) + delta); }

void markKey(bool isMax) {
  Channel& c = cur();
  const int us = c.servo.pulseUs();
  if (isMax) {
    c.markMax = us;
  } else {
    c.markMin = us;
  }
  if (bothMarks(c) && c.markMin > c.markMax) {
    const int t = c.markMin;
    c.markMin = c.markMax;
    c.markMax = t;
    setMessage("Marked %d us. MIN > MAX, so the two marks were swapped.", us);
  } else {
    setMessage("%s: %s end marked at %d us.", c.name, isMax ? "MAX" : "MIN", us);
  }
}

void goToMark(bool isMax) {
  const Channel& c = cur();
  const int m = isMax ? c.markMax : c.markMin;
  if (m < 0) {
    setMessage("%s mark not set yet: move there and press %s.",
               isMax ? "MAX" : "MIN", isMax ? "m" : "n");
    return;
  }
  goTo(m);
}

// j: jump straight to the other mark (full servo speed, no ramp).
void jumpKey() {
  Channel& c = cur();
  if (!bothMarks(c) || c.markMin == c.markMax) {
    setMessage("Mark MIN (n) and MAX (m) first; j jumps between them.");
    return;
  }
  const int us = c.servo.pulseUs();
  const bool toMax = abs(us - c.markMin) <= abs(us - c.markMax);
  goTo(toMax ? c.markMax : c.markMin);
  setMessage("%s jumped to %s (%d us), full speed.", c.name,
             toMax ? "MAX" : "MIN", toMax ? c.markMax : c.markMin);
}

// g: slow sweep between the marks (or the config.h limits if not marked).
void startSweep() {
  Channel& c = cur();
  if (bothMarks(c) && c.markMin != c.markMax) {
    sweepLo = c.markMin;
    sweepHi = c.markMax;
  } else {
    sweepLo = c.cal.limitMin;
    sweepHi = c.cal.limitMax;
  }
  powerOn(c);
  sweeping = true;
  sweepDir = c.servo.pulseUs() >= sweepHi ? -1 : 1;
  sweepLastMs = millis();
  setMessage("Sweeping %u <-> %u us%s. Press any key to stop.", sweepLo,
             sweepHi, bothMarks(c) ? "" : " (config.h limits: no marks yet)");
}

void sweepTick() {
  if (!sweeping || millis() - sweepLastMs < SWEEP_STEP_MS) return;
  sweepLastMs = millis();
  Channel& c = cur();
  long next = long(c.servo.pulseUs()) + sweepDir * SWEEP_STEP_US;
  if (next >= sweepHi) {
    next = sweepHi;
    sweepDir = -1;
  } else if (next <= sweepLo) {
    next = sweepLo;
    sweepDir = 1;
  }
  c.servo.writeUs(bound(next));
  dirty = true;
}

void clearNumber() {
  numLen = 0;
  numBuf[0] = '\0';
  dirty = true;
}

// ---------------------------------------------------------------- keys
void handleKey(char k) {
  // Any key stops a running sweep and does nothing else.
  if (sweeping) {
    sweeping = false;
    setMessage("Sweep stopped.");
    if (k == 27) {
      escState = 1;
      swallowArrow = true;
    }
    return;
  }

  // Arrow keys arrive as ESC [ A..D.
  if (escState == 1) {
    escState = (k == '[') ? 2 : 0;
    if (escState == 2) return;
    swallowArrow = false;
  } else if (escState == 2) {
    escState = 0;
    if (swallowArrow) {
      swallowArrow = false;
      return;
    }
    switch (k) {
      case 'C': k = 'd'; break;  // right
      case 'D': k = 'a'; break;  // left
      case 'A': k = 'w'; break;  // up
      case 'B': k = 's'; break;  // down
      default: return;
    }
  }
  if (k == 27) {  // ESC: start of an arrow key, or cancel a typed number
    escState = 1;
    if (numLen) {
      clearNumber();
      setMessage("Typed number cancelled.");
    }
    return;
  }

  // Typed number + Enter = send exactly that pulse width.
  if (k >= '0' && k <= '9') {
    if (numLen < sizeof(numBuf) - 1) {
      numBuf[numLen++] = k;
      numBuf[numLen] = '\0';
    }
    dirty = true;
    return;
  }
  if (k == '\b' || k == 127) {
    if (numLen) numBuf[--numLen] = '\0';
    dirty = true;
    return;
  }
  if (k == '\r' || k == '\n') {
    if (numLen) {
      const long v = atol(numBuf);
      clearNumber();
      goTo(v);
    }
    return;
  }
  if (numLen) clearNumber();  // any other key cancels a typed number

  Channel& c = cur();
  switch (k) {
    case 'd': case 'D': case '+': moveBy(STEPS[stepIdx]); break;
    case 'a': case 'A': case '-': moveBy(-STEPS[stepIdx]); break;
    case 'w': case 'W':
      if (stepIdx + 1 < STEP_COUNT) ++stepIdx;
      setMessage("Step: %u us.", STEPS[stepIdx]);
      break;
    case 's': case 'S':
      if (stepIdx > 0) --stepIdx;
      setMessage("Step: %u us.", STEPS[stepIdx]);
      break;
    case '\t': case 't': case 'T':
      sel ^= 1;
      setMessage("Selected: %s (%s).", cur().name, cur().model);
      break;
    case ' ':
      if (c.servo.attached()) {
        c.servo.detach();
        setMessage("%s OFF (no pulses, servo limp).", c.name);
      } else {
        powerOn(c);
        setMessage("%s ON at %u us.", c.name, c.servo.pulseUs());
      }
      break;
    case 'x': case 'X':
      for (Channel& ch : channels) ch.servo.detach();
      setMessage("ALL servos OFF.");
      break;
    case 'c': case 'C': goTo(POS_CENTRE); break;
    case 'n': case 'N': markKey(false); break;
    case 'm': case 'M': markKey(true); break;
    case ',': goToMark(false); break;
    case '.': goToMark(true); break;
    case 'j': case 'J': jumpKey(); break;
    case 'g': case 'G': startSweep(); break;
    case 'r': case 'R': fullRedraw = true; dirty = true; break;
    default: break;
  }
}

// ---------------------------------------------------------------- screen
// ANSI: ESC[2J clear, ESC[row;colH move, ESC[K clear to end of line,
// ESC[7m reverse video, ESC[0m normal.
constexpr uint8_t PANEL_ROW = 12;

void drawStatic() {
  screen.clear();
  Serial.print(F(
      " SENTINEL - servo tester (positional)  CAM = Parallax Standard (GPIO 26)  PAWL = DF9GMS (GPIO 27)\r\n"
      " -----------------------------------------------------------------------------------------------\r\n"
      "  TAB          change servo (CAM / PAWL)      SPACE   selected servo ON / OFF\r\n"
      "  <-  ->       move  (also  a  d)             x       ALL servos OFF\r\n"
      "  up  down     bigger / smaller step (w s)    c       centre (1500 us)\r\n"
      "  1500 Enter   send exactly 1500 us           r       redraw the screen\r\n"
      "  n / m        mark MIN / MAX end             , / .   go to MIN / MAX\r\n"
      "  g            slow sweep MIN <-> MAX         j       jump to the other mark (full speed)\r\n"
      "  (any key stops the sweep)\r\n"
      " -----------------------------------------------------------------------------------------------\r\n"));
}

void line(uint8_t row, const char* text) { screen.line(row, text); }

int barCol(int us) {
  constexpr int span = POS_MAX - POS_MIN;
  if (us < POS_MIN) us = POS_MIN;
  if (us > POS_MAX) us = POS_MAX;
  return int((long(us - POS_MIN) * (BAR_WIDTH - 1) + span / 2) / span);
}

// Bar: ':' = config.h limits, [ ] = marks, '=' between marks,
// '#' = servo ('o' when OFF).
void barFor(const Channel& c, char* out) {
  for (uint8_t i = 0; i < BAR_WIDTH; ++i) out[i] = '-';
  out[barCol(c.cal.limitMin)] = ':';
  out[barCol(c.cal.limitMax)] = ':';
  if (bothMarks(c)) {
    for (int i = barCol(c.markMin); i <= barCol(c.markMax); ++i) out[i] = '=';
  }
  if (c.markMin >= 0) out[barCol(c.markMin)] = '[';
  if (c.markMax >= 0) out[barCol(c.markMax)] = ']';
  out[barCol(c.servo.pulseUs())] = c.servo.attached() ? '#' : 'o';
  out[BAR_WIDTH] = '\0';
}

void fmtMark(int v, char* out, size_t n) {
  if (v < 0) {
    snprintf(out, n, "----");
  } else {
    snprintf(out, n, "%4d", v);
  }
}

void drawPanel() {
  char buf[160];
  char bar[BAR_WIDTH + 1];
  char mn[12], mx[12], travel[48];
  uint8_t row = PANEL_ROW;

  for (uint8_t i = 0; i < 2; ++i) {
    const Channel& c = channels[i];
    const uint16_t us = c.servo.pulseUs();
    snprintf(buf, sizeof(buf), " %s%s  %s%s  GPIO %u   %s   %4u us   angle ~%3.0f deg",
             i == sel ? "\x1b[7m >> " : "    ", c.name, c.model,
             i == sel ? " \x1b[0m" : " ", c.gpio,
             c.servo.attached() ? "[ ON ]" : "[ off]", us, c.servo.degForUs(us));
    line(row++, buf);

    barFor(c, bar);
    snprintf(buf, sizeof(buf), "         %u %s %u", POS_MIN, bar, POS_MAX);
    line(row++, buf);

    fmtMark(c.markMin, mn, sizeof(mn));
    fmtMark(c.markMax, mx, sizeof(mx));
    if (bothMarks(c)) {
      snprintf(travel, sizeof(travel), "travel %4d us ~%3.0f deg",
               c.markMax - c.markMin, degBetween(c, c.markMin, c.markMax));
    } else {
      snprintf(travel, sizeof(travel), "travel   -- ");
    }
    snprintf(buf, sizeof(buf),
             "         marks: MIN %s  MAX %s us   %s   (config.h: %u - %u us)",
             mn, mx, travel, c.cal.limitMin, c.cal.limitMax);
    line(row++, buf);
    line(row++, "");
  }

  snprintf(buf, sizeof(buf), " Step: %u us      Typed: %s%s", STEPS[stepIdx],
           numLen ? numBuf : "", numLen ? "_  (Enter = go, ESC = cancel)" : "-");
  line(row++, buf);
  snprintf(buf, sizeof(buf), " > %s", message);
  line(row++, buf);
  line(row++, "");

  // Ready-to-copy calibration lines (marks become the firmware limits).
  line(row++, " Copy into firmware/include/config.h when measured:");
  for (const Channel& c : channels) {
    fmtMark(c.markMin, mn, sizeof(mn));
    fmtMark(c.markMax, mx, sizeof(mx));
    snprintf(buf, sizeof(buf), "   constexpr ServoCal %s = {%u, %u, %s, %s};",
             c.cfgName, c.cal.usAt0, c.cal.usAt180, mn, mx);
    line(row++, buf);
  }

  screen.park(row + 1);  // cursor below the panel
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
  for (Channel& c : channels) {
    c.servo.writeUs(POS_CENTRE);  // first position when switched ON
    c.servo.detach();             // no pulses until asked
  }
  ansi::beginSerial(115200);
  delay(300);
  while (Serial.available() > 0) Serial.read();
  fullRedraw = true;
  redraw();
}

void loop() {
  while (Serial.available() > 0) handleKey(static_cast<char>(Serial.read()));
  sweepTick();
  if (millis() - lastRefreshMs >= REFRESH_ALL_MS) {
    lastRefreshMs = millis();
    screen.invalidate();
    dirty = true;
  }
  if (dirty && millis() - lastDrawMs >= REDRAW_MIN_MS) redraw();
  delay(1);
}
