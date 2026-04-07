#include "engine.hpp"
#include "board.hpp"
#include "move.hpp"
#include "piece.hpp"

void populate(Board &currentBoard) {

  for (int i = 0; i < 64; i++) {
    currentBoard.grid[i] = {PieceType::Empty, Color::None};
  }

  Piece wp = {PieceType::Pawn, Color::White};
  Piece bp = {PieceType::Pawn, Color::Black};

  for (char c = 'a'; c <= 'h'; c++) {
    std::string wcoord = "";
    wcoord += c;
    wcoord += '2';

    std::string bcoord = "";
    bcoord += c;
    bcoord += '7';

    currentBoard.grid[currentBoard.map(wcoord)] = wp;
    currentBoard.grid[currentBoard.map(bcoord)] = bp;
  }

  PieceType backRank[8] = {
      PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
      PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook};

  for (int i = 0; i < 8; i++) {
    char file = 'a' + i;

    std::string wCoord = "";
    wCoord += file;
    wCoord += '1';
    currentBoard.grid[currentBoard.map(wCoord)] = {backRank[i], Color::White};

    std::string bCoord = "";
    bCoord += file;
    bCoord += '8';
    currentBoard.grid[currentBoard.map(bCoord)] = {backRank[i], Color::Black};
  }
}

void movepiece(Move m, Board &currentBoard) {
  Piece actor = currentBoard.grid[m.from];

  switch (m.flag) {
  case MoveFlag::Quiet:
  case MoveFlag::Capture:

    break;

  case MoveFlag::DoublePawnPush:

    break;
  case MoveFlag::EnPassant: {
    int victimIndex = (actor.color == Color::White) ? m.to + 8 : m.to - 8;
    currentBoard.grid[victimIndex] = {PieceType::Empty, Color::None};
    break;
  }
  case MoveFlag::KingsideCastle: {

    int rFrom = m.from + 3;
    int rTo = m.from + 1;
    currentBoard.grid[rTo] = currentBoard.grid[rFrom];
    currentBoard.grid[rFrom] = {PieceType::Empty, Color::None};
    break;
  }

  case MoveFlag::QueensideCastle: {

    int rFrom = m.from - 4;
    int rTo = m.from - 1;
    currentBoard.grid[rTo] = currentBoard.grid[rFrom];
    currentBoard.grid[rFrom] = {PieceType::Empty, Color::None};
    break;
  }

  default:
    break;
  }

  currentBoard.grid[m.to] = actor;
  currentBoard.grid[m.from] = {PieceType::Empty, Color::None};

  if (actor.type == PieceType::King) {
    if (actor.color == Color::White) {
      currentBoard.WhiteCanCastleK = false;
      currentBoard.WhiteCanCastleQ = false;
    } else {
      currentBoard.BlackCanCastleK = false;
      currentBoard.BlackCanCastleQ = false;
    }
  }
  if (actor.type == PieceType::Rook) {
    if (m.from == 63)
      currentBoard.WhiteCanCastleK = false;
    if (m.from == 56)
      currentBoard.WhiteCanCastleQ = false;
    if (m.from == 7)
      currentBoard.BlackCanCastleK = false;
    if (m.from == 0)
      currentBoard.BlackCanCastleQ = false;
  }
  if (m.flag == MoveFlag::DoublePawnPush) {
    currentBoard.enPassantSquare = (m.from + m.to) / 2;
  } else {
    currentBoard.enPassantSquare = -1;
  }
}

bool isSquareAttacked(int targetSquare, Color enemyColor,
                      const Board &currentBoard) {

  int straightOffsets[4] = {-8, 8, 1, -1};

  for (int i = 0; i < 4; i++) {
    int dir = straightOffsets[i];
    int raySquare = targetSquare;

    while (true) {

      if (dir == -1 && raySquare % 8 == 0)
        break;
      if (dir == 1 && raySquare % 8 == 7)
        break;

      raySquare += dir;

      if (raySquare < 0 || raySquare > 63)
        break;

      Piece p = currentBoard.grid[raySquare];

      if (p.type != PieceType::Empty) {

        if (p.color == enemyColor &&
            (p.type == PieceType::Rook || p.type == PieceType::Queen)) {
          return true;
        } else {
          break;
        }
      }
    }
  }

  int knightOffsets[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
  int currentFile = targetSquare % 8;

  for (int i = 0; i < 8; i++) {
    int target = targetSquare + knightOffsets[i];

    if (target < 0 || target > 63)
      continue;

    int targetFile = target % 8;
    int diff = currentFile - targetFile;
    if (diff < 0)
      diff = -diff;
    if (diff > 2)
      continue;

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Knight && p.color == enemyColor) {
      return true;
    }
  }

  int pawnOffsets[2];

  if (enemyColor == Color::Black) {
    pawnOffsets[0] = -7;
    pawnOffsets[1] = -9;
  } else {
    pawnOffsets[0] = 7;
    pawnOffsets[1] = 9;
  }

  for (int i = 0; i < 2; i++) {
    int target = targetSquare + pawnOffsets[i];

    if (target < 0 || target > 63)
      continue;

    int targetFile = target % 8;
    int diff = currentFile - targetFile;
    if (diff < 0)
      diff = -diff;
    if (diff != 1)
      continue;

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Pawn && p.color == enemyColor) {
      return true;
    }
  }

  int diagOffsets[4] = {-9, -7, 7, 9};

  for (int i = 0; i < 4; i++) {
    int dir = diagOffsets[i];
    int raySquare = targetSquare;

    while (true) {

      if (raySquare % 8 == 0 && (dir == -9 || dir == 7))
        break;
      if (raySquare % 8 == 7 && (dir == -7 || dir == 9))
        break;

      raySquare += dir;

      if (raySquare < 0 || raySquare > 63)
        break;

      Piece p = currentBoard.grid[raySquare];

      if (p.type != PieceType::Empty) {

        if (p.color == enemyColor &&
            (p.type == PieceType::Bishop || p.type == PieceType::Queen)) {
          return true;
        } else {
          break;
        }
      }
    }
  }

  int kingOffsets[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
  currentFile = targetSquare % 8;

  for (int i = 0; i < 8; i++) {
    int dir = kingOffsets[i];
    int target = targetSquare + dir;

    if (target < 0 || target > 63)
      continue;

    if (currentFile == 0 && (dir == -9 || dir == -1 || dir == 7))
      continue;
    if (currentFile == 7 && (dir == -7 || dir == 1 || dir == 9))
      continue;

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::King && p.color == enemyColor) {
      return true;
    }
  }

  return false;
}

bool inCheck(Color myColor, const Board &board) {
  int kingSquare = -1;

  for (int i = 0; i < 64; i++) {
    Piece p = board.grid[i];
    if (p.type == PieceType::King && p.color == myColor) {
      kingSquare = i;
      break;
    }
  }

  if (kingSquare == -1)
    return false;

  Color enemyColor = (myColor == Color::White) ? Color::Black : Color::White;
  return isSquareAttacked(kingSquare, enemyColor, board);
}

void generateWhitePawnMoves(int square, const Board &board, MoveList &list) {

  int forwardSquare = square - 8;
  if (forwardSquare >= 0 &&
      board.grid[forwardSquare].type == PieceType::Empty) {

    if (forwardSquare <= 7) {
      list.add(square, forwardSquare, MoveFlag::PromoteToQueen);
      list.add(square, forwardSquare, MoveFlag::PromoteToRook);
      list.add(square, forwardSquare, MoveFlag::PromoteToBishop);
      list.add(square, forwardSquare, MoveFlag::PromoteToKnight);
    } else {

      list.add(square, forwardSquare, MoveFlag::Quiet);

      if (square >= 48 && square <= 55) {
        int doublePushSquare = square - 16;
        if (board.grid[doublePushSquare].type == PieceType::Empty) {
          list.add(square, doublePushSquare, MoveFlag::DoublePawnPush);
        }
      }
    }
  }

  if (square % 8 != 0) {
    int target = square - 9;
    if (target >= 0) {
      if (board.grid[target].color == Color::Black) {

        if (target <= 7) {
          list.add(square, target, MoveFlag::PromoteToQueen);
          list.add(square, target, MoveFlag::PromoteToRook);
          list.add(square, target, MoveFlag::PromoteToBishop);
          list.add(square, target, MoveFlag::PromoteToKnight);
        } else {
          list.add(square, target, MoveFlag::Capture);
        }
      }

      else if (target == board.enPassantSquare) {
        list.add(square, target, MoveFlag::EnPassant);
      }
    }
  }

  if (square % 8 != 7) {
    int target = square - 7;
    if (target >= 0) {
      if (board.grid[target].color == Color::Black) {

        if (target <= 7) {
          list.add(square, target, MoveFlag::PromoteToQueen);
          list.add(square, target, MoveFlag::PromoteToRook);
          list.add(square, target, MoveFlag::PromoteToBishop);
          list.add(square, target, MoveFlag::PromoteToKnight);
        } else {
          list.add(square, target, MoveFlag::Capture);
        }
      }

      else if (target == board.enPassantSquare) {
        list.add(square, target, MoveFlag::EnPassant);
      }
    }
  }
}

void generateBlackPawnMoves(int square, const Board &board, MoveList &list) {

  int forwardSquare = square + 8;
  if (forwardSquare <= 63 &&
      board.grid[forwardSquare].type == PieceType::Empty) {

    if (forwardSquare >= 56) {
      list.add(square, forwardSquare, MoveFlag::PromoteToQueen);
      list.add(square, forwardSquare, MoveFlag::PromoteToRook);
      list.add(square, forwardSquare, MoveFlag::PromoteToBishop);
      list.add(square, forwardSquare, MoveFlag::PromoteToKnight);
    } else {

      list.add(square, forwardSquare, MoveFlag::Quiet);

      if (square >= 8 && square <= 15) {
        int doublePushSquare = square + 16;
        if (board.grid[doublePushSquare].type == PieceType::Empty) {
          list.add(square, doublePushSquare, MoveFlag::DoublePawnPush);
        }
      }
    }
  }

  if (square % 8 != 0) {
    int target = square + 7;
    if (target <= 63) {
      if (board.grid[target].color == Color::White) {

        if (target >= 56) {
          list.add(square, target, MoveFlag::PromoteToQueen);
          list.add(square, target, MoveFlag::PromoteToRook);
          list.add(square, target, MoveFlag::PromoteToBishop);
          list.add(square, target, MoveFlag::PromoteToKnight);
        } else {
          list.add(square, target, MoveFlag::Capture);
        }
      }

      else if (target == board.enPassantSquare) {
        list.add(square, target, MoveFlag::EnPassant);
      }
    }
  }

  if (square % 8 != 7) {
    int target = square + 9;
    if (target <= 63) {
      if (board.grid[target].color == Color::White) {

        if (target >= 56) {
          list.add(square, target, MoveFlag::PromoteToQueen);
          list.add(square, target, MoveFlag::PromoteToRook);
          list.add(square, target, MoveFlag::PromoteToBishop);
          list.add(square, target, MoveFlag::PromoteToKnight);
        } else {
          list.add(square, target, MoveFlag::Capture);
        }
      }

      else if (target == board.enPassantSquare) {
        list.add(square, target, MoveFlag::EnPassant);
      }
    }
  }
}

void generateRookMoves(int square, Color myColor, const Board &currentBoard,
                       MoveList &list) {
  Color enemyColor = (myColor == Color::White) ? Color::Black : Color::White;

  int target = square - 8;
  while (target >= 0) {
    Piece p = currentBoard.grid[target];

    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
      target -= 8;
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }

  target = square + 8;
  while (target <= 63) {
    Piece p = currentBoard.grid[target];

    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
      target += 8;
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }

  target = square;
  while (target % 8 != 7) {
    target += 1;
    Piece p = currentBoard.grid[target];

    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }

  target = square;
  while (target % 8 != 0) {
    target -= 1;
    Piece p = currentBoard.grid[target];

    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }
}

void generateBishopMoves(int square, Color myColor, const Board &currentBoard,
                         MoveList &list) {
  Color enemyColor = (myColor == Color::White) ? Color::Black : Color::White;

  int target = square;
  while (true) {
    if (target % 8 == 0) {
      break;
    }

    target -= 9;

    if (target < 0) {
      break;
    }

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }

  target = square;
  while (true) {
    if (target % 8 == 7) {
      break;
    }

    target += 9;

    if (target > 63) {
      break;
    }

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }

  target = square;
  while (true) {
    if (target % 8 == 0) {
      break;
    }

    target += 7;

    if (target > 63) {
      break;
    }

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }

  target = square;
  while (true) {
    if (target % 8 == 7) {
      break;
    }

    target -= 7;

    if (target < 0) {
      break;
    }

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
      break;
    } else if (p.color == myColor) {
      break;
    }
  }
}

void generateQueenMoves(int square, Color myColor, const Board &currentBoard,
                        MoveList &list) {
  generateRookMoves(square, myColor, currentBoard, list);
  generateBishopMoves(square, myColor, currentBoard, list);
}

void generateKnightMoves(int square, Color myColor, const Board &currentBoard,
                         MoveList &list) {
  Color enemyColor = (myColor == Color::White) ? Color::Black : Color::White;

  int offset[8] = {-17, -15, -10, -6, 6, 10, 15, 17};

  int currentfile = square % 8;

  for (int i = 0; i < 8; i++) {
    int target = square + offset[i];

    if (target < 0 || target > 63) {
      continue;
    }

    int targetFile = target % 8;

    int diff = currentfile - targetFile;

    if (diff < 0) {
      diff = -diff;
    }

    if (diff > 2) {
      continue;
    }

    Piece p = currentBoard.grid[target];
    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
    }
  }
}

void generateKingMoves(int square, Color myColor, const Board &currentBoard,
                       MoveList &list) {
  Color enemyColor = (myColor == Color::White) ? Color::Black : Color::White;

  int offsets[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
  int currentFile = square % 8;

  for (int i = 0; i < 8; i++) {
    int dir = offsets[i];
    int target = square + dir;

    if (target < 0 || target > 63)
      continue;

    if (currentFile == 0 && (dir == -9 || dir == -1 || dir == 7))
      continue;

    if (currentFile == 7 && (dir == -7 || dir == 1 || dir == 9))
      continue;

    Piece p = currentBoard.grid[target];

    if (p.type == PieceType::Empty) {
      list.add(square, target, MoveFlag::Quiet);
    } else if (p.color == enemyColor) {
      list.add(square, target, MoveFlag::Capture);
    }
  }

  if (myColor == Color::White && square == 60) {

    if (currentBoard.WhiteCanCastleK) {

      if (currentBoard.grid[61].type == PieceType::Empty &&
          currentBoard.grid[62].type == PieceType::Empty) {

        if (!isSquareAttacked(60, Color::Black, currentBoard) &&
            !isSquareAttacked(61, Color::Black, currentBoard) &&
            !isSquareAttacked(62, Color::Black, currentBoard)) {

          list.add(square, 62, MoveFlag::KingsideCastle);
        }
      }
    }

    if (currentBoard.WhiteCanCastleQ) {

      if (currentBoard.grid[59].type == PieceType::Empty &&
          currentBoard.grid[58].type == PieceType::Empty &&
          currentBoard.grid[57].type == PieceType::Empty) {

        if (!isSquareAttacked(60, Color::Black, currentBoard) &&
            !isSquareAttacked(59, Color::Black, currentBoard) &&
            !isSquareAttacked(58, Color::Black, currentBoard)) {

          list.add(square, 58, MoveFlag::QueensideCastle);
        }
      }
    }
  } else if (myColor == Color::Black && square == 4) {

    if (currentBoard.BlackCanCastleK) {

      if (currentBoard.grid[5].type == PieceType::Empty &&
          currentBoard.grid[6].type == PieceType::Empty) {

        if (!isSquareAttacked(4, Color::White, currentBoard) &&
            !isSquareAttacked(5, Color::White, currentBoard) &&
            !isSquareAttacked(6, Color::White, currentBoard)) {

          list.add(square, 6, MoveFlag::KingsideCastle);
        }
      }
    }

    if (currentBoard.BlackCanCastleQ) {

      if (currentBoard.grid[3].type == PieceType::Empty &&
          currentBoard.grid[2].type == PieceType::Empty &&
          currentBoard.grid[1].type == PieceType::Empty) {

        if (!isSquareAttacked(4, Color::White, currentBoard) &&
            !isSquareAttacked(3, Color::White, currentBoard) &&
            !isSquareAttacked(2, Color::White, currentBoard)) {

          list.add(square, 2, MoveFlag::QueensideCastle);
        }
      }
    }
  }
}

void generateAllPseudoLegalMoves(Color myColor, const Board &board,
                                 MoveList &list) {
  for (int square = 0; square < 64; square++) {
    Piece p = board.grid[square];

    if (p.type == PieceType::Empty || p.color != myColor) {
      continue;
    }

    switch (p.type) {
    case PieceType::Pawn:
      if (myColor == Color::White) {
        generateWhitePawnMoves(square, board, list);
      } else {
        generateBlackPawnMoves(square, board, list);
      }
      break;
    case PieceType::Knight:
      generateKnightMoves(square, myColor, board, list);
      break;
    case PieceType::Bishop:
      generateBishopMoves(square, myColor, board, list);
      break;
    case PieceType::Rook:
      generateRookMoves(square, myColor, board, list);
      break;
    case PieceType::Queen:
      generateQueenMoves(square, myColor, board, list);
      break;
    case PieceType::King:
      generateKingMoves(square, myColor, board, list);
      break;
    default:
      break;
    }
  }
}

void getLegalMoves(Color myColor, const Board &currentBoard, MoveList &list) {

  MoveList pseudoList;
  generateAllPseudoLegalMoves(myColor, currentBoard, pseudoList);

  for (int i = 0; i < pseudoList.count; i++) {
    Move m = pseudoList.moves[i];

    Board tempBoard = currentBoard;

    movepiece(m, tempBoard);

    if (!inCheck(myColor, tempBoard)) {

      list.add(m.from, m.to, m.flag);
    }
  }
}
