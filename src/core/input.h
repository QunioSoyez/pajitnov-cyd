#pragma once

// What the controller is doing right now. No hardware code in src/core.
struct PadState {
  bool connected, left, right, down, a, b, menu;
};
