// Controller - Sentinel's state machine (v0.1, simple). Plain C++ (no
// Arduino): it only sees numbers in (time, encoder, tension) and gives
// numbers out (pawl, cam, motor), so it can be unit-tested on the PC.
//
// Modes (docs/MAIN_PROGRAM.md has the full description):
//   IDLE   pawl engaged, cam closed, motor off.          (start-up, STOP)
//   CLIMB  pawl lifted, cam open, motor free (coast). When the encoder sees
//          a small positive movement (rope pulled out), go to FEED.
//   FEED   motor pays out feedTurns output turns, then back to CLIMB.
//   LOWER  pawl engaged, cam closed, motor off; after a settle time the cam
//          opens a little under PID control of the tension:
//          high tension -> cam opens, low tension -> cam closes.
//   FALL   pawl engaged, cam closed, motor off. RESUME -> CLIMB.
//   FAULT  like FALL, entered by the controller itself (feed problem).
//          Only STOP clears it (-> IDLE).
// Outputs are fractions: pawlLift 0 = engaged .. 1 = lifted,
// camOpen 0 = closed .. 1 = fully open, motorDuty -1..1 (+ = pay out).
#pragma once

#include <Pid.h>
#include <stdint.h>

namespace logic {

enum class Mode : uint8_t { Idle, Climb, Feed, Lower, Fall, Fault };
const char* modeName(Mode m);

enum class Command : uint8_t { Climb, Lower, Fall, Resume, Stop };
const char* commandName(Command c);

struct Params {
  int32_t feedTriggerCounts;  // positive movement that starts a feed
  int32_t feedCounts;         // length of one feed (turns x counts/turn)
  float feedDuty;             // 0..1
  uint32_t feedTimeoutMs;     // a feed must finish within this
  uint32_t feedStallMs;       // fault if no encoder progress for this long
  uint32_t lowerSettleMs;     // LOWER: time for servos to close before PID
  float camLowerMax;          // LOWER: max cam opening (fraction of travel)
  PidGains pidGains;          // LOWER: initial gains (changeable)
  float setpointN;            // LOWER: initial tension setpoint
};

struct Inputs {
  uint32_t nowMs;
  int32_t encCount;
  float tensionN;
};

struct Outputs {
  float pawlLift;
  float camOpen;
  float motorDuty;
};

class Controller {
 public:
  explicit Controller(const Params& p);

  void begin(const Inputs& in);  // -> IDLE

  // Applies a user command. Returns false if not allowed in this mode
  // (message() says why).
  bool command(Command c, const Inputs& in);

  // One control step; call at a fixed period.
  Outputs update(const Inputs& in);

  Mode mode() const { return mode_; }
  const char* message() const { return msg_; }
  const Outputs& outputs() const { return out_; }

  // LOWER control loop.
  Pid& pid() { return pid_; }
  float setpoint() const { return setpointN_; }
  void setSetpoint(float n) { setpointN_ = n < 0.0f ? 0.0f : n; }
  bool pidActive() const { return mode_ == Mode::Lower && pidOn_; }

  // FEED / CLIMB progress (counts).
  int32_t movedSinceRest(int32_t encCount) const { return encCount - restCount_; }
  int32_t feedDone(int32_t encCount) const { return encCount - feedStart_; }
  const Params& params() const { return p_; }

 private:
  void enter(Mode m, const Inputs& in, const char* msg);
  void fault(const Inputs& in, const char* why);

  Params p_;
  Pid pid_;
  float setpointN_;
  Mode mode_ = Mode::Idle;
  Outputs out_ = {0.0f, 0.0f, 0.0f};
  const char* msg_ = "";
  uint32_t enteredMs_ = 0;
  uint32_t lastMs_ = 0;
  bool pidOn_ = false;

  int32_t restCount_ = 0;      // CLIMB: lowest count since the last feed
  int32_t feedStart_ = 0;
  int32_t feedTarget_ = 0;
  int32_t feedBest_ = 0;       // highest count reached in this feed
  uint32_t feedProgressMs_ = 0;
};

}  // namespace logic
