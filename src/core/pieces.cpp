#include "pieces.h"

// Each shape before turning: 4 rows of 4 cells, top row first.
static const uint16_t kShapes[] = {
    0x0000,  // None
    0x6600,  // O  .##. .##.
    0x0F00,  // I  .... ####
    0x6C00,  // S  .##. ##..
    0xC600,  // Z  ##.. .##.
    0x2E00,  // L  ..#. ###.
    0x8E00,  // J  #... ###.
    0x4E00,  // T  .#.. ###.
};

bool pieceCell(Piece p, uint8_t rot, int x, int y) {
  // I turns within all 4x4 cells, the rest within the top-left 3x3. O looks
  // the same however it is turned.
  const int size = p == Piece::I ? 4 : 3;
  if (p != Piece::O) {
    if (x < 0 || y < 0 || x >= size || y >= size) return false;
    for (int i = 0; i < (rot & 3); i++) {
      const int fromX = y;
      y = size - 1 - x;
      x = fromX;
    }
  }
  if (x < 0 || y < 0 || x > 3 || y > 3) return false;
  return (kShapes[(int)p] >> (15 - (y * 4 + x))) & 1;
}
