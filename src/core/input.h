#pragma once

#include <stdint.h>

// What the controller is doing right now. No hardware code in src/core.
struct PadState {
  bool connected, left, right, down, a, b, menu;
};

// What the player asked for in this update.
struct Actions {
  int dx;  // columns to move: negative is left. More than 1 after a slow frame.
  bool softDrop, rotate, drop, menu, confirm;  // rotate and confirm are both A
};

// Turns held buttons into single presses and repeated moves.
class Input {
 public:
  Actions update(const PadState& p, uint32_t dtMs);
  void reset();  // ignore held buttons until each is released

 private:
  enum Button { Left, Right, Down, A, B, Menu, kButtons };

  bool down_[kButtons] = {};     // counted as held
  bool ignored_[kButtons] = {};  // held since before a reset
  int direction_ = 0;
  uint32_t untilRepeat_ = 0;
};
