#pragma once
#include "piece.hpp"
#include <string>

struct BoardState {
  Piece capturedPiece;
  int enPassantSquare;
  bool whiteCastleK;
  bool whiteCastleQ;
  bool blackCastleK;
  bool blackCastleQ;
};

struct Board {
  Piece grid[64];

  bool WhiteCanCastleK = true;
  bool WhiteCanCastleQ = true;
  bool BlackCanCastleK = true;
  bool BlackCanCastleQ = true;

  int enPassantSquare = -1;

  int map(std::string notation) {
    int columns = notation[0] - 'a';
    int rows = 8 - (notation[1] - '0');

    return (rows * 8) + columns;
  }
};
