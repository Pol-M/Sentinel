// Console - serial user interface of the main program: single-key commands
// (stand-ins for the future wired buttons), simulated tension, PID tuning,
// a status panel and a CSV "graph mode" for plotting the control loop.
// Guide: docs/MAIN_PROGRAM.md.
#pragma once

#include <AnsiScreen.h>
#include <Controller.h>
#include <TensionSim.h>

#include "app/Hardware.h"

class Console {
 public:
  Console(logic::Controller& ctl, TensionSim& sim, Hardware& hw);

  void begin();
  // Reads and handles all pending keys.
  void poll(const logic::Inputs& in);
  // Call after every control step: panel (4x/s) or one CSV line.
  void afterControlStep(const logic::Inputs& in);

 private:
  void handleKey(char k, const logic::Inputs& in);
  void numberKey(char k);
  void say(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
  void drawStatic();
  void drawPanel(const logic::Inputs& in);
  void csvLine(const logic::Inputs& in);
  void setGraph(bool on);

  logic::Controller& ctl_;
  TensionSim& sim_;
  Hardware& hw_;
  ansi::Screen screen_;

  char num_[12] = "";
  uint8_t numLen_ = 0;
  uint8_t esc_ = 0;
  char msg_[110] = "";
  bool graph_ = false;
  bool fullRedraw_ = true;
  bool keyDirty_ = true;
  uint32_t lastDrawMs_ = 0;
  uint32_t lastRefreshMs_ = 0;
};
