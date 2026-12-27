// Sentinel - main program v0.1 (simple version, simulated load cell).
//
//   pio run -e sentinel -t upload -t monitor
//
// User guide: docs/MAIN_PROGRAM.md. Structure:
//   lib/Logic       Controller: state machine (IDLE, CLIMB, FEED, LOWER,
//                   FALL, FAULT). No Arduino code.
//   lib/Pid         PID used by LOWER for the cam. No Arduino code.
//   lib/TensionSim  simulated load cell (until the HX711 is fitted).
//   src/app/        Hardware: servos, motor, encoder (the only pin user).
//   src/console/    serial keys, status panel, CSV graph mode.
//
// Every CONTROL_PERIOD_MS (20 ms): read encoder + tension -> controller ->
// actuators -> console. Keys are read as soon as they arrive.
//
// Battery: voltage + estimated % shown on the panel (display only; the
// low-battery behaviour is still [OPEN]).
// Not yet: real load cell, buttons/LEDs, watchdog, second core. This is a bench prototype: nothing here is a validated safety
// function.

#include <Arduino.h>
#include <Controller.h>
#include <TensionSim.h>

#include "app/Hardware.h"
#include "config.h"
#include "console/Console.h"

namespace {

const logic::Params kParams = {
    cfg::FEED_TRIGGER_COUNTS,
    static_cast<int32_t>(cfg::FEED_TURNS * cfg::ENC_COUNTS_PER_OUTPUT_REV),
    cfg::FEED_DUTY_PCT / 100.0f,
    cfg::FEED_TIMEOUT_MS,
    cfg::FEED_STALL_MS,
    cfg::LOWER_SETTLE_MS,
    cfg::CAM_LOWER_MAX_OPEN,
    {cfg::LOWER_PID_KP, cfg::LOWER_PID_KI, cfg::LOWER_PID_KD},
    cfg::LOWER_SETPOINT_N,
};

Hardware hw;
TensionSim sim({cfg::SIM_TAU_S, cfg::SIM_CAM_RELEASE, cfg::SIM_NOISE_N,
                cfg::SIM_DRIFT_N});
logic::Controller controller(kParams);
Console console(controller, sim, hw);

uint32_t lastStepMs = 0;
uint32_t lastBatteryMs = 0;

logic::Inputs readInputs() {
  return {millis(), hw.encoderCount(), sim.tension()};
}

}  // namespace

void setup() {
  hw.begin();  // pawl engaged, cam closed, motor off
  console.begin();
  lastStepMs = millis();
  lastBatteryMs = lastStepMs;
  controller.begin(readInputs());
  hw.apply(controller.outputs());
}

void loop() {
  console.poll(readInputs());
  // Commands take effect at once, not only at the next control step.
  hw.apply(controller.outputs());

  const uint32_t now = millis();
  if (now - lastStepMs >= cfg::CONTROL_PERIOD_MS) {
    const float dt = (now - lastStepMs) / 1000.0f;
    lastStepMs = now;
    const logic::Outputs& prev = controller.outputs();
    sim.update(dt, prev.camOpen, controller.mode() == logic::Mode::Lower);
    const logic::Inputs in = readInputs();
    hw.apply(controller.update(in));
    console.afterControlStep(in);
  }
  if (now - lastBatteryMs >= cfg::BATT_PERIOD_MS) {
    hw.updateBattery((now - lastBatteryMs) / 1000.0f);
    lastBatteryMs = now;
  }
  delay(1);
}
