// Interactive serial bench test for one hobby servo.
// Used by servo_cam.cpp (Parallax) and servo_pawl.cpp (DF9GMS).
//
// Test the servo UNMOUNTED first (horn free), with its own 5 V supply and a
// common GND with the ESP32. Pulses start only after the `on` command.
#pragma once

#include <Arduino.h>
#include <ServoPwm.h>
#include <stdlib.h>
#include <string.h>

#include "bench_common.h"
#include "config.h"

namespace servo_bench {

inline void printHelp() {
  Serial.println(F(
      "Commands:\n"
      "  on            start pulses at centre of limits\n"
      "  off           stop pulses (servo goes limp)\n"
      "  us <n>        set pulse width in microseconds\n"
      "  deg <x>       set angle (nominal mapping from config.h)\n"
      "  + [n] / - [n] step up / down by n us (default 10), never past limits\n"
      "  c             centre of current limits\n"
      "  min <n>       set lower pulse limit (us)\n"
      "  max <n>       set upper pulse limit (us)\n"
      "  sweep [ms]    slow sweep min->max->min, ms per 10 us step (default 40)\n"
      "                any input aborts the sweep\n"
      "  ?             status and help"));
}

inline void printStatus(const char* name, const ServoPwm& s) {
  Serial.printf("[%s] %s  pulse=%u us (~%.1f deg)  limits=[%u, %u] us\n", name,
                s.attached() ? "ON" : "OFF", s.pulseUs(), s.degForUs(s.pulseUs()),
                s.limitMin(), s.limitMax());
}

inline uint16_t boundAbs(long v) {
  if (v < cfg::SERVO_US_ABS_MIN) return cfg::SERVO_US_ABS_MIN;
  if (v > cfg::SERVO_US_ABS_MAX) return cfg::SERVO_US_ABS_MAX;
  return static_cast<uint16_t>(v);
}

// Returns false if aborted by serial input.
inline bool moveSlow(ServoPwm& s, uint16_t target, uint32_t msPerStep) {
  while (s.pulseUs() != target) {
    if (Serial.available() > 0) return false;
    const int diff = int(target) - int(s.pulseUs());
    const int step = diff > 10 ? 10 : (diff < -10 ? -10 : diff);
    s.writeUs(s.pulseUs() + step);
    delay(msPerStep);
  }
  return true;
}

inline void sweep(const char* name, ServoPwm& s, uint32_t msPerStep) {
  if (!s.attached()) {
    Serial.println(F("Servo is OFF; send `on` first."));
    return;
  }
  Serial.printf("Sweeping %u -> %u -> %u us. Send anything to abort.\n",
                s.limitMin(), s.limitMax(), s.limitMin());
  const bool ok = moveSlow(s, s.limitMin(), msPerStep) &&
                  moveSlow(s, s.limitMax(), msPerStep) &&
                  moveSlow(s, s.limitMin(), msPerStep);
  if (!ok) {
    while (Serial.available() > 0) Serial.read();
    Serial.println(F("Sweep aborted."));
  }
  printStatus(name, s);
}

inline void handle(const char* name, ServoPwm& s, const char* line) {
  char cmd[16] = {0};
  const char* arg = line;
  size_t n = 0;
  while (*arg == ' ') ++arg;
  while (*arg && *arg != ' ' && n < sizeof(cmd) - 1) cmd[n++] = *arg++;
  while (*arg == ' ') ++arg;
  const bool hasArg = *arg != '\0';
  const long v = hasArg ? strtol(arg, nullptr, 10) : 0;

  if (n == 0) {
    return;
  } else if (!strcmp(cmd, "on")) {
    s.attach((s.limitMin() + s.limitMax()) / 2);
  } else if (!strcmp(cmd, "off")) {
    s.detach();
  } else if (!strcmp(cmd, "us") && hasArg) {
    const uint16_t applied = s.writeUs(boundAbs(v));
    if (applied != v) Serial.printf("Clamped to %u us.\n", applied);
  } else if (!strcmp(cmd, "deg") && hasArg) {
    const uint16_t req = s.usForDeg(strtof(arg, nullptr));
    const uint16_t applied = s.writeUs(req);
    if (applied != req) Serial.printf("Clamped to %u us.\n", applied);
  } else if (!strcmp(cmd, "+") || !strcmp(cmd, "-")) {
    const long step = (hasArg && v > 0) ? v : 10;
    const long target = s.pulseUs() + (cmd[0] == '+' ? step : -step);
    const uint16_t applied = s.writeUs(target < 0 ? 0 : uint16_t(target));
    if (applied != target) {
      if (cmd[0] == '+') {
        Serial.printf("At upper limit (%u us). Widen it with `max <n>`.\n",
                      s.limitMax());
      } else {
        Serial.printf("At lower limit (%u us). Widen it with `min <n>`.\n",
                      s.limitMin());
      }
    }
  } else if (!strcmp(cmd, "c")) {
    s.writeUs((s.limitMin() + s.limitMax()) / 2);
  } else if (!strcmp(cmd, "min") && hasArg) {
    s.setLimits(boundAbs(v), s.limitMax());
  } else if (!strcmp(cmd, "max") && hasArg) {
    s.setLimits(s.limitMin(), boundAbs(v));
  } else if (!strcmp(cmd, "sweep")) {
    sweep(name, s, hasArg && v > 0 ? uint32_t(v) : 40);
    return;
  } else if (!strcmp(cmd, "?")) {
    printHelp();
  } else {
    Serial.println(F("Unknown command. Send ? for help."));
    return;
  }
  printStatus(name, s);
}

inline void run(const char* name, ServoPwm& s) {
  Serial.begin(115200);
  delay(500);
  s.detach();  // no pulses until the user asks
  Serial.printf("\n=== Sentinel bench: %s ===\n", name);
  printHelp();
  printStatus(name, s);

  LineReader reader;
  for (;;) {
    if (reader.poll()) handle(name, s, reader.line());
    delay(1);
  }
}

}  // namespace servo_bench
