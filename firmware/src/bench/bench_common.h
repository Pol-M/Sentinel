// Helpers shared by the bench test programs (serial line input).
#pragma once

#include <Arduino.h>

// Non-blocking line reader: returns true once a full line has been received.
class LineReader {
 public:
  bool poll() {
    while (Serial.available() > 0) {
      const char c = static_cast<char>(Serial.read());
      if (c == '\r' || c == '\n') {
        if (len_ == 0) {
          // Empty line still counts (used as "stop" in some benches),
          // but ignore the LF that follows a CR.
          if (c == '\n' && lastWasCr_) {
            lastWasCr_ = false;
            continue;
          }
          lastWasCr_ = (c == '\r');
          line_[0] = '\0';
          return true;
        }
        lastWasCr_ = (c == '\r');
        line_[len_] = '\0';
        len_ = 0;
        return true;
      }
      lastWasCr_ = false;
      if (len_ < sizeof(line_) - 1) line_[len_++] = c;
    }
    return false;
  }
  const char* line() const { return line_; }

 private:
  char line_[64] = {0};
  size_t len_ = 0;
  bool lastWasCr_ = false;
};
