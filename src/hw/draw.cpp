// Draws the game. Screen setup is in display.cpp.
#include "display.h"

// Colors must stay uint16_t: LovyanGFX reads a uint32_t as 24-bit RGB.
static constexpr uint16_t rgb(uint32_t c) {
  return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F);
}
static constexpr uint32_t darker(uint32_t c) { return (c >> 1) & 0x7F7F7F; }
static constexpr uint32_t lighter(uint32_t c) { return 0x808080 | darker(c); }

static const uint16_t kBackground = rgb(0x101826);
static const uint16_t kFrame = rgb(0x3A4A66);
static const uint16_t kLabel = rgb(0x8FA3C4);
static const uint16_t kWhite = rgb(0xFFFFFF);

struct Tile {
  uint16_t flat, edge, dot;
};
static constexpr Tile tile(uint32_t c) { return {rgb(c), rgb(darker(c)), rgb(lighter(c))}; }

// In the order of Piece, then the white of a row being cleared.
static const Tile kTiles[] = {
    {kBackground, kBackground, kBackground},
    tile(0x2EC4B6),  // O teal
    tile(0xFFB627),  // I amber
    tile(0xFF5D8F),  // S pink
    tile(0x4D8DFF),  // Z blue
    tile(0xA7E34B),  // L lime
    tile(0xB07CFF),  // J violet
    tile(0xFF5A36),  // T red-orange
    {kWhite, kWhite, kWhite},
};
static const uint8_t kEmpty = 0, kFlash = 8, kUnknown = 0xFF;

static const int kCell = 22, kBoardX = 8, kBoardY = 32;
static const int kPanelX = 236, kPanelW = 76;
static const int kNextCell = 16, kNextY = 62;

static void drawTile(int x, int y, int size, uint8_t kind) {
  const Tile& t = kTiles[kind];
  if (t.flat == t.edge) {
    tft.fillRect(x, y, size, size, t.flat);
    return;
  }
  const int dot = size >= 20 ? 4 : 2;
  tft.drawRect(x, y, size, size, t.edge);
  tft.fillRect(x + 1, y + 1, size - 2, size - 2, t.flat);
  tft.fillRect(x + (size - dot) / 2, y + (size - dot) / 2, dot, dot, t.dot);
}

// What is on the screen now, so only differences are drawn.
static struct {
  uint8_t cells[Game::H][Game::W];
  Piece next;
  uint32_t numbers[4];
} shown;

static void drawBoard(const Game& game) {
  uint8_t want[Game::H][Game::W];
  for (int y = 0; y < Game::H; y++) {
    const bool flashing = game.clearingRows() & (1u << y);
    for (int x = 0; x < Game::W; x++) want[y][x] = flashing ? kFlash : (uint8_t)game.cell(x, y);
  }
  const Active a = game.active();
  for (int y = 0; y < 4; y++) {
    for (int x = 0; x < 4; x++) {
      if (pieceCell(a.piece, a.rot, x, y)) want[a.y + y][a.x + x] = (uint8_t)a.piece;
    }
  }

  for (int y = 0; y < Game::H; y++) {
    for (int x = 0; x < Game::W; x++) {
      if (want[y][x] == shown.cells[y][x]) continue;
      shown.cells[y][x] = want[y][x];
      drawTile(kBoardX + x * kCell, kBoardY + y * kCell, kCell, want[y][x]);
    }
  }
}

static void drawNext(Piece next) {
  if (next == shown.next) return;
  shown.next = next;
  tft.fillRect(kPanelX, kNextY, kPanelW, kNextCell * 2, kBackground);
  // The line and the square fill the 4-cell box evenly. The rest are 3 wide.
  const int left = kPanelX + (next == Piece::I || next == Piece::O ? 6 : 14);
  for (int y = 0; y < 2; y++) {
    for (int x = 0; x < 4; x++) {
      // The line sits in the second row; drawn half a cell up to center it.
      const int top = kNextY + y * kNextCell - (next == Piece::I ? kNextCell / 2 : 0);
      if (pieceCell(next, 0, x, y)) drawTile(left + x * kNextCell, top, kNextCell, (uint8_t)next);
    }
  }
}

static const int kNumberY[] = {118, 190, 262, 334};

static void drawNumber(int slot, uint32_t value) {
  if (value == shown.numbers[slot]) return;
  shown.numbers[slot] = value;
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(textdatum_t::top_left);
  tft.setTextColor(kWhite, kBackground);
  tft.setTextPadding(kPanelW);  // wipes what is left of a longer number
  char text[12];
  snprintf(text, sizeof(text), "%lu", (unsigned long)value);
  tft.drawString(text, kPanelX, kNumberY[slot] + 20);
  tft.setTextPadding(0);
}

static void label(const char* text, int y) {
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(textdatum_t::top_left);
  tft.setTextColor(kLabel, kBackground);
  tft.drawString(text, kPanelX, y);
}

static void centered(const char* text, int y, const lgfx::IFont* font, uint16_t color) {
  tft.setFont(font);
  tft.setTextDatum(textdatum_t::top_center);
  tft.setTextColor(color, kBackground);
  tft.drawString(text, 160, y);
}

// Everything on the game screen that never changes.
static void drawGameFrame() {
  memset(&shown, kUnknown, sizeof(shown));
  centered("PAJITNOV CYD", 8, &fonts::Font2, kLabel);
  tft.drawRect(kBoardX - 1, kBoardY - 1, Game::W * kCell + 2, Game::H * kCell + 2, kFrame);
  label("NEXT", 40);
  label("SCORE", kNumberY[0]);
  label("LEVEL", kNumberY[1]);
  label("LINES", kNumberY[2]);
  label("BEST", kNumberY[3]);
}

static void line(const char* name, uint32_t value, int y) {
  char text[32];
  snprintf(text, sizeof(text), "%s  %lu", name, (unsigned long)value);
  centered(text, y, &fonts::FreeSansBold9pt7b, kWhite);
}

static const lgfx::IFont* const kBig = &fonts::FreeSansBold18pt7b;
static const lgfx::IFont* const kSmall = &fonts::FreeSansBold9pt7b;

static void drawScreen(const App& app) {
  tft.fillScreen(kBackground);
  switch (app.screen()) {
    case Screen::Connect:
      centered("CONNECT", 180, kBig, kWhite);
      centered("CONTROLLER", 220, kBig, kWhite);
      break;
    case Screen::Title:
      centered("PAJITNOV", 170, kBig, kWhite);
      line("BEST", app.best(), 230);
      centered("PRESS A", 290, kSmall, kLabel);
      break;
    case Screen::Playing:
      drawGameFrame();
      break;
    case Screen::Paused:
      centered("PAUSED", 190, kBig, kWhite);
      centered("MENU:  RESUME", 250, kSmall, kLabel);
      centered("B:  RESTART", 280, kSmall, kLabel);
      break;
    case Screen::ConfirmRestart:
      centered("RESTART?", 180, kBig, kWhite);
      centered("This game will be lost", 225, kSmall, kWhite);
      centered("A:  YES", 280, kSmall, kLabel);
      centered("B:  NO", 310, kSmall, kLabel);
      break;
    case Screen::GameOver:
      centered("GAME OVER", 140, kBig, kWhite);
      if (app.newBest()) centered("NEW BEST!", 190, kSmall, rgb(0xFFB627));
      line("SCORE", app.game().score(), 230);
      line("LEVEL", app.game().level(), 256);
      line("LINES", app.game().lines(), 282);
      centered("PRESS A", 340, kSmall, kLabel);
      break;
  }
}

void displayDraw(const App& app) {
  static bool first = true;
  static Screen last;
  tft.startWrite();
  if (first || app.screen() != last) {
    first = false;
    last = app.screen();
    drawScreen(app);
  }
  if (app.screen() == Screen::Playing) {
    const Game& game = app.game();
    drawBoard(game);
    drawNext(game.next());
    drawNumber(0, game.score());
    drawNumber(1, game.level());
    drawNumber(2, game.lines());
    drawNumber(3, app.best());
  }
  tft.endWrite();
}
