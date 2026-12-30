#pragma once

#include <stdint.h>

#include "game.h"
#include "input.h"

enum class Screen : uint8_t { Connect, Title, Playing, Paused, ConfirmRestart, GameOver };

// Which screen is showing, and what each button does there.
class App {
 public:
  explicit App(uint32_t best);

  // seed is only used if this update starts a game.
  void update(const PadState& p, uint32_t dtMs, uint32_t seed);

  Screen screen() const { return screen_; }
  bool connected() const { return connected_; }  // as of the last update
  const Game& game() const { return game_; }
  uint32_t best() const { return best_; }
  bool newBest() const { return newBest_; }  // the last game set the best score
  bool takeBestChanged();  // true once when the score should be saved
  uint32_t takeEvents() { return game_.takeEvents(); }

 private:
  void show(Screen s);
  void startGame(uint32_t seed);
  void play(const Actions& a, uint32_t dtMs);
  void recordScore();  // keeps the score if it is a new best

  Game game_;
  Input input_;
  Screen screen_ = Screen::Connect;
  Screen afterConnect_ = Screen::Title;
  bool connected_ = false;
  uint32_t best_;
  bool newBest_ = false;
  bool bestChanged_ = false;
};
