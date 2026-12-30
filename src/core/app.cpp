#include "app.h"

App::App(uint32_t best) : best_(best) {}

void App::update(const PadState& p, uint32_t dtMs, uint32_t seed) {
  if (!p.connected) {
    input_.reset();
    if (screen_ == Screen::Playing) {
      show(Screen::Paused);
    } else if (screen_ == Screen::Title || screen_ == Screen::GameOver) {
      afterConnect_ = screen_;
      show(Screen::Connect);
    }
    return;
  }

  const Actions a = input_.update(p, dtMs);
  switch (screen_) {
    case Screen::Connect:
      show(afterConnect_);
      break;
    case Screen::Title:
    case Screen::GameOver:
      if (a.confirm) startGame(seed);
      break;
    case Screen::Playing:
      if (a.menu) {
        show(Screen::Paused);
      } else {
        play(a, dtMs);
      }
      break;
    case Screen::Paused:
      if (a.menu) show(Screen::Playing);
      break;
  }
}

bool App::takeBestChanged() {
  const bool changed = bestChanged_;
  bestChanged_ = false;
  return changed;
}

// Buttons held from the last screen do nothing on the new one.
void App::show(Screen s) {
  screen_ = s;
  input_.reset();
}

void App::startGame(uint32_t seed) {
  game_.start(seed);
  newBest_ = false;
  show(Screen::Playing);
}

void App::play(const Actions& a, uint32_t dtMs) {
  if (a.rotate) game_.rotateCw();
  for (int i = a.dx; i < 0; i++) game_.move(-1);
  for (int i = a.dx; i > 0; i--) game_.move(1);
  game_.setSoftDrop(a.softDrop);
  if (a.drop) game_.hardDrop();
  game_.tick(dtMs);

  if (!game_.over()) return;
  if (game_.score() > best_) {
    best_ = game_.score();
    newBest_ = true;
    bestChanged_ = true;
  }
  show(Screen::GameOver);
}
