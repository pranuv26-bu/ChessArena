#include "move.h"

Move::Move()
{
    fromRow = 0; fromCol = 0;
    toRow = 0; toCol = 0;
    movedPiece = EMPTY;
    capturedPiece = EMPTY;
    promotionPiece = EMPTY;
    isEnPassant = false;
    isCastling = false;
}

Move::Move(int fromR, int fromC,
           int toR, int toC,
           PieceType moved, PieceType captured,
           PieceType promotion,
           bool enPassant,
           bool castling)
{
    fromRow = fromR; fromCol = fromC;
    toRow = toR; toCol = toC;
    movedPiece = moved;
    capturedPiece = captured;
    promotionPiece = promotion;
    isEnPassant = enPassant;
    isCastling = castling;
}
