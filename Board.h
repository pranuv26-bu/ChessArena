#pragma once

#include <vector>
#include "move.h"
#include "Piece.h"

class Board
{
private:
    PieceType board[8][8];

    bool whiteKingMoved;
    bool blackKingMoved;

    bool whiteRookMoved[2]; // [0] = a1, [1] = h1
    bool blackRookMoved[2]; // [0] = a8, [1] = h8

    Move lastMove;
    bool hasLastMove;

    void updateCastlingRights(const Move& move);

public:
    Board();
    void initialize();

    PieceType getPiece(int row, int col);
    void setPiece(int row, int col, PieceType piece);

    PieceType movePiece(int fromRow, int fromCol, int toRow, int toCol);
    void makeMove(const Move& move);

    bool isInsideBoard(int row, int col);
    bool isEmpty(int row, int col);
    bool isWhitePiece(int row, int col);
    bool isBlackPiece(int row, int col);

    bool isSquareAttacked(int row, int col, bool byWhite);
    bool isKingInCheck(bool whiteKing);

    bool isLegalMove(int fromRow, int fromCol, int toRow, int toCol, bool whiteMove);
    bool isLegalMove(const Move& move, bool whiteMove);

    bool hasLegalMoves(bool whiteMove);
    bool isCheckmate(bool whiteMove);
    bool isStalemate(bool whiteMove);

    std::vector<Move> getPawnMoves(int row, int col);
    std::vector<Move> getKnightMoves(int row, int col);
    std::vector<Move> getBishopMoves(int row, int col);
    std::vector<Move> getRookMoves(int row, int col);
    std::vector<Move> getQueenMoves(int row, int col);
    std::vector<Move> getKingMoves(int row, int col);
};
