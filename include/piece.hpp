#pragma once

enum class Color { White, Black, None };

enum class PieceType { Pawn, Knight, Bishop, Rook, Queen, King, Empty };

struct Piece {
  PieceType type = PieceType::Empty;
  Color color = Color::None;
};
