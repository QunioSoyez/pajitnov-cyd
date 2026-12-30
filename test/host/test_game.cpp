#include <cstdio>
#include <cstdlib>

#include "core/game.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s line %d: %s\n", __func__, __LINE__, #x); failed++; } } while (0)

static const Piece kAll[] = {Piece::O, Piece::I, Piece::S, Piece::Z, Piece::L, Piece::J, Piece::T};

// A game with an empty board. The first piece is replaced by the tests.
static Game newGame(uint32_t seed = 1) {
  Game g;
  g.start(seed);
  return g;
}

static void wipe(Game& g) {
  for (int y = 0; y < Game::H; y++)
    for (int x = 0; x < Game::W; x++) g.setCell(x, y, Piece::None);
}

static int count(const Game& g) {
  int n = 0;
  for (int y = 0; y < Game::H; y++)
    for (int x = 0; x < Game::W; x++) n += g.cell(x, y) != Piece::None;
  return n;
}

// Every cell of the falling piece is on the board and on an empty cell.
static bool clearOfEverything(const Game& g) {
  const Active a = g.active();
  for (int y = 0; y < 4; y++)
    for (int x = 0; x < 4; x++) {
      if (!pieceCell(a.piece, a.rot, x, y)) continue;
      const int bx = a.x + x, by = a.y + y;
      if (bx < 0 || bx >= Game::W || by < 0 || by >= Game::H) return false;
      if (g.cell(bx, by) != Piece::None) return false;
    }
  return true;
}

static bool same(const Active& a, const Active& b) {
  return a.piece == b.piece && a.rot == b.rot && a.x == b.x && a.y == b.y;
}

// A flat O resting on the floor in columns 4 and 5.
static void restO(Game& g) { g.setActive({Piece::O, 0, 3, Game::H - 2}); }

// --- Pieces ---

static void shapes() {
  for (Piece p : kAll) {
    for (int r = 0; r < 4; r++) {
      int n = 0;
      for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++) {
          n += pieceCell(p, r, x, y);
          CHECK(pieceCell(p, r + 4, x, y) == pieceCell(p, r, x, y));
        }
      CHECK(n == 4);
    }
  }
  CHECK(!pieceCell(Piece::None, 0, 1, 1));
}

static void turnsAreClockwise() {
  // T starts pointing up. One turn points it right, then down, then left.
  CHECK(pieceCell(Piece::T, 0, 1, 0) && !pieceCell(Piece::T, 0, 1, 2));
  CHECK(pieceCell(Piece::T, 1, 2, 1) && !pieceCell(Piece::T, 1, 0, 1));
  CHECK(pieceCell(Piece::T, 2, 1, 2) && !pieceCell(Piece::T, 2, 1, 0));
  CHECK(pieceCell(Piece::T, 3, 0, 1) && !pieceCell(Piece::T, 3, 2, 1));
}

static void lAndJAreNotSwapped() {
  // Lying flat with the bump up: L has it on the right, J on the left.
  CHECK(pieceCell(Piece::L, 0, 2, 0) && pieceCell(Piece::J, 0, 0, 0));
  // S has its top half on the right, Z on the left.
  CHECK(pieceCell(Piece::S, 0, 2, 0) && pieceCell(Piece::Z, 0, 0, 0));
}

static void dealsShuffledSets() {
  Game g = newGame(42), again = newGame(42);
  for (int set = 0; set < 3; set++) {
    int seen = 0;
    for (int i = 0; i < 7; i++) {
      const Piece p = g.active().piece, next = g.next();
      CHECK(p != Piece::None);
      CHECK(p == again.active().piece);
      seen |= 1 << (int)p;
      g.hardDrop();
      again.hardDrop();
      wipe(g);
      wipe(again);
      CHECK(g.active().piece == next);
    }
    CHECK(seen == 0xFE);
  }
}

static void seedsGiveDifferentOrders() {
  int different = 0;
  for (uint32_t seed = 0; seed < 50; seed++) {
    Game a = newGame(seed), b = newGame(seed + 1);
    different += a.active().piece != b.active().piece || a.next() != b.next();
  }
  CHECK(different > 35);
}

static void startsAtTopCenter() {
  Game g = newGame();
  CHECK(g.active().x == 3 && g.active().y == 0 && g.active().rot == 0);
  CHECK(clearOfEverything(g));
  CHECK(g.score() == 0 && g.level() == 1 && g.lines() == 0 && !g.over());
}

// --- Moving and turning ---

static void moveStopsAtWalls() {
  Game g = newGame();
  g.setActive({Piece::O, 0, 3, 5});
  g.takeEvents();
  for (int i = 0; i < 4; i++) CHECK(g.move(-1));
  CHECK(g.takeEvents() == EvMove);
  CHECK(!g.move(-1));
  CHECK(g.takeEvents() == 0);
  CHECK(g.active().x == -1);  // O fills box columns 1 and 2
  for (int i = 0; i < 8; i++) CHECK(g.move(1));
  CHECK(!g.move(1));
  CHECK(g.active().x == 7);
}

static void moveStopsAtStack() {
  Game g = newGame();
  g.setActive({Piece::O, 0, 3, 5});
  g.setCell(3, 6, Piece::T);
  CHECK(!g.move(-1));
  CHECK(g.active().x == 3);
}

static void rotateShiftsOffWalls() {
  // The upright I sits in box column 2 (rot 1) or 1 (rot 3).
  const struct { int rot, x, endX; } cases[] = {{1, -2, 0}, {3, -1, 0}, {1, 7, 6}, {3, 8, 6}};
  for (auto& c : cases) {
    Game g = newGame();
    g.setActive({Piece::I, (uint8_t)c.rot, c.x, 5});
    CHECK(clearOfEverything(g));
    g.takeEvents();
    CHECK(g.rotateCw());
    CHECK(g.takeEvents() == EvRotate);
    CHECK(g.active().rot == (c.rot + 1) % 4);
    CHECK(g.active().x == c.endX && g.active().y == 5);
    CHECK(clearOfEverything(g));
  }
}

static void rotateTriesOffsetsInOrder() {
  // T pointing up at x=3, y=10, turning to point right. The turned piece needs
  // box cells (1,0) (1,1) (2,1) (1,2). Block one offset after another through
  // the bottom cell, which is in column 4 + offset, row 12.
  const int order[] = {0, -1, 1, -2, 2};
  Game g = newGame();
  for (int offset : order) {
    g.setActive({Piece::T, 0, 3, 10});
    CHECK(g.rotateCw());
    CHECK(g.active().x == 3 + offset && g.active().rot == 1);
    CHECK(clearOfEverything(g));
    g.setCell(4 + offset, 12, Piece::O);
  }
  // Now every offset is blocked.
  const Active before = {Piece::T, 0, 3, 10};
  g.setActive(before);
  g.takeEvents();
  CHECK(!g.rotateCw());
  CHECK(same(g.active(), before));
  CHECK(g.takeEvents() == 0);
}

// --- Falling and locking ---

static void fallsEvery800ms() {
  Game g = newGame();
  g.setActive({Piece::T, 0, 3, 0});
  g.tick(799);
  CHECK(g.active().y == 0);
  g.tick(1);
  CHECK(g.active().y == 1);
  for (int i = 0; i < 160; i++) g.tick(5);
  CHECK(g.active().y == 2);
}

static void softDropIsFaster() {
  Game g = newGame();
  g.setActive({Piece::T, 0, 3, 0});
  g.setSoftDrop(true);
  g.tick(49);
  CHECK(g.active().y == 0);
  g.tick(1);
  CHECK(g.active().y == 1);
  g.tick(100);
  CHECK(g.active().y == 3);
  g.setSoftDrop(false);
  g.tick(799);
  CHECK(g.active().y == 3);
}

static void slowFrameStopsOnStack() {
  Game g = newGame();
  g.setCell(4, 8, Piece::T);
  g.setActive({Piece::O, 0, 3, 0});  // 6 rows to fall = 4800 ms
  g.tick(5000);
  CHECK(same(g.active(), {Piece::O, 0, 3, 6}));
  CHECK(clearOfEverything(g));
  CHECK(count(g) == 1);
}

static void hugeTickNeverOverlaps() {
  Game g = newGame();
  g.setActive({Piece::O, 0, 3, 0});
  g.tick(18 * 800 + 500);  // lands on the floor and locks
  CHECK(count(g) == 4);
  CHECK(g.cell(4, 18) == Piece::O && g.cell(5, 19) == Piece::O);
  CHECK(g.active().y == 0);
  g.tick(10 * 60 * 1000);
  CHECK(g.over());
  CHECK(count(g) % 2 == 0);
}

static void locksAfterHalfASecond() {
  Game g = newGame();
  restO(g);
  g.takeEvents();
  g.tick(499);
  CHECK(count(g) == 0);
  g.tick(1);
  CHECK(count(g) == 4);
  CHECK(g.takeEvents() == EvLock);
  CHECK(g.active().y == 0);
}

static void movesRestartTheLockTimerTenTimes() {
  Game g = newGame();
  restO(g);
  for (int i = 0; i < 10; i++) {
    g.tick(499);
    CHECK(g.move(i % 2 ? 1 : -1));
  }
  g.tick(499);
  CHECK(count(g) == 0);
  CHECK(g.move(-1));  // still moves, but no longer buys time
  g.tick(1);
  CHECK(count(g) == 4);
}

static void turnsRestartTheLockTimer() {
  Game g = newGame();
  restO(g);
  g.tick(499);
  CHECK(g.rotateCw());
  g.tick(499);
  CHECK(count(g) == 0);
  g.tick(1);
  CHECK(count(g) == 4);
}

static void blockedMovesDoNotRestartTheLockTimer() {
  Game g = newGame();
  g.setActive({Piece::O, 0, -1, Game::H - 2});
  g.tick(499);
  CHECK(!g.move(-1));
  g.tick(1);
  CHECK(count(g) == 4);
}

static void movesInTheAirDoNotUseUpRestarts() {
  Game g = newGame();
  g.setActive({Piece::O, 0, 3, Game::H - 3});
  for (int i = 0; i < 20; i++) CHECK(g.move(i % 2 ? 1 : -1));
  g.tick(800);  // lands
  g.tick(499);
  CHECK(g.move(1));
  g.tick(499);
  CHECK(count(g) == 0);
}

static void slidingOffALedgeKeepsFalling() {
  Game g = newGame();
  g.setCell(5, 10, Piece::T);
  g.setActive({Piece::O, 0, 4, 8});  // columns 5 and 6, on the ledge
  g.tick(400);
  CHECK(g.move(1));  // columns 6 and 7, over nothing
  g.tick(800);
  CHECK(g.active().y == 9 && count(g) == 1);
  // It gets a full half second after landing again.
  g.tick(9 * 800 + 499);
  CHECK(g.active().y == 18 && count(g) == 1);
  g.tick(1);
  CHECK(count(g) == 5);
}

static void landingLowerGivesAFreshHalfSecond() {
  Game g = newGame();
  g.setCell(5, 10, Piece::T);
  g.setActive({Piece::O, 0, 4, 8});
  for (int i = 0; i < 10; i++) CHECK(g.move(i % 2 ? 1 : -1));  // use up the restarts
  g.tick(400);
  CHECK(g.move(1));  // off the ledge
  g.tick(10 * 800 + 499);
  CHECK(g.active().y == 18 && count(g) == 1);
  g.tick(1);
  CHECK(count(g) == 5);
}

static void hardDropLocksAtOnce() {
  Game g = newGame();
  g.setActive({Piece::O, 0, 3, 0});
  const Piece next = g.next();
  g.takeEvents();
  g.hardDrop();
  CHECK(g.cell(4, 18) == Piece::O && g.cell(5, 18) == Piece::O);
  CHECK(g.cell(4, 19) == Piece::O && g.cell(5, 19) == Piece::O);
  CHECK(count(g) == 4);
  CHECK(g.takeEvents() == EvLock);
  CHECK(same(g.active(), {next, 0, 3, 0}));
}

static void nextPieceGetsFreshTimers() {
  Game g = newGame();
  restO(g);
  for (int i = 0; i < 10; i++) CHECK(g.move(i % 2 ? 1 : -1));
  g.tick(400);
  // A shelf right under the top, so the next piece is resting as it appears.
  for (int x = 1; x < 9; x++) g.setCell(x, 2, Piece::S);
  g.hardDrop();
  CHECK(count(g) == 12);
  g.tick(499);
  CHECK(g.move(1));
  g.tick(499);
  CHECK(count(g) == 12);
  g.tick(1);
  CHECK(count(g) == 16);
}

static void blockedSpawnEndsTheGame() {
  Game g = newGame();
  for (int x = 3; x < 7; x++)
    for (int y = 0; y < 2; y++) g.setCell(x, y, Piece::S);
  g.setActive({Piece::O, 0, -1, 10});
  g.takeEvents();
  g.hardDrop();
  CHECK(g.over());
  CHECK(g.takeEvents() == (EvLock | EvOver));

  const int cells = count(g);
  const Active before = g.active();
  CHECK(!g.move(1) && !g.move(-1) && !g.rotateCw());
  g.hardDrop();
  g.tick(5000);
  CHECK(same(g.active(), before) && count(g) == cells && g.over());
  CHECK(g.takeEvents() == 0);

  g.start(7);
  CHECK(!g.over() && count(g) == 0 && g.active().piece != Piece::None);
}

// --- Clearing rows, score and levels ---

// Fills a row except for one column.
static void fillRow(Game& g, int y, int gap) {
  for (int x = 0; x < Game::W; x++) g.setCell(x, y, x == gap ? Piece::None : Piece::S);
}

// Clears the bottom n rows (1 to 4) with an upright I, on an otherwise empty
// board, and waits for the flash to end.
static void clearRows(Game& g, int n) {
  wipe(g);
  for (int i = 1; i <= n; i++) fillRow(g, Game::H - i, 0);
  g.setActive({Piece::I, 1, -2, 0});
  g.hardDrop();
  g.tick(200);
}

static void reachLevel(Game& g, int level) {
  for (int i = g.level(); i < level; i++) {
    clearRows(g, 4);
    clearRows(g, 4);
    clearRows(g, 2);
  }
  wipe(g);
}

static void scoresByRowsAtOnce() {
  const uint32_t points[] = {100, 300, 500, 800};
  for (int n = 1; n <= 4; n++) {
    Game g = newGame();
    clearRows(g, n);
    CHECK(g.score() == points[n - 1]);
    CHECK(g.lines() == n);
    CHECK(count(g) == 4 - n);  // what is left of the I
  }
}

static void noRowsNoPoints() {
  Game g = newGame();
  g.hardDrop();
  CHECK(g.score() == 0 && g.lines() == 0 && g.clearingRows() == 0);
}

static void scoreGrowsWithLevel() {
  Game g = newGame();
  reachLevel(g, 3);
  CHECK(g.level() == 3 && g.lines() == 20);
  const uint32_t before = g.score();
  clearRows(g, 1);
  CHECK(g.score() == before + 300);
}

static void scoreUsesTheLevelBeforeLevelUp() {
  Game g = newGame();
  clearRows(g, 4);
  clearRows(g, 4);
  CHECK(g.level() == 1);
  clearRows(g, 4);
  CHECK(g.level() == 2 && g.score() == 2400);
}

static void rowsAboveAGapDropByTheRightAmount() {
  Game g = newGame();
  fillRow(g, 17, 0);
  fillRow(g, 19, 0);
  g.setCell(5, 18, Piece::Z);  // the partial row between them
  g.setCell(7, 16, Piece::L);
  g.setCell(8, 3, Piece::J);
  g.setActive({Piece::I, 1, -2, 0});  // fills column 0, rows 16 to 19
  g.hardDrop();
  CHECK(g.clearingRows() == ((1u << 17) | (1u << 19)));
  g.tick(200);
  CHECK(g.lines() == 2 && g.score() == 300);
  CHECK(g.cell(5, 19) == Piece::Z && g.cell(0, 19) == Piece::I);
  CHECK(g.cell(7, 18) == Piece::L && g.cell(0, 18) == Piece::I);
  CHECK(g.cell(8, 5) == Piece::J);
  CHECK(count(g) == 5);
}

static void fullRowsFlashFirst() {
  Game g = newGame();
  fillRow(g, 19, 0);
  g.setActive({Piece::I, 1, -2, 0});
  const Piece next = g.next();
  g.takeEvents();
  g.hardDrop();
  CHECK(g.takeEvents() == (EvLock | EvClear));
  CHECK(g.clearingRows() == 1u << 19);
  CHECK(g.active().piece == Piece::None && g.next() == next);

  // Nothing can be played during the flash.
  CHECK(!g.move(1) && !g.rotateCw());
  g.hardDrop();
  CHECK(g.takeEvents() == 0);

  g.tick(199);
  CHECK(g.clearingRows() == 1u << 19 && g.cell(5, 19) == Piece::S);
  CHECK(g.active().piece == Piece::None);
  g.tick(1);
  CHECK(g.clearingRows() == 0 && g.cell(5, 19) == Piece::None);
  CHECK(same(g.active(), {next, 0, 3, 0}));
  CHECK(!g.over());
}

static void slowFrameCarriesOnAfterAFlash() {
  Game g = newGame();
  fillRow(g, 19, 0);
  g.setActive({Piece::I, 1, -2, 16});
  g.tick(500 + 200 + 800);  // lock, flash, then one row for the next piece
  CHECK(g.clearingRows() == 0 && g.active().y == 1);
  CHECK(count(g) == 3);
}

static void levelUpFiresOnce() {
  Game g = newGame();
  clearRows(g, 4);
  clearRows(g, 4);
  clearRows(g, 1);
  CHECK(g.lines() == 9 && g.level() == 1);
  CHECK(!(g.takeEvents() & EvLevelUp));
  clearRows(g, 2);
  CHECK(g.lines() == 11 && g.level() == 2);
  CHECK(g.takeEvents() & EvLevelUp);
  clearRows(g, 1);
  CHECK(g.level() == 2);
  CHECK(!(g.takeEvents() & EvLevelUp));
}

static void levelsFallFaster() {
  const struct { int level; uint32_t ms; } speeds[] = {
      {1, 800}, {2, 730}, {3, 660}, {11, 100}, {12, 80}, {13, 80}, {30, 80}};
  Game g = newGame();
  for (auto& s : speeds) {
    reachLevel(g, s.level);
    CHECK(g.level() == s.level);
    g.setSoftDrop(false);
    g.setActive({Piece::T, 0, 3, 0});
    g.tick(s.ms - 1);
    CHECK(g.active().y == 0);
    g.tick(1);
    CHECK(g.active().y == 1);
    // Soft drop is never slower than normal.
    g.setSoftDrop(true);
    g.tick(50);
    CHECK(g.active().y == 2);
  }
}

static void startResetsTheScore() {
  Game g = newGame();
  reachLevel(g, 2);
  fillRow(g, 19, 0);
  g.setActive({Piece::I, 1, -2, 0});
  g.hardDrop();  // restarted in the middle of a flash
  g.start(3);
  CHECK(g.score() == 0 && g.lines() == 0 && g.level() == 1);
  CHECK(g.clearingRows() == 0 && count(g) == 0 && g.takeEvents() == 0);
  CHECK(g.active().piece != Piece::None);
}

static void idleBeforeStart() {
  Game g;
  g.tick(5000);
  g.hardDrop();
  CHECK(!g.move(1) && !g.rotateCw() && !g.over() && count(g) == 0);
}

static void randomPlayNeverOverlaps() {
  srand(1);
  int games = 0;
  Game g = newGame();
  for (int i = 0; i < 200000; i++) {
    switch (rand() % 8) {
      case 0: case 1: g.move(-1); break;
      case 2: case 3: g.move(1); break;
      case 4: g.rotateCw(); break;
      case 5: g.setSoftDrop(rand() % 2); break;
      case 6: if (rand() % 6 == 0) g.hardDrop(); break;
      default: g.tick(rand() % 400); break;
    }
    if (!clearOfEverything(g)) { CHECK(!"overlap"); return; }
    if (g.over()) { g.start(i); games++; }
  }
  CHECK(games > 10);
}

int main() {
  shapes();
  turnsAreClockwise();
  lAndJAreNotSwapped();
  dealsShuffledSets();
  seedsGiveDifferentOrders();
  startsAtTopCenter();
  moveStopsAtWalls();
  moveStopsAtStack();
  rotateShiftsOffWalls();
  rotateTriesOffsetsInOrder();
  fallsEvery800ms();
  softDropIsFaster();
  slowFrameStopsOnStack();
  hugeTickNeverOverlaps();
  locksAfterHalfASecond();
  movesRestartTheLockTimerTenTimes();
  turnsRestartTheLockTimer();
  blockedMovesDoNotRestartTheLockTimer();
  movesInTheAirDoNotUseUpRestarts();
  slidingOffALedgeKeepsFalling();
  landingLowerGivesAFreshHalfSecond();
  hardDropLocksAtOnce();
  nextPieceGetsFreshTimers();
  blockedSpawnEndsTheGame();
  scoresByRowsAtOnce();
  noRowsNoPoints();
  scoreGrowsWithLevel();
  scoreUsesTheLevelBeforeLevelUp();
  rowsAboveAGapDropByTheRightAmount();
  fullRowsFlashFirst();
  slowFrameCarriesOnAfterAFlash();
  levelUpFiresOnce();
  levelsFallFaster();
  startResetsTheScore();
  idleBeforeStart();
  randomPlayNeverOverlaps();

  printf(failed ? "%d FAILED\n" : "game: all passed\n", failed);
  return failed != 0;
}
