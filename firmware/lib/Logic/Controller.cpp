#include "Controller.h"

namespace logic {

const char* modeName(Mode m) {
  switch (m) {
    case Mode::Idle: return "IDLE";
    case Mode::Climb: return "CLIMB";
    case Mode::Feed: return "FEED";
    case Mode::Lower: return "LOWER";
    case Mode::Fall: return "FALL";
    case Mode::Fault: return "FAULT";
  }
  return "?";
}

const char* commandName(Command c) {
  switch (c) {
    case Command::Climb: return "climb";
    case Command::Lower: return "lower";
    case Command::Fall: return "fall";
    case Command::Resume: return "resume";
    case Command::Stop: return "stop";
  }
  return "?";
}

Controller::Controller(const Params& p)
    : p_(p),
      pid_(p.pidGains, 0.0f, 1.0f, /*reverse=*/true),
      setpointN_(p.setpointN) {}

void Controller::begin(const Inputs& in) {
  lastMs_ = in.nowMs;
  enter(Mode::Idle, in, "Started in IDLE: pawl engaged, cam closed, motor off.");
}

void Controller::enter(Mode m, const Inputs& in, const char* msg) {
  mode_ = m;
  msg_ = msg;
  enteredMs_ = in.nowMs;
  pidOn_ = false;
  switch (m) {
    case Mode::Climb:
      restCount_ = in.encCount;
      out_ = {1.0f, 1.0f, 0.0f};
      break;
    case Mode::Feed:
      feedStart_ = in.encCount;
      feedTarget_ = in.encCount + p_.feedCounts;
      feedBest_ = in.encCount;
      feedProgressMs_ = in.nowMs;
      out_ = {1.0f, 1.0f, p_.feedDuty};
      break;
    case Mode::Lower:
      pid_.reset();
      out_ = {0.0f, 0.0f, 0.0f};
      break;
    case Mode::Idle:
    case Mode::Fall:
    case Mode::Fault:
      out_ = {0.0f, 0.0f, 0.0f};
      break;
  }
}

void Controller::fault(const Inputs& in, const char* why) {
  enter(Mode::Fault, in, why);
}

bool Controller::command(Command c, const Inputs& in) {
  switch (c) {
    case Command::Stop:
      enter(Mode::Idle, in, "STOP: IDLE, pawl engaged, cam closed, motor off.");
      return true;

    case Command::Fall:
      if (mode_ == Mode::Fault) {
        msg_ = "In FAULT: press STOP first.";
        return false;
      }
      enter(Mode::Fall, in, "FALL: pawl engaged, cam closed, motor off. RESUME -> CLIMB.");
      return true;

    case Command::Resume:
      if (mode_ != Mode::Fall) {
        msg_ = "RESUME only works after a FALL.";
        return false;
      }
      enter(Mode::Climb, in, "Resumed: CLIMB.");
      return true;

    case Command::Climb:
      if (mode_ == Mode::Idle || mode_ == Mode::Lower) {
        enter(Mode::Climb, in, "CLIMB: pawl lifted, cam open, motor free.");
        return true;
      }
      if (mode_ == Mode::Fall) {
        msg_ = "After a FALL use RESUME.";
      } else if (mode_ == Mode::Fault) {
        msg_ = "In FAULT: press STOP first.";
      } else {
        msg_ = "Already climbing.";
      }
      return false;

    case Command::Lower:
      if (mode_ == Mode::Fault) {
        msg_ = "In FAULT: press STOP first.";
        return false;
      }
      if (mode_ == Mode::Lower) {
        msg_ = "Already lowering.";
        return false;
      }
      enter(Mode::Lower, in, "LOWER: pawl engaged, cam closed, motor off; cam PID starts.");
      return true;
  }
  return false;
}

Outputs Controller::update(const Inputs& in) {
  const float dt = (in.nowMs - lastMs_) / 1000.0f;
  lastMs_ = in.nowMs;

  switch (mode_) {
    case Mode::Idle:
    case Mode::Fall:
    case Mode::Fault:
      out_ = {0.0f, 0.0f, 0.0f};
      break;

    case Mode::Climb:
      out_ = {1.0f, 1.0f, 0.0f};
      if (in.encCount < restCount_) restCount_ = in.encCount;  // rope taken back
      if (in.encCount - restCount_ >= p_.feedTriggerCounts) {
        enter(Mode::Feed, in, "Rope pulled out: FEED.");
      }
      break;

    case Mode::Feed: {
      out_ = {1.0f, 1.0f, p_.feedDuty};
      if (in.encCount >= feedTarget_) {
        enter(Mode::Climb, in, "Feed done: back to CLIMB.");
        break;
      }
      if (in.encCount > feedBest_) {
        feedBest_ = in.encCount;
        feedProgressMs_ = in.nowMs;
      }
      if (in.encCount < feedStart_ - p_.feedTriggerCounts) {
        fault(in, "FAULT: encoder counts DOWN while feeding (motor direction?).");
      } else if (in.nowMs - feedProgressMs_ >= p_.feedStallMs) {
        fault(in, "FAULT: no encoder progress while feeding (stalled / encoder?).");
      } else if (in.nowMs - enteredMs_ >= p_.feedTimeoutMs) {
        fault(in, "FAULT: feed took too long.");
      }
      break;
    }

    case Mode::Lower:
      out_.pawlLift = 0.0f;
      out_.motorDuty = 0.0f;
      if (!pidOn_) {
        out_.camOpen = 0.0f;
        if (in.nowMs - enteredMs_ >= p_.lowerSettleMs) {
          pidOn_ = true;
          pid_.reset();
        }
      } else {
        const float u = pid_.update(setpointN_, in.tensionN, dt);
        out_.camOpen = u * p_.camLowerMax;
      }
      break;
  }
  return out_;
}

}  // namespace logic
