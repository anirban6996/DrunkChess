#pragma once

enum class MoveFlag {
  Quiet = 0,       // A normal, boring move to an empty square
  Capture,         // Eating an enemy piece
  DoublePawnPush,  // Moving a pawn 2 squares from the start
  EnPassant,       // The sneaky pawn capture
  KingsideCastle,  // O-O
  QueensideCastle, // O-O-O
  PromoteToQueen,  // Pawn reaches the end!
  PromoteToKnight,
  PromoteToBishop,
  PromoteToRook
};

struct Move {
  int from;
  int to;
  MoveFlag flag;
};

struct MoveList {
  Move moves[256];
  int count = 0;

  void add(int fromSquare, int toSquare, MoveFlag flag = MoveFlag::Quiet) {
    moves[count].from = fromSquare;
    moves[count].to = toSquare;
    moves[count].flag = flag;
    count++;
  }
};
