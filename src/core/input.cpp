#include "input.h"

static const uint32_t kFirstRepeatMs = 170;
static const uint32_t kRepeatMs = 50;

Actions Input::update(const PadState& p, uint32_t dtMs) {
  const bool raw[kButtons] = {p.left, p.right, p.down, p.a, p.b, p.menu};
  bool pressed[kButtons];  // went down in this update
  for (int i = 0; i < kButtons; i++) {
    if (!raw[i]) ignored_[i] = false;
    const bool down = raw[i] && !ignored_[i];
    pressed[i] = down && !down_[i];
    down_[i] = down;
  }

  Actions out = {};
  out.softDrop = down_[Down];
  out.rotate = out.confirm = pressed[A];
  out.drop = pressed[B];
  out.menu = pressed[Menu];

  // Left and right together cancel out.
  const int direction = (int)down_[Right] - (int)down_[Left];
  if (direction != direction_) {
    direction_ = direction;
    untilRepeat_ = kFirstRepeatMs;
    out.dx = direction;
  } else if (direction != 0) {
    while (dtMs >= untilRepeat_) {
      dtMs -= untilRepeat_;
      untilRepeat_ = kRepeatMs;
      out.dx += direction;
    }
    untilRepeat_ -= dtMs;
  }
  return out;
}

void Input::reset() {
  for (int i = 0; i < kButtons; i++) {
    down_[i] = false;
    ignored_[i] = true;
  }
  direction_ = 0;
}
