#include "Console.h"

#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "config.h"

namespace {
constexpr uint32_t REDRAW_PERIOD_MS = 250;
constexpr uint32_t REDRAW_KEY_MS = 40;
constexpr uint32_t REFRESH_ALL_MS = 3000;
constexpr uint8_t PANEL_ROW = 10;
constexpr uint8_t BAR = 40;
constexpr float TENSION_BAR_MAX_N = 1000.0f;  // display scale only
}  // namespace

Console::Console(logic::Controller& ctl, TensionSim& sim, Hardware& hw)
    : ctl_(ctl), sim_(sim), hw_(hw) {}

void Console::begin() {
  ansi::beginSerial(115200);
  delay(300);
  while (Serial.available() > 0) Serial.read();
  fullRedraw_ = true;
}

void Console::say(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg_, sizeof(msg_), fmt, ap);
  va_end(ap);
  keyDirty_ = true;
  if (graph_) Serial.printf("# %s\r\n", msg_);
}

void Console::poll(const logic::Inputs& in) {
  while (Serial.available() > 0) handleKey(static_cast<char>(Serial.read()), in);
}

void Console::numberKey(char k) {
  if (numLen_ < sizeof(num_) - 1) {
    num_[numLen_++] = k;
    num_[numLen_] = '\0';
  }
  keyDirty_ = true;
}

void Console::handleKey(char k, const logic::Inputs& in) {
  // Arrow keys: ESC [ A..D
  if (esc_ == 1) {
    esc_ = (k == '[') ? 2 : 0;
    if (esc_ == 2) return;
  } else if (esc_ == 2) {
    esc_ = 0;
    switch (k) {
      case 'A': sim_.setLoad(sim_.load() + cfg::SIM_LOAD_STEP_N); break;
      case 'B': sim_.setLoad(sim_.load() - cfg::SIM_LOAD_STEP_N); break;
      case 'C': sim_.setLoad(sim_.load() + cfg::SIM_LOAD_FINE_N); break;
      case 'D': sim_.setLoad(sim_.load() - cfg::SIM_LOAD_FINE_N); break;
      default: return;
    }
    say("Simulated load: %.0f N.", sim_.load());
    return;
  }
  if (k == 27) {
    esc_ = 1;
    if (numLen_) {
      numLen_ = 0;
      num_[0] = '\0';
      keyDirty_ = true;
    }
    return;
  }

  // Number for p / i / d / t / w.
  if ((k >= '0' && k <= '9') || k == '.') {
    numberKey(k);
    return;
  }
  if (k == '\b' || k == 127) {
    if (numLen_) num_[--numLen_] = '\0';
    keyDirty_ = true;
    return;
  }
  const bool hasNum = numLen_ > 0;
  const float v = hasNum ? static_cast<float>(atof(num_)) : 0.0f;
  numLen_ = 0;
  num_[0] = '\0';

  PidGains g = ctl_.pid().gains();
  switch (k) {
    // --- commands (future buttons) ---
    case 'u': case 'U': ctl_.command(logic::Command::Climb, in); say("%s", ctl_.message()); break;
    case 'l': case 'L': ctl_.command(logic::Command::Lower, in); say("%s", ctl_.message()); break;
    case 'f': case 'F': ctl_.command(logic::Command::Fall, in); say("%s", ctl_.message()); break;
    case 'r': case 'R': ctl_.command(logic::Command::Resume, in); say("%s", ctl_.message()); break;
    case 'x': case 'X': case ' ':
      ctl_.command(logic::Command::Stop, in);
      say("%s", ctl_.message());
      break;

    // --- PID tuning: number then key ---
    case 'p': case 'P':
    case 'i': case 'I':
    case 'd': case 'D':
    case 't': case 'T':
    case 'w': case 'W': {
      if (!hasNum) {
        say("Type the value first, then the key (e.g. 0.004 p).");
        break;
      }
      const char key = static_cast<char>(k | 0x20);  // lower case
      if (key == 'p') { g.kp = v; ctl_.pid().setGains(g); say("Kp = %.5f", v); }
      if (key == 'i') { g.ki = v; ctl_.pid().setGains(g); say("Ki = %.5f", v); }
      if (key == 'd') { g.kd = v; ctl_.pid().setGains(g); say("Kd = %.5f", v); }
      if (key == 't') { ctl_.setSetpoint(v); say("Setpoint = %.0f N", v); }
      if (key == 'w') { sim_.setLoad(v); say("Simulated load = %.0f N", v); }
      break;
    }

    // --- simulation / display ---
    case 'n': case 'N':
      sim_.setNoise(!sim_.noise());
      say("Noise and drift %s.", sim_.noise() ? "ON" : "OFF");
      break;
    case 'g': case 'G': setGraph(!graph_); break;
    case '?': case 12: fullRedraw_ = true; break;  // ? or Ctrl+L
    default:
      if (hasNum) say("Number cancelled.");
      break;
  }
  keyDirty_ = true;
}

void Console::setGraph(bool on) {
  graph_ = on;
  if (on) {
    screen_.clear();
    Serial.print(F("# Graph mode: one CSV line per control step (50 Hz). "
                   "Keys still work. g = back to the panel.\r\n"
                   "t_ms,mode,tension_N,setpoint_N,load_N,u,P,I,D,"
                   "cam_open,pawl_lift,motor_duty,enc_count\r\n"));
  } else {
    fullRedraw_ = true;
  }
}

void Console::csvLine(const logic::Inputs& in) {
  logic::Controller& c = ctl_;
  const logic::Outputs& o = c.outputs();
  Serial.printf("%lu,%s,%.1f,%.1f,%.1f,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f,%ld\r\n",
                (unsigned long)in.nowMs, logic::modeName(c.mode()), in.tensionN,
                c.setpoint(), sim_.load(), c.pid().output(), c.pid().p(),
                c.pid().i(), c.pid().d(), o.camOpen, o.pawlLift, o.motorDuty,
                (long)in.encCount);
}

void Console::afterControlStep(const logic::Inputs& in) {
  if (graph_) {
    csvLine(in);
    return;
  }
  const uint32_t now = in.nowMs;
  if (now - lastRefreshMs_ >= REFRESH_ALL_MS) {
    lastRefreshMs_ = now;
    screen_.invalidate();
  }
  if (fullRedraw_ || (keyDirty_ && now - lastDrawMs_ >= REDRAW_KEY_MS) ||
      now - lastDrawMs_ >= REDRAW_PERIOD_MS) {
    if (fullRedraw_) {
      drawStatic();
      fullRedraw_ = false;
    }
    drawPanel(in);
    keyDirty_ = false;
    lastDrawMs_ = now;
  }
}

void Console::drawStatic() {
  screen_.clear();
  Serial.print(F(
      " SENTINEL - main program v0.1 (simulated load cell)            guide: docs/MAIN_PROGRAM.md\r\n"
      " ------------------------------------------------------------------------------------------\r\n"
      "  u  CLIMB (go up)     l  LOWER (descend)     f  simulate FALL     r  RESUME after a fall\r\n"
      "  x  or  SPACE   STOP -> IDLE (pawl engaged, cam closed, motor off)\r\n"
      "  Simulated tension:  up/down  load +-50 N    left/right  +-10 N    n  noise on/off\r\n"
      "  Type a number, then:  p Kp   i Ki   d Kd   t setpoint (N)   w load (N)    e.g. 0.004 p\r\n"
      "  g  graph mode (CSV for plotting)     ?  redraw     ESC  cancel the typed number\r\n"
      " ------------------------------------------------------------------------------------------\r\n"));
}

void Console::drawPanel(const logic::Inputs& in) {
  char buf[180], bar[BAR + 1];
  uint8_t row = PANEL_ROW;
  logic::Controller& c = ctl_;
  const logic::Outputs& o = c.outputs();
  const logic::Params& prm = c.params();
  const float cpr = static_cast<float>(cfg::ENC_COUNTS_PER_OUTPUT_REV);

  snprintf(buf, sizeof(buf), " MODE:  \x1b[7m %-6s \x1b[0m", logic::modeName(c.mode()));
  screen_.line(row++, buf);
  snprintf(buf, sizeof(buf), " %s", c.message());
  screen_.line(row++, buf);
  screen_.line(row++, "");

  // Actuators.
  snprintf(buf, sizeof(buf), " Pawl   %-8s  %4.2f   (%4u us)",
           o.pawlLift > 0.5f ? "LIFTED" : "ENGAGED", o.pawlLift, hw_.pawlUs());
  screen_.line(row++, buf);
  for (uint8_t i = 0; i < BAR; ++i) bar[i] = '-';
  bar[BAR] = '\0';
  const int camCells = static_cast<int>(o.camOpen * (BAR - 1) + 0.5f);
  for (int i = 0; i <= camCells && i < BAR; ++i) bar[i] = '=';
  const int lowerMax = static_cast<int>(prm.camLowerMax * (BAR - 1) + 0.5f);
  if (lowerMax < BAR && lowerMax > camCells) bar[lowerMax] = ':';
  snprintf(buf, sizeof(buf), " Cam    %-8s  %4.2f   (%4u us)   closed [%s] open",
           o.camOpen <= 0.001f ? "CLOSED" : (o.camOpen >= 0.999f ? "OPEN" : "PARTLY"),
           o.camOpen, hw_.camUs(), bar);
  screen_.line(row++, buf);
  if (o.motorDuty > 0.0f) {
    snprintf(buf, sizeof(buf), " Motor  PAY OUT   %3.0f %%", o.motorDuty * 100.0f);
  } else {
    snprintf(buf, sizeof(buf), " Motor  off (free / coasting)");
  }
  screen_.line(row++, buf);
  const Battery& bat = hw_.battery();
  if (bat.present()) {
    snprintf(buf, sizeof(buf),
             " Battery %5.2f V  ~%3.0f %%   (estimate from resting voltage: reads low while the motor runs)",
             bat.volts(), bat.percent());
  } else {
    snprintf(buf, sizeof(buf), " Battery  no reading (%.2f V): USB only, or divider on GPIO 35 not connected",
             bat.volts());
  }
  screen_.line(row++, buf);
  screen_.line(row++, "");

  // Encoder.
  snprintf(buf, sizeof(buf), " Encoder %9ld counts  = %8.2f output turns    errors %lu",
           (long)in.encCount, in.encCount / cpr, (unsigned long)hw_.encoderErrors());
  screen_.line(row++, buf);
  if (c.mode() == logic::Mode::Climb) {
    snprintf(buf, sizeof(buf), "   rope pulled out since rest: %4ld counts  (feed starts at %ld)",
             (long)c.movedSinceRest(in.encCount), (long)prm.feedTriggerCounts);
  } else if (c.mode() == logic::Mode::Feed) {
    snprintf(buf, sizeof(buf), "   feeding: %5.2f / %u turns",
             c.feedDone(in.encCount) / cpr, cfg::FEED_TURNS);
  } else {
    buf[0] = '\0';
  }
  screen_.line(row++, buf);
  screen_.line(row++, "");

  // Tension.
  for (uint8_t i = 0; i < BAR; ++i) bar[i] = '-';
  auto col = [](float n) {
    int x = static_cast<int>(n / TENSION_BAR_MAX_N * (BAR - 1) + 0.5f);
    return x < 0 ? 0 : (x > BAR - 1 ? BAR - 1 : x);
  };
  bar[col(c.setpoint())] = '|';
  bar[col(in.tensionN)] = '#';
  snprintf(buf, sizeof(buf), " Tension %6.1f N   0 [%s] %.0f N   (# tension, | setpoint)",
           in.tensionN, bar, TENSION_BAR_MAX_N);
  screen_.line(row++, buf);
  snprintf(buf, sizeof(buf), "   simulated load %5.0f N  (drift %+5.1f N)   noise %s   setpoint %5.0f N",
           sim_.load(), sim_.drift(), sim_.noise() ? "ON " : "off", c.setpoint());
  screen_.line(row++, buf);
  screen_.line(row++, "");

  // PID.
  const PidGains& g = c.pid().gains();
  snprintf(buf, sizeof(buf), " Cam PID (LOWER)  %-8s   Kp %.5f   Ki %.5f   Kd %.5f",
           c.pidActive() ? "ACTIVE" : (c.mode() == logic::Mode::Lower ? "settling" : "off"),
           g.kp, g.ki, g.kd);
  screen_.line(row++, buf);
  snprintf(buf, sizeof(buf), "   P %+7.3f   I %+7.3f   D %+7.3f   ->  u %5.3f  ->  cam %4.2f (max %.2f)",
           c.pid().p(), c.pid().i(), c.pid().d(), c.pid().output(), o.camOpen,
           prm.camLowerMax);
  screen_.line(row++, buf);
  screen_.line(row++, "");

  snprintf(buf, sizeof(buf), " Typed: %s", numLen_ ? num_ : "-");
  screen_.line(row++, buf);
  snprintf(buf, sizeof(buf), " > %s", msg_);
  screen_.line(row++, buf);

  screen_.park(row + 1);
}
