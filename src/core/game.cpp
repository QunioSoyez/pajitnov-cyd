#include "game.h"

static const uint32_t kSoftDropMs = 50;
static const uint32_t kLockMs = 500;
static const int kLockRestarts = 10;
static const uint32_t kFlashMs = 200;

void Game::start(uint32_t seed) {
  *this = Game();
  rng_ = seed;
  next_ = draw();
  spawn();
}

void Game::tick(uint32_t dtMs) {
  // Works through the time one event at a time, so a slow frame plays out
  // exactly like many fast ones.
  while (dtMs > 0 && (clearing_ != 0 || active_.piece != Piece::None)) {
    const bool flashing = clearing_ != 0;
    const bool resting = !flashing && grounded();
    uint32_t& timer = flashing ? flashMs_ : resting ? lockMs_ : fallMs_;
    const uint32_t limit = flashing ? kFlashMs : resting ? kLockMs : rowMs();
    const uint32_t left = limit > timer ? limit - timer : 0;
    if (dtMs < left) {
      timer += dtMs;
      return;
    }
    dtMs -= left;
    if (flashing) {
      removeRows();
      spawn();
    } else if (resting) {
      lock();
    } else {
      active_.y++;
      fallMs_ = 0;
      lockMs_ = 0;
    }
  }
}

bool Game::move(int dx) {
  Active to = active_;
  to.x += dx;
  if (!fits(to)) return false;
  adjusted(to, grounded(), EvMove);
  return true;
}

bool Game::rotateCw() {
  static const int kOffsets[] = {0, -1, 1, -2, 2};
  for (int offset : kOffsets) {
    Active to = active_;
    to.rot = (to.rot + 1) % 4;
    to.x += offset;
    if (!fits(to)) continue;
    adjusted(to, grounded(), EvRotate);
    return true;
  }
  return false;
}

void Game::setSoftDrop(bool on) { softDrop_ = on; }

void Game::hardDrop() {
  if (active_.piece == Piece::None) return;
  while (!grounded()) active_.y++;
  lock();
}

Piece Game::cell(int x, int y) const { return cells_[y][x]; }

uint32_t Game::takeEvents() {
  const uint32_t events = events_;
  events_ = 0;
  return events;
}

void Game::setCell(int x, int y, Piece p) { cells_[y][x] = p; }

void Game::setActive(Active a) {
  active_ = a;
  fallMs_ = 0;
  lockMs_ = 0;
  lockRestarts_ = 0;
}

// False when there is no piece at all.
bool Game::fits(const Active& a) const {
  if (a.piece == Piece::None) return false;
  for (int y = 0; y < 4; y++) {
    for (int x = 0; x < 4; x++) {
      if (!pieceCell(a.piece, a.rot, x, y)) continue;
      const int bx = a.x + x, by = a.y + y;
      if (bx < 0 || bx >= W || by < 0 || by >= H) return false;
      if (cells_[by][bx] != Piece::None) return false;
    }
  }
  return true;
}

bool Game::grounded() const {
  Active below = active_;
  below.y++;
  return !fits(below);
}

uint32_t Game::rowMs() const {
  // 800 ms at level 1, 70 less per level, never under 80.
  const uint32_t normal = level() < 12 ? 870 - 70 * level() : 80;
  return softDrop_ && normal > kSoftDropMs ? kSoftDropMs : normal;
}

// The player moved or turned the piece. If it was resting, that buys more time.
void Game::adjusted(const Active& to, bool wasGrounded, uint32_t event) {
  active_ = to;
  events_ |= event;
  if (wasGrounded && lockRestarts_ < kLockRestarts) {
    lockRestarts_++;
    lockMs_ = 0;
  }
}

void Game::lock() {
  for (int y = 0; y < 4; y++) {
    for (int x = 0; x < 4; x++) {
      if (pieceCell(active_.piece, active_.rot, x, y)) {
        cells_[active_.y + y][active_.x + x] = active_.piece;
      }
    }
  }
  events_ |= EvLock;

  const int rows = findFullRows();
  if (rows == 0) {
    spawn();
    return;
  }
  static const uint32_t kPoints[] = {0, 100, 300, 500, 800};
  const int levelBefore = level();
  score_ += kPoints[rows] * levelBefore;
  lines_ += rows;
  events_ |= EvClear;
  if (level() > levelBefore) events_ |= EvLevelUp;
  // The next piece waits until the rows have flashed.
  active_.piece = Piece::None;
  flashMs_ = 0;
}

// Marks the full rows and returns how many there are.
int Game::findFullRows() {
  int rows = 0;
  for (int y = 0; y < H; y++) {
    int filled = 0;
    for (int x = 0; x < W; x++) filled += cells_[y][x] != Piece::None;
    if (filled < W) continue;
    clearing_ |= 1u << y;
    rows++;
  }
  return rows;
}

// Takes out the flashing rows and moves everything above them down.
void Game::removeRows() {
  int to = H - 1;
  for (int from = H - 1; from >= 0; from--) {
    if (clearing_ & (1u << from)) continue;
    for (int x = 0; x < W; x++) cells_[to][x] = cells_[from][x];
    to--;
  }
  for (; to >= 0; to--) {
    for (int x = 0; x < W; x++) cells_[to][x] = Piece::None;
  }
  clearing_ = 0;
}

void Game::spawn() {
  setActive({next_, 0, 3, 0});
  if (!fits(active_)) {
    active_.piece = Piece::None;
    over_ = true;
    events_ |= EvOver;
    return;
  }
  next_ = draw();
}

// Deals all seven pieces in random order before repeating any.
Piece Game::draw() {
  if (bagLeft_ == 0) {
    for (int i = 0; i < 7; i++) bag_[i] = (Piece)(i + 1);
    bagLeft_ = 7;
  }
  const int pick = random(bagLeft_);
  const Piece p = bag_[pick];
  bag_[pick] = bag_[--bagLeft_];
  return p;
}

uint32_t Game::random(uint32_t limit) {
  rng_ = rng_ * 1664525u + 1013904223u;
  return (rng_ >> 16) % limit;
}
