// AnsiScreen - terminal screen helper (ANSI codes) for the bench testers
// and the main program console.
//
// Why: at 115200 baud the serial link carries only ~11 kB/s. Re-sending a
// whole panel (~1.5 kB) several times a second saturates it, the program
// blocks inside Serial writes and the terminal falls behind or looks
// frozen. This helper remembers what each row shows and only re-sends the
// rows whose text changed. Serial also gets a bigger TX buffer so short
// bursts do not block the loop.
#pragma once

#include <Arduino.h>
#include <string.h>

namespace ansi {

// Call instead of Serial.begin(): the TX buffer size must be set before.
inline void beginSerial(unsigned long baud) {
  Serial.setTxBufferSize(4096);
  Serial.begin(baud);
}

class Screen {
 public:
  static constexpr uint8_t kRows = 48;
  static constexpr uint16_t kCols = 200;

  // Clears the terminal. Static text is printed by the caller afterwards.
  void clear() {
    Serial.print(F("\x1b[2J\x1b[H"));
    for (auto& r : cache_) r[0] = '\0';  // terminal rows are now empty
  }

  // Forces every row to be re-sent at the next line() call (repairs a
  // terminal that missed or garbled something), without clearing.
  void invalidate() {
    for (auto& r : cache_) {
      r[0] = '\x01';
      r[1] = '\0';
    }
  }

  // Writes `text` on terminal row `row` (1-based) if it changed.
  void line(uint8_t row, const char* text) {
    if (row >= kRows) return;
    char* c = cache_[row];
    if (strncmp(c, text, kCols - 1) == 0) return;
    Serial.printf("\x1b[%u;1H%s\x1b[K", row, text);
    strncpy(c, text, kCols - 1);
    c[kCols - 1] = '\0';
    wrote_ = true;
  }

  // Parks the cursor below the panel, only if something was written.
  void park(uint8_t row) {
    if (!wrote_) return;
    Serial.printf("\x1b[%u;1H", row);
    wrote_ = false;
  }

 private:
  char cache_[kRows][kCols] = {};
  bool wrote_ = false;
};

}  // namespace ansi
