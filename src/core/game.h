#pragma once

#include <stdint.h>

#include "pieces.h"

// The falling piece. x, y is the top-left of its 4x4 box, in board cells.
// piece is None when nothing is falling (rows flashing, or game over).
struct Active {
  Piece piece;
  uint8_t rot;
  int x, y;
};

enum GameEvent : uint32_t {
  EvMove = 1,
  EvRotate = 2,
  EvLock = 4,
  EvClear = 8,
  EvLevelUp = 16,
  EvOver = 32
};

// The rules of the game. Row 0 is the top. Time only passes in tick().
class Game {
 public:
  static const int W = 10, H = 20;

  void start(uint32_t seed);
  void tick(uint32_t dtMs);

  bool move(int dx);          // -1 or +1; false if blocked
  bool rotateCw();            // false if no position fits
  void setSoftDrop(bool on);  // 50 ms per row, or normal speed if faster
  void hardDrop();            // lands and locks at once

  Piece cell(int x, int y) const;  // locked cells only
  Active active() const { return active_; }
  Piece next() const { return next_; }
  uint32_t score() const { return score_; }
  int level() const { return lines_ / 10 + 1; }
  int lines() const { return lines_; }
  uint32_t clearingRows() const { return clearing_; }  // bit n = row n is flashing
  bool over() const { return over_; }
  uint32_t takeEvents();  // returns and resets events

  // For tests only
  void setCell(int x, int y, Piece p);
  void setActive(Active a);

 private:
  bool fits(const Active& a) const;
  bool grounded() const;
  uint32_t rowMs() const;
  void adjusted(const Active& to, bool wasGrounded, uint32_t event);
  void lock();
  int findFullRows();
  void removeRows();
  void spawn();
  Piece draw();
  uint32_t random(uint32_t limit);

  Piece cells_[H][W] = {};
  Active active_ = {};
  Piece next_ = Piece::None;
  Piece bag_[7] = {};
  int bagLeft_ = 0;
  uint32_t rng_ = 0;

  uint32_t fallMs_ = 0;  // time since the piece last fell a row
  uint32_t lockMs_ = 0;  // time spent resting on something
  uint32_t flashMs_ = 0;  // time full rows have been flashing
  int lockRestarts_ = 0;
  bool softDrop_ = false;

  uint32_t score_ = 0;
  int lines_ = 0;
  uint32_t clearing_ = 0;
  uint32_t events_ = 0;
  bool over_ = false;
};
