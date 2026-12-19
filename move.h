#pragma once

#include "Piece.h"

class Move
{
public:
    int fromRow, fromCol;
    int toRow, toCol;

    PieceType movedPiece;
    PieceType capturedPiece;
    PieceType promotionPiece;

    bool isEnPassant;
    bool isCastling;

    Move();

    Move(int fromR, int fromC,
         int toR, int toC,
         PieceType moved, PieceType captured,
         PieceType promotion = EMPTY,
         bool enPassant = false,
         bool castling = false);
};
