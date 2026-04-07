#pragma once
#include "board.hpp"
#include "move.hpp"
#include "piece.hpp"

void populate(Board &currentBoard);
void movepiece(Move m, Board &currentBoard);
bool isSquareAttacked(int targetSquare, Color enemyColor,
                      const Board &currentBoard);
bool inCheck(Color myColor, const Board &board);

void generateWhitePawnMoves(int square, const Board &currentBoard,
                            MoveList &list);
void generateBlackPawnMoves(int square, const Board &currentBoard,
                            MoveList &list);
void generateRookMoves(int square, Color myColor, const Board &currentBoard,
                       MoveList &list);
void generateBishopMoves(int square, Color myColor, const Board &currentBoard,
                         MoveList &list);
void generateQueenMoves(int square, Color myColor, const Board &currentBoard,
                        MoveList &list);
void generateKnightMoves(int square, Color myColor, const Board &currentBoard,
                         MoveList &list);
void generatekingMoves(int square, Color myColor, const Board &currentBoard,
                       MoveList &list);
void getLegalMoves(Color myColor, const Board &currentBoard, MoveList &list);
