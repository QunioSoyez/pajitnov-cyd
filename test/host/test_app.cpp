#include <cstdio>
#include <initializer_list>

#include "core/app.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s line %d: %s\n", __func__, __LINE__, #x); failed++; } } while (0)

static const PadState kOff = {};

// A connected pad holding the named buttons: l r d a b m
static PadState pad(const char* held = "") {
  PadState p = {};
  p.connected = true;
  for (; *held; held++) {
    if (*held == 'l') p.left = true;
    if (*held == 'r') p.right = true;
    if (*held == 'd') p.down = true;
    if (*held == 'a') p.a = true;
    if (*held == 'b') p.b = true;
    if (*held == 'm') p.menu = true;
  }
  return p;
}

// --- Button timing ---

// Total columns moved over ms, one update per millisecond.
static int slide(Input& in, const PadState& p, int ms) {
  int total = 0;
  for (int i = 0; i < ms; i++) total += in.update(p, 1).dx;
  return total;
}

static void holdToSlide() {
  Input in;
  CHECK(in.update(pad("r"), 5).dx == 1);
  CHECK(slide(in, pad("r"), 169) == 0);
  CHECK(slide(in, pad("r"), 1) == 1);
  CHECK(slide(in, pad("r"), 49) == 0);
  CHECK(slide(in, pad("r"), 1) == 1);
  CHECK(slide(in, pad("r"), 500) == 10);
  CHECK(slide(in, pad(), 500) == 0);
  CHECK(in.update(pad("l"), 5).dx == -1);  // a new press moves at once
  CHECK(slide(in, pad("l"), 169) == 0);
  CHECK(slide(in, pad("l"), 1) == -1);
}

static void slowFramesSlideAsFar() {
  Input in;
  in.update(pad("l"), 5);
  CHECK(in.update(pad("l"), 100).dx == 0);
  CHECK(in.update(pad("l"), 100).dx == -1);  // 200 ms: the move at 170
  CHECK(in.update(pad("l"), 100).dx == -2);  // 300 ms: 220 and 270
}

static void bothDirectionsCancel() {
  Input in;
  CHECK(slide(in, pad("lr"), 1000) == 0);
  CHECK(in.update(pad("r"), 1).dx == 1);
  CHECK(slide(in, pad("lr"), 1000) == 0);
}

static void switchingDirectionStartsOver() {
  Input in;
  slide(in, pad("r"), 400);
  CHECK(in.update(pad("l"), 1).dx == -1);
  CHECK(slide(in, pad("l"), 169) == 0);
}

static void buttonsActOncePerPress() {
  Input in;
  Actions a = in.update(pad("abm"), 5);
  CHECK(a.rotate && a.confirm && a.drop && a.menu);
  for (int i = 0; i < 100; i++) {
    a = in.update(pad("abm"), 5);
    CHECK(!a.rotate && !a.confirm && !a.drop && !a.menu);
  }
  in.update(pad(), 5);
  CHECK(in.update(pad("a"), 5).rotate);
  CHECK(in.update(pad("ab"), 5).drop);
}

static void softDropWhileHeld() {
  Input in;
  CHECK(in.update(pad("d"), 5).softDrop);
  CHECK(in.update(pad("d"), 5).softDrop);
  CHECK(!in.update(pad(), 5).softDrop);
}

static void resetIgnoresHeldButtons() {
  Input in;
  in.update(pad("lda"), 5);
  in.reset();
  for (int i = 0; i < 100; i++) {
    const Actions a = in.update(pad("lda"), 5);
    CHECK(a.dx == 0 && !a.softDrop && !a.rotate);
  }
  // Each button comes back by itself once released.
  CHECK(in.update(pad("ld"), 5).dx == 0);
  Actions a = in.update(pad("lda"), 5);
  CHECK(a.rotate && a.dx == 0 && !a.softDrop);
  in.update(pad("a"), 5);
  a = in.update(pad("lda"), 5);
  CHECK(a.dx == -1 && a.softDrop && !a.rotate);
}

// --- Screens ---

static void press(App& app, const char* button, uint32_t seed = 1) {
  app.update(pad(), 0, seed);
  app.update(pad(button), 0, seed);
  app.update(pad(), 0, seed);
}

static App playing(uint32_t best = 0) {
  App app(best);
  app.update(pad(), 5, 1);
  press(app, "a");
  return app;
}

// Drops pieces until the game ends. Clears no rows, so it scores nothing.
static void loseGame(App& app) {
  for (int i = 0; i < 200 && app.screen() == Screen::Playing; i++) press(app, "b");
}

// Both play with a simple search until a row is cleared. The first then loses.
static uint32_t scoreThenLose(App& app);
static void scoreARow(App& app);

static bool samePiece(const Active& a, const Active& b) {
  return a.piece == b.piece && a.rot == b.rot && a.x == b.x && a.y == b.y;
}

static bool sameGame(const Game& a, const Game& b) {
  for (int y = 0; y < Game::H; y++)
    for (int x = 0; x < Game::W; x++)
      if (a.cell(x, y) != b.cell(x, y)) return false;
  return samePiece(a.active(), b.active()) && a.score() == b.score() && a.next() == b.next();
}

static void connectThenTitle() {
  App app(1234);
  CHECK(app.screen() == Screen::Connect);
  app.update(kOff, 5000, 1);
  CHECK(app.screen() == Screen::Connect);
  app.update(pad(), 5, 1);
  CHECK(app.screen() == Screen::Title);
  CHECK(app.best() == 1234 && !app.newBest());
}

static void knowsIfTheControllerIsConnected() {
  App app(0);
  CHECK(!app.connected());
  app.update(kOff, 5, 1);
  CHECK(!app.connected());
  app.update(pad(), 5, 1);
  CHECK(app.connected());
  press(app, "a");
  press(app, "m");
  CHECK(app.screen() == Screen::Paused && app.connected());
  app.update(kOff, 5, 1);
  CHECK(app.screen() == Screen::Paused && !app.connected());
  app.update(pad(), 5, 1);
  CHECK(app.screen() == Screen::Paused && app.connected());
}

static void aHeldWhileConnectingDoesNothing() {
  App app(0);
  for (int i = 0; i < 10; i++) app.update(pad("a"), 5, 1);
  CHECK(app.screen() == Screen::Title);
}

static void startPressDoesNotRotate() {
  App app(0);
  app.update(pad(), 5, 1);
  // Find a seed whose first piece is not the square, so a turn would show.
  uint32_t seed = 1;
  for (Game g; ; seed++) {
    g.start(seed);
    if (g.active().piece != Piece::O) break;
  }
  app.update(pad(), 5, seed);
  for (int i = 0; i < 20; i++) app.update(pad("a"), 5, seed);
  CHECK(app.screen() == Screen::Playing);
  CHECK(app.game().active().piece != Piece::None && app.game().active().rot == 0);
  app.update(pad(), 5, seed);
  app.update(pad("a"), 5, seed);
  CHECK(app.game().active().rot == 1);
}

static void seedPicksTheGame() {
  App app(0);
  app.update(pad(), 5, 99);
  press(app, "a", 7);
  Game g;
  g.start(7);
  CHECK(sameGame(app.game(), g));
}

static void buttonsReachTheGame() {
  App app = playing();
  const Active start = app.game().active();
  app.update(pad("l"), 0, 1);
  CHECK(app.game().active().x == start.x - 1);
  app.update(pad("r"), 0, 1);
  CHECK(app.game().active().x == start.x);
  app.update(pad(), 0, 1);
  app.takeEvents();
  app.update(pad("d"), 50, 1);
  CHECK(app.game().active().y == start.y + 1);
  app.update(pad(), 750, 1);
  CHECK(app.game().active().y == start.y + 1);
  press(app, "b");
  CHECK(app.game().active().y == 0);
  CHECK(app.takeEvents() == EvLock);
  CHECK(app.takeEvents() == 0);
}

static void slowFrameMovesEveryColumn() {
  App app = playing();
  const int x = app.game().active().x;
  app.update(pad("r"), 0, 1);
  app.update(pad("r"), 220, 1);  // the moves at 170 and 220
  CHECK(app.game().active().x == x + 3);
}

static void menuPausesAndResumes() {
  App app = playing();
  app.update(pad(), 300, 1);
  const Game before = app.game();
  press(app, "m");
  CHECK(app.screen() == Screen::Paused);
  app.update(pad("lad"), 60000, 1);
  app.update(pad(), 60000, 1);
  CHECK(app.screen() == Screen::Paused && sameGame(app.game(), before));
  press(app, "m");
  CHECK(app.screen() == Screen::Playing && sameGame(app.game(), before));
  // The clock carries on from where it stopped: 300 of 800 ms were used.
  app.update(pad(), 499, 1);
  CHECK(app.game().active().y == 0);
  app.update(pad(), 1, 1);
  CHECK(app.game().active().y == 1);
}

static void holdingMenuTogglesOnce() {
  App app = playing();
  for (int i = 0; i < 100; i++) app.update(pad("m"), 5, 1);
  CHECK(app.screen() == Screen::Paused);
}

static void disconnectPauses() {
  App app = playing();
  press(app, "b");
  app.update(pad(), 100, 1);
  const Game before = app.game();
  app.update(kOff, 5000, 1);
  CHECK(app.screen() == Screen::Paused);
  app.update(kOff, 5000, 1);
  app.update(pad(), 5000, 1);
  CHECK(app.screen() == Screen::Paused && sameGame(app.game(), before));
  press(app, "m");
  CHECK(app.screen() == Screen::Playing && sameGame(app.game(), before));
}

static void heldDirectionDoesNotSurviveReconnecting() {
  App app = playing();
  app.update(pad("l"), 0, 1);
  const int x = app.game().active().x;
  for (int i = 0; i < 3; i++) app.update(kOff, 5, 1);
  // Real controllers can report nothing held for a moment after connecting.
  app.update(pad(), 5, 1);
  for (int i = 0; i < 100; i++) app.update(pad("l"), 5, 1);
  app.update(pad("lm"), 5, 1);
  CHECK(app.screen() == Screen::Playing);
  for (int i = 0; i < 100; i++) app.update(pad("l"), 5, 1);
  CHECK(app.game().active().x == x);
  app.update(pad(), 0, 1);
  app.update(pad("l"), 0, 1);
  CHECK(app.game().active().x == x - 1);
}

static void softDropDoesNotSurvivePausing() {
  App app = playing();
  app.update(pad("d"), 5, 1);
  app.update(pad("dm"), 5, 1);
  app.update(pad("d"), 5, 1);
  app.update(pad("dm"), 5, 1);
  CHECK(app.screen() == Screen::Playing);
  const int y = app.game().active().y;
  app.update(pad("d"), 400, 1);
  CHECK(app.game().active().y == y);
}

static void disconnectOnTitleReturnsToTitle() {
  App app(0);
  app.update(pad(), 5, 1);
  app.update(kOff, 5, 1);
  CHECK(app.screen() == Screen::Connect);
  app.update(pad(), 5, 1);
  CHECK(app.screen() == Screen::Title);
}

static void disconnectOnGameOverReturnsToGameOver() {
  App app = playing();
  loseGame(app);
  CHECK(app.screen() == Screen::GameOver);
  const Game before = app.game();
  app.update(kOff, 5, 1);
  CHECK(app.screen() == Screen::Connect);
  app.update(kOff, 5, 1);
  app.update(pad(), 5, 1);
  CHECK(app.screen() == Screen::GameOver && sameGame(app.game(), before));
}

static void scoringNothingIsNotABest() {
  App app = playing(0);
  loseGame(app);
  CHECK(app.screen() == Screen::GameOver && app.game().score() == 0);
  CHECK(!app.newBest() && !app.takeBestChanged());
}

static void higherScoreIsSavedOnce() {
  App app = playing(50);
  const uint32_t score = scoreThenLose(app);
  CHECK(app.screen() == Screen::GameOver && score > 50);
  CHECK(app.newBest() && app.best() == score);
  CHECK(app.takeBestChanged());
  CHECK(!app.takeBestChanged());
  // Reconnecting on the same screen does not save again.
  app.update(kOff, 5, 1);
  app.update(pad(), 5, 1);
  CHECK(app.screen() == Screen::GameOver && !app.takeBestChanged() && app.newBest());
  // The next game starts with a clean slate and keeps the best.
  press(app, "a", 5);
  CHECK(app.screen() == Screen::Playing && !app.newBest() && app.best() == score);
}

static void equalOrLowerScoreIsNotABest() {
  App first = playing(0);
  const uint32_t score = scoreThenLose(first);
  for (uint32_t best : {score, score + 1}) {
    App app = playing(best);
    CHECK(scoreThenLose(app) == score);
    CHECK(app.screen() == Screen::GameOver);
    CHECK(!app.newBest() && !app.takeBestChanged() && app.best() == best);
  }
}

static void aOnGameOverStartsAFreshGame() {
  App app = playing();
  loseGame(app);
  app.takeEvents();
  press(app, "m");
  CHECK(app.screen() == Screen::GameOver);
  press(app, "a", 9);
  Game g;
  g.start(9);
  CHECK(app.screen() == Screen::Playing && sameGame(app.game(), g));
  CHECK(!app.game().over() && app.takeEvents() == 0);
}

static void restartAsksFirst() {
  App app = playing();
  press(app, "b");
  const Game before = app.game();
  press(app, "m");
  press(app, "b");
  CHECK(app.screen() == Screen::ConfirmRestart);
  // Nothing happens until an answer is given, however long that takes.
  app.update(pad("lrd"), 60000, 9);
  app.update(pad(), 60000, 9);
  CHECK(app.screen() == Screen::ConfirmRestart && sameGame(app.game(), before));
  // B says no and goes back to the pause screen. So does Menu.
  press(app, "b", 9);
  CHECK(app.screen() == Screen::Paused && sameGame(app.game(), before));
  press(app, "b", 9);
  press(app, "m", 9);
  CHECK(app.screen() == Screen::Paused && sameGame(app.game(), before));
  press(app, "m", 9);
  CHECK(app.screen() == Screen::Playing && sameGame(app.game(), before));
}

static void restartStartsAFreshGame() {
  App app = playing();
  press(app, "b");
  press(app, "m");
  press(app, "b");
  app.update(pad(), 5, 9);
  app.update(pad("a"), 5, 9);
  Game g;
  g.start(9);
  CHECK(app.screen() == Screen::Playing && sameGame(app.game(), g));
  // The A that said yes must not rotate the first piece.
  for (int i = 0; i < 20; i++) app.update(pad("a"), 5, 9);
  CHECK(app.game().active().rot == 0);
}

static void holdingBNeverConfirmsOrCancels() {
  App app = playing();
  press(app, "m");
  for (int i = 0; i < 100; i++) app.update(pad("b"), 5, 1);
  CHECK(app.screen() == Screen::ConfirmRestart);
}

static void aOnThePauseScreenDoesNothing() {
  App app = playing();
  press(app, "m");
  press(app, "a");
  CHECK(app.screen() == Screen::Paused);
}

static void disconnectWhileConfirmingGoesBackToPaused() {
  App app = playing();
  const Game before = app.game();
  press(app, "m");
  press(app, "b");
  app.update(kOff, 5, 9);
  CHECK(app.screen() == Screen::Paused);
  app.update(pad(), 5, 9);
  CHECK(app.screen() == Screen::Paused && sameGame(app.game(), before));
}

static void restartKeepsABestScore() {
  App app = playing(50);
  scoreARow(app);
  const uint32_t score = app.game().score();
  CHECK(score > 50 && app.best() == 50);
  press(app, "m");
  press(app, "b");
  CHECK(!app.takeBestChanged());
  press(app, "a", 9);
  CHECK(app.best() == score && app.takeBestChanged() && !app.takeBestChanged());
  CHECK(app.game().score() == 0 && !app.newBest());

  App lower = playing(1000000);
  scoreARow(lower);
  press(lower, "m");
  press(lower, "b");
  press(lower, "a", 9);
  CHECK(lower.best() == 1000000 && !lower.takeBestChanged());
}

// Tries every turn and column on a copy of the game, and plays the one that
// leaves the fewest holes and the lowest stack.
static void scoreARow(App& app) {
  for (int pieces = 0; pieces < 100 && app.game().score() == 0; pieces++) {
    int bestTurns = 0, bestDx = 0, bestCost = 1 << 30;
    for (int turns = 0; turns < 4; turns++) {
      for (int dx = -6; dx <= 6; dx++) {
        Game g = app.game();
        for (int i = 0; i < turns; i++) g.rotateCw();
        for (int i = 0; i < (dx < 0 ? -dx : dx); i++) g.move(dx < 0 ? -1 : 1);
        g.hardDrop();
        int cost = g.clearingRows() ? -100000 : 0;
        for (int x = 0; x < Game::W; x++) {
          int height = 0;
          for (int y = 0; y < Game::H; y++) {
            if (g.cell(x, y) != Piece::None) {
              if (!height) height = Game::H - y;
            } else if (height) {
              cost += 50;
            }
          }
          cost += height * height;
        }
        if (cost < bestCost) { bestCost = cost; bestTurns = turns; bestDx = dx; }
      }
    }
    for (int i = 0; i < bestTurns; i++) press(app, "a");
    for (int i = 0; i < (bestDx < 0 ? -bestDx : bestDx); i++) press(app, bestDx < 0 ? "l" : "r");
    press(app, "b");
  }
  app.update(pad(), 200, 1);  // let the rows flash
}

static uint32_t scoreThenLose(App& app) {
  scoreARow(app);
  loseGame(app);
  return app.game().score();
}

int main() {
  holdToSlide();
  slowFramesSlideAsFar();
  bothDirectionsCancel();
  switchingDirectionStartsOver();
  buttonsActOncePerPress();
  softDropWhileHeld();
  resetIgnoresHeldButtons();
  connectThenTitle();
  knowsIfTheControllerIsConnected();
  aHeldWhileConnectingDoesNothing();
  startPressDoesNotRotate();
  seedPicksTheGame();
  buttonsReachTheGame();
  slowFrameMovesEveryColumn();
  menuPausesAndResumes();
  holdingMenuTogglesOnce();
  disconnectPauses();
  heldDirectionDoesNotSurviveReconnecting();
  softDropDoesNotSurvivePausing();
  disconnectOnTitleReturnsToTitle();
  disconnectOnGameOverReturnsToGameOver();
  scoringNothingIsNotABest();
  higherScoreIsSavedOnce();
  equalOrLowerScoreIsNotABest();
  aOnGameOverStartsAFreshGame();
  restartAsksFirst();
  restartStartsAFreshGame();
  holdingBNeverConfirmsOrCancels();
  aOnThePauseScreenDoesNothing();
  disconnectWhileConfirmingGoesBackToPaused();
  restartKeepsABestScore();

  printf(failed ? "%d FAILED\n" : "app: all passed\n", failed);
  return failed != 0;
}
