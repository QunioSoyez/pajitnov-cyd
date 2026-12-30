#pragma once

#include <stdint.h>

enum class Piece : uint8_t { None, O, I, S, Z, L, J, T };

// True if the piece fills this cell of its 4x4 box. rot counts clockwise turns.
bool pieceCell(Piece p, uint8_t rot, int x, int y);
