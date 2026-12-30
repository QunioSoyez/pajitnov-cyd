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

static void drawPiece(Piece p, uint8_t rot, int x, int y, int size) {
  for (int cy = 0; cy < 4; cy++) {
    for (int cx = 0; cx < 4; cx++) {
      if (pieceCell(p, rot, cx, cy)) drawTile(x + cx * size, y + cy * size, size, (uint8_t)p);
    }
  }
}

// What is on the game screen now, so only differences are drawn.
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
  // The line sits in the second row, so half a cell up centers it.
  const int top = kNextY - (next == Piece::I ? kNextCell / 2 : 0);
  drawPiece(next, 0, left, top, kNextCell);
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

// The name in game tiles, one piece color per letter.
static void drawLogo(int y) {
  static const int kSize = 10, kLetters = 8;
  // Five rows per letter, top first. Each row is 4 cells, left cell first.
  static const struct {
    uint8_t width, rows[5];
    Piece color;
  } kName[kLetters] = {
      {3, {0xE, 0xA, 0xE, 0x8, 0x8}, Piece::T},  // P
      {3, {0xE, 0xA, 0xE, 0xA, 0xA}, Piece::I},  // A
      {3, {0x2, 0x2, 0x2, 0xA, 0xE}, Piece::L},  // J
      {1, {0x8, 0x8, 0x8, 0x8, 0x8}, Piece::O},  // I
      {3, {0xE, 0x4, 0x4, 0x4, 0x4}, Piece::Z},  // T
      {4, {0x9, 0xD, 0xB, 0x9, 0x9}, Piece::J},  // N
      {3, {0xE, 0xA, 0xA, 0xA, 0xE}, Piece::S},  // O
      {3, {0xA, 0xA, 0xA, 0xA, 0x4}, Piece::T},  // V
  };
  int cells = kLetters - 1;  // one empty column between letters
  for (const auto& letter : kName) cells += letter.width;
  int x = (320 - cells * kSize) / 2;
  for (const auto& letter : kName) {
    for (int row = 0; row < 5; row++) {
      for (int col = 0; col < letter.width; col++) {
        if (letter.rows[row] & (8 >> col)) {
          drawTile(x + col * kSize, y + row * kSize, kSize, (uint8_t)letter.color);
        }
      }
    }
    x += (letter.width + 1) * kSize;
  }
}

// A stack along the bottom of the title screen, and a square about to fit it.
static void drawTitleStack() {
  static const int kSize = 20;
  static const Active kStack[] = {
      {Piece::L, 0, 0, 22}, {Piece::O, 0, 2, 22},  {Piece::J, 0, 5, 22}, {Piece::S, 0, 8, 22},
      {Piece::T, 0, 6, 21}, {Piece::I, 0, 10, 22}, {Piece::L, 0, 11, 21}, {Piece::O, 0, 13, 17},
  };
  for (const Active& a : kStack) drawPiece(a.piece, a.rot, a.x * kSize, a.y * kSize, kSize);
}

static void drawScreen(const App& app) {
  tft.fillScreen(kBackground);
  switch (app.screen()) {
    case Screen::Connect:
      centered("CONNECT", 130, kBig, kWhite);
      centered("CONTROLLER", 170, kBig, kWhite);
      centered("Used it here before?", 240, kSmall, kLabel);
      centered("Press the Xbox button.", 264, kSmall, kWhite);
      centered("New controller?", 312, kSmall, kLabel);
      centered("Turn it on, then hold its pair", 336, kSmall, kWhite);
      centered("button until the light blinks fast.", 360, kSmall, kWhite);
      break;
    case Screen::Title:
      drawLogo(100);
      line("BEST", app.best(), 190);
      centered("PRESS A", 240, kSmall, kLabel);
      drawTitleStack();
      break;
    case Screen::Playing:
      drawGameFrame();
      break;
    case Screen::Paused:
      if (!app.connected()) {
        centered("CONTROLLER", 160, kBig, kWhite);
        centered("LOST", 200, kBig, kWhite);
        centered("Your game is paused.", 262, kSmall, kLabel);
        centered("Press the Xbox button.", 286, kSmall, kWhite);
        break;
      }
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
  static bool lastConnected;
  tft.startWrite();
  if (first || app.screen() != last || app.connected() != lastConnected) {
    first = false;
    last = app.screen();
    lastConnected = app.connected();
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
