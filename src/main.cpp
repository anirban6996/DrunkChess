#include "board.hpp"
#include "engine.hpp"
#include "move.hpp"
#include "piece.hpp"
#include <cstdlib>
#include <ctime>
#include <iostream>

char getPieceSymbol(Piece p) {

  if (p.type == PieceType::Empty)
    return '.';

  if (p.color == Color::White) {
    switch (p.type) {
    case PieceType::Pawn:
      return 'P';
    case PieceType::Rook:
      return 'R';
    case PieceType::Knight:
      return 'N';
    case PieceType::Bishop:
      return 'B';
    case PieceType::Queen:
      return 'Q';
    case PieceType::King:
      return 'K';
    default:
      return '?';
    }
  }

  else {
    switch (p.type) {
    case PieceType::Pawn:
      return 'p';
    case PieceType::Rook:
      return 'r';
    case PieceType::Knight:
      return 'n';
    case PieceType::Bishop:
      return 'b';
    case PieceType::Queen:
      return 'q';
    case PieceType::King:
      return 'k';
    default:
      return '?';
    }
  }
}

void printBoard(Board &currentBoard) {
  std::cout << "\n";

  for (int row = 0; row < 8; row++) {
    std::cout << 8 - row << "  ";

    for (int col = 0; col < 8; col++) {
      int index = (row * 8) + col;

      std::cout << getPieceSymbol(currentBoard.grid[index]) << " ";
    }
    std::cout << "\n";
  }

  std::cout << "\n   a b c d e f g h\n\n";
}

int main() {
  srand(time(0));

  Board currentBoard;
  populate(currentBoard);

  Color currentTurn = Color::White;
  int moveCount = 1;

  std::cout << "Starting an automated example match...\n";

  while (true) {
    std::cout << "--- Move " << moveCount << " ("
              << (currentTurn == Color::White ? "White" : "Black") << ") ---\n";

    printBoard(currentBoard);

    MoveList list;
    getLegalMoves(currentTurn, currentBoard, list);

    if (list.count == 0) {
      if (inCheck(currentTurn, currentBoard)) {
        std::cout << "CHECKMATE! "
                  << (currentTurn == Color::White ? "Black" : "White")
                  << " wins!\n";
      } else {
        std::cout << "STALEMATE! It's a draw.\n";
      }
      break;
    }

    int randomIndex = rand() % list.count;
    Move chosenMove = list.moves[randomIndex];

    movepiece(chosenMove, currentBoard);

    currentTurn = (currentTurn == Color::White) ? Color::Black : Color::White;

    if (currentTurn == Color::White) {
      moveCount++;
    }

    std::cout << "Press ENTER to play the next move...";
    std::cin.get();
  }

  return 0;
}
