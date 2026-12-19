#include "Board.h"
#include <cstdlib>

Board::Board()
{
    initialize();
}

void Board::initialize()
{
    for(int row = 0; row < 8; row++)
    {
        for(int col = 0; col < 8; col++)
        {
            board[row][col] = EMPTY;
        }
    }

    // Black
    board[0][0] = BLACK_ROOK;
    board[0][1] = BLACK_KNIGHT;
    board[0][2] = BLACK_BISHOP;
    board[0][3] = BLACK_QUEEN;
    board[0][4] = BLACK_KING;
    board[0][5] = BLACK_BISHOP;
    board[0][6] = BLACK_KNIGHT;
    board[0][7] = BLACK_ROOK;

    for(int col = 0; col < 8; col++)
        board[1][col] = BLACK_PAWN;

    // White
    board[7][0] = WHITE_ROOK;
    board[7][1] = WHITE_KNIGHT;
    board[7][2] = WHITE_BISHOP;
    board[7][3] = WHITE_QUEEN;
    board[7][4] = WHITE_KING;
    board[7][5] = WHITE_BISHOP;
    board[7][6] = WHITE_KNIGHT;
    board[7][7] = WHITE_ROOK;

    for(int col = 0; col < 8; col++)
        board[6][col] = WHITE_PAWN;

    whiteKingMoved = false;
    blackKingMoved = false;

    whiteRookMoved[0] = false;
    whiteRookMoved[1] = false;
    blackRookMoved[0] = false;
    blackRookMoved[1] = false;

    hasLastMove = false;
    lastMove = Move();
}

PieceType Board::getPiece(int row, int col)
{
    return board[row][col];
}

void Board::setPiece(int row, int col, PieceType piece)
{
    board[row][col] = piece;
}

PieceType Board::movePiece(int fromRow, int fromCol,
                           int toRow, int toCol)
{
    PieceType captured = board[toRow][toCol];

    board[toRow][toCol] = board[fromRow][fromCol];
    board[fromRow][fromCol] = EMPTY;

    return captured;
}

void Board::updateCastlingRights(const Move& move)
{
    if(move.movedPiece == WHITE_KING)
        whiteKingMoved = true;

    if(move.movedPiece == BLACK_KING)
        blackKingMoved = true;

    if(move.movedPiece == WHITE_ROOK)
    {
        if(move.fromRow == 7 && move.fromCol == 0)
            whiteRookMoved[0] = true;
        if(move.fromRow == 7 && move.fromCol == 7)
            whiteRookMoved[1] = true;
    }

    if(move.movedPiece == BLACK_ROOK)
    {
        if(move.fromRow == 0 && move.fromCol == 0)
            blackRookMoved[0] = true;
        if(move.fromRow == 0 && move.fromCol == 7)
            blackRookMoved[1] = true;
    }

    // A rook that gets captured can no longer castle.
    if(move.capturedPiece == WHITE_ROOK)
    {
        if(move.toRow == 7 && move.toCol == 0)
            whiteRookMoved[0] = true;
        if(move.toRow == 7 && move.toCol == 7)
            whiteRookMoved[1] = true;
    }

    if(move.capturedPiece == BLACK_ROOK)
    {
        if(move.toRow == 0 && move.toCol == 0)
            blackRookMoved[0] = true;
        if(move.toRow == 0 && move.toCol == 7)
            blackRookMoved[1] = true;
    }
}

void Board::makeMove(const Move& move)
{
    PieceType movingPiece = board[move.fromRow][move.fromCol];

    board[move.fromRow][move.fromCol] = EMPTY;

    // En passant: remove the pawn beside the destination.
    if(move.isEnPassant)
    {
        board[move.fromRow][move.toCol] = EMPTY;
    }

    // Castling: move the rook too.
    if(move.isCastling)
    {
        if(move.toCol == 6) // king side
        {
            board[move.toRow][5] = board[move.toRow][7];
            board[move.toRow][7] = EMPTY;
        }
        else if(move.toCol == 2) // queen side
        {
            board[move.toRow][3] = board[move.toRow][0];
            board[move.toRow][0] = EMPTY;
        }
    }

    PieceType finalPiece = movingPiece;

    if(move.promotionPiece != EMPTY)
        finalPiece = move.promotionPiece;

    board[move.toRow][move.toCol] = finalPiece;

    updateCastlingRights(move);

    lastMove = move;
    lastMove.movedPiece = movingPiece;
    hasLastMove = true;
}

bool Board::isInsideBoard(int row, int col)
{
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

bool Board::isEmpty(int row, int col)
{
    return board[row][col] == EMPTY;
}

bool Board::isWhitePiece(int row, int col)
{
    PieceType piece = board[row][col];
    return piece >= WHITE_PAWN && piece <= WHITE_KING;
}

bool Board::isBlackPiece(int row, int col)
{
    PieceType piece = board[row][col];
    return piece >= BLACK_PAWN && piece <= BLACK_KING;
}

bool Board::isSquareAttacked(int row, int col, bool byWhite)
{
    // Pawns
    if(byWhite)
    {
        if(isInsideBoard(row + 1, col - 1) &&
           board[row + 1][col - 1] == WHITE_PAWN)
            return true;

        if(isInsideBoard(row + 1, col + 1) &&
           board[row + 1][col + 1] == WHITE_PAWN)
            return true;
    }
    else
    {
        if(isInsideBoard(row - 1, col - 1) &&
           board[row - 1][col - 1] == BLACK_PAWN)
            return true;

        if(isInsideBoard(row - 1, col + 1) &&
           board[row - 1][col + 1] == BLACK_PAWN)
            return true;
    }

    // Knights
    const int knight[8][2] =
    {
        {-2,-1},{-2,1},{-1,-2},{-1,2},
        {1,-2},{1,2},{2,-1},{2,1}
    };

    PieceType knightPiece = byWhite ? WHITE_KNIGHT : BLACK_KNIGHT;

    for(int i = 0; i < 8; i++)
    {
        int r = row + knight[i][0];
        int c = col + knight[i][1];

        if(isInsideBoard(r,c) && board[r][c] == knightPiece)
            return true;
    }

    // Enemy king
    PieceType kingPiece = byWhite ? WHITE_KING : BLACK_KING;

    for(int dr = -1; dr <= 1; dr++)
    {
        for(int dc = -1; dc <= 1; dc++)
        {
            if(dr == 0 && dc == 0)
                continue;

            int r = row + dr;
            int c = col + dc;

            if(isInsideBoard(r,c) && board[r][c] == kingPiece)
                return true;
        }
    }

    // Rooks / queens
    const int straight[4][2] =
    {
        {-1,0},{1,0},{0,-1},{0,1}
    };

    PieceType rook = byWhite ? WHITE_ROOK : BLACK_ROOK;
    PieceType queen = byWhite ? WHITE_QUEEN : BLACK_QUEEN;

    for(int i = 0; i < 4; i++)
    {
        int r = row + straight[i][0];
        int c = col + straight[i][1];

        while(isInsideBoard(r,c))
        {
            if(board[r][c] != EMPTY)
            {
                if(board[r][c] == rook || board[r][c] == queen)
                    return true;
                break;
            }

            r += straight[i][0];
            c += straight[i][1];
        }
    }

    // Bishops / queens
    const int diagonal[4][2] =
    {
        {-1,-1},{-1,1},{1,-1},{1,1}
    };

    PieceType bishop = byWhite ? WHITE_BISHOP : BLACK_BISHOP;

    for(int i = 0; i < 4; i++)
    {
        int r = row + diagonal[i][0];
        int c = col + diagonal[i][1];

        while(isInsideBoard(r,c))
        {
            if(board[r][c] != EMPTY)
            {
                if(board[r][c] == bishop || board[r][c] == queen)
                    return true;
                break;
            }

            r += diagonal[i][0];
            c += diagonal[i][1];
        }
    }

    return false;
}

bool Board::isKingInCheck(bool whiteKing)
{
    PieceType king = whiteKing ? WHITE_KING : BLACK_KING;

    for(int row = 0; row < 8; row++)
    {
        for(int col = 0; col < 8; col++)
        {
            if(board[row][col] == king)
                return isSquareAttacked(row, col, !whiteKing);
        }
    }

    return false;
}

bool Board::isLegalMove(const Move& move, bool whiteMove)
{
    if(!isInsideBoard(move.fromRow, move.fromCol) ||
       !isInsideBoard(move.toRow, move.toCol))
        return false;

    PieceType piece = board[move.fromRow][move.fromCol];

    if(piece == EMPTY)
        return false;

    if(whiteMove && !isWhitePiece(move.fromRow, move.fromCol))
        return false;

    if(!whiteMove && !isBlackPiece(move.fromRow, move.fromCol))
        return false;

    PieceType target = board[move.toRow][move.toCol];

    // Kings are never captured.
    if(target == WHITE_KING || target == BLACK_KING)
        return false;

    // Save complete state because this function is also used for checkmate search.
    PieceType savedBoard[8][8];

    for(int r = 0; r < 8; r++)
        for(int c = 0; c < 8; c++)
            savedBoard[r][c] = board[r][c];

    bool savedWhiteKingMoved = whiteKingMoved;
    bool savedBlackKingMoved = blackKingMoved;

    bool savedWhiteRookMoved[2] =
    {
        whiteRookMoved[0], whiteRookMoved[1]
    };

    bool savedBlackRookMoved[2] =
    {
        blackRookMoved[0], blackRookMoved[1]
    };

    Move savedLastMove = lastMove;
    bool savedHasLastMove = hasLastMove;

    // Apply the complete move.
    makeMove(move);

    bool illegal = isKingInCheck(whiteMove);

    // Restore complete state.
    for(int r = 0; r < 8; r++)
        for(int c = 0; c < 8; c++)
            board[r][c] = savedBoard[r][c];

    whiteKingMoved = savedWhiteKingMoved;
    blackKingMoved = savedBlackKingMoved;

    whiteRookMoved[0] = savedWhiteRookMoved[0];
    whiteRookMoved[1] = savedWhiteRookMoved[1];

    blackRookMoved[0] = savedBlackRookMoved[0];
    blackRookMoved[1] = savedBlackRookMoved[1];

    lastMove = savedLastMove;
    hasLastMove = savedHasLastMove;

    return !illegal;
}

bool Board::isLegalMove(int fromRow, int fromCol,
                        int toRow, int toCol,
                        bool whiteMove)
{
    PieceType piece = board[fromRow][fromCol];
    PieceType captured = board[toRow][toCol];

    Move move(fromRow, fromCol, toRow, toCol, piece, captured);

    return isLegalMove(move, whiteMove);
}

std::vector<Move> Board::getPawnMoves(int row, int col)
{
    std::vector<Move> moves;

    PieceType pawn = board[row][col];
    bool white = pawn == WHITE_PAWN;

    int direction = white ? -1 : 1;
    int startRow = white ? 6 : 1;
    int promotionRow = white ? 0 : 7;

    int nextRow = row + direction;

    // Forward one
    if(isInsideBoard(nextRow,col) && isEmpty(nextRow,col))
    {
        if(nextRow == promotionRow)
        {
            PieceType promotions[4] =
            {
                white ? WHITE_QUEEN : BLACK_QUEEN,
                white ? WHITE_ROOK : BLACK_ROOK,
                white ? WHITE_BISHOP : BLACK_BISHOP,
                white ? WHITE_KNIGHT : BLACK_KNIGHT
            };

            for(int i = 0; i < 4; i++)
            {
                moves.push_back(
                    Move(row,col,nextRow,col,pawn,EMPTY,promotions[i])
                );
            }
        }
        else
        {
            moves.push_back(Move(row,col,nextRow,col,pawn,EMPTY));

            // Forward two
            if(row == startRow &&
               isEmpty(row + 2 * direction,col))
            {
                moves.push_back(
                    Move(row,col,row + 2 * direction,col,pawn,EMPTY)
                );
            }
        }
    }

    // Captures
    for(int dc : {-1, 1})
    {
        int r = row + direction;
        int c = col + dc;

        if(!isInsideBoard(r,c))
            continue;

        if((white && isBlackPiece(r,c)) ||
           (!white && isWhitePiece(r,c)))
        {
            if(r == promotionRow)
            {
                PieceType promotions[4] =
                {
                    white ? WHITE_QUEEN : BLACK_QUEEN,
                    white ? WHITE_ROOK : BLACK_ROOK,
                    white ? WHITE_BISHOP : BLACK_BISHOP,
                    white ? WHITE_KNIGHT : BLACK_KNIGHT
                };

                for(int i = 0; i < 4; i++)
                {
                    moves.push_back(
                        Move(row,col,r,c,pawn,board[r][c],promotions[i])
                    );
                }
            }
            else
            {
                moves.push_back(
                    Move(row,col,r,c,pawn,board[r][c])
                );
            }
        }
    }

    // En passant
    if(hasLastMove &&
       lastMove.movedPiece != EMPTY &&
       (lastMove.movedPiece == WHITE_PAWN ||
        lastMove.movedPiece == BLACK_PAWN))
    {
        if(std::abs(lastMove.toRow - lastMove.fromRow) == 2 &&
           lastMove.toRow == row &&
           std::abs(lastMove.toCol - col) == 1 &&
           board[row][lastMove.toCol] == lastMove.movedPiece)
        {
            bool opponentPawn =
                white ? lastMove.movedPiece == BLACK_PAWN
                      : lastMove.movedPiece == WHITE_PAWN;

            if(opponentPawn)
            {
                int targetRow = row + direction;

                moves.push_back(
                    Move(row,col,targetRow,lastMove.toCol,
                         pawn,lastMove.movedPiece,EMPTY,true,false)
                );
            }
        }
    }

    return moves;
}

std::vector<Move> Board::getKnightMoves(int row, int col)
{
    std::vector<Move> moves;
    PieceType piece = board[row][col];

    const int offsets[8][2] =
    {
        {-2,-1},{-2,1},{-1,-2},{-1,2},
        {1,-2},{1,2},{2,-1},{2,1}
    };

    for(int i = 0; i < 8; i++)
    {
        int r = row + offsets[i][0];
        int c = col + offsets[i][1];

        if(!isInsideBoard(r,c))
            continue;

        if(isEmpty(r,c) ||
           (piece >= WHITE_PAWN && piece <= WHITE_KING &&
            isBlackPiece(r,c)) ||
           (piece >= BLACK_PAWN && piece <= BLACK_KING &&
            isWhitePiece(r,c)))
        {
            moves.push_back(
                Move(row,col,r,c,piece,board[r][c])
            );
        }
    }

    return moves;
}

std::vector<Move> Board::getBishopMoves(int row, int col)
{
    std::vector<Move> moves;
    PieceType piece = board[row][col];

    const int dirs[4][2] =
    {
        {-1,-1},{-1,1},{1,-1},{1,1}
    };

    for(int i = 0; i < 4; i++)
    {
        int r = row + dirs[i][0];
        int c = col + dirs[i][1];

        while(isInsideBoard(r,c))
        {
            if(isEmpty(r,c))
            {
                moves.push_back(Move(row,col,r,c,piece,EMPTY));
            }
            else
            {
                bool enemy =
                    (piece >= WHITE_PAWN && piece <= WHITE_KING)
                    ? isBlackPiece(r,c)
                    : isWhitePiece(r,c);

                if(enemy && board[r][c] != WHITE_KING &&
                   board[r][c] != BLACK_KING)
                {
                    moves.push_back(Move(row,col,r,c,piece,board[r][c]));
                }

                break;
            }

            r += dirs[i][0];
            c += dirs[i][1];
        }
    }

    return moves;
}

std::vector<Move> Board::getRookMoves(int row, int col)
{
    std::vector<Move> moves;
    PieceType piece = board[row][col];

    const int dirs[4][2] =
    {
        {-1,0},{1,0},{0,-1},{0,1}
    };

    for(int i = 0; i < 4; i++)
    {
        int r = row + dirs[i][0];
        int c = col + dirs[i][1];

        while(isInsideBoard(r,c))
        {
            if(isEmpty(r,c))
            {
                moves.push_back(Move(row,col,r,c,piece,EMPTY));
            }
            else
            {
                bool enemy =
                    (piece >= WHITE_PAWN && piece <= WHITE_KING)
                    ? isBlackPiece(r,c)
                    : isWhitePiece(r,c);

                if(enemy && board[r][c] != WHITE_KING &&
                   board[r][c] != BLACK_KING)
                {
                    moves.push_back(Move(row,col,r,c,piece,board[r][c]));
                }

                break;
            }

            r += dirs[i][0];
            c += dirs[i][1];
        }
    }

    return moves;
}

std::vector<Move> Board::getQueenMoves(int row, int col)
{
    std::vector<Move> moves = getRookMoves(row,col);
    std::vector<Move> diagonals = getBishopMoves(row,col);

    moves.insert(moves.end(), diagonals.begin(), diagonals.end());

    return moves;
}

std::vector<Move> Board::getKingMoves(int row, int col)
{
    std::vector<Move> moves;
    PieceType king = board[row][col];
    bool white = king == WHITE_KING;

    const int dirs[8][2] =
    {
        {-1,-1},{-1,0},{-1,1},
        {0,-1},{0,1},
        {1,-1},{1,0},{1,1}
    };

    for(int i = 0; i < 8; i++)
    {
        int r = row + dirs[i][0];
        int c = col + dirs[i][1];

        if(!isInsideBoard(r,c))
            continue;

        if(isEmpty(r,c) ||
           (white && isBlackPiece(r,c)) ||
           (!white && isWhitePiece(r,c)))
        {
            if(board[r][c] != WHITE_KING &&
               board[r][c] != BLACK_KING)
            {
                moves.push_back(
                    Move(row,col,r,c,king,board[r][c])
                );
            }
        }
    }

    // Castling
    if(white && row == 7 && col == 4 && !whiteKingMoved &&
       !isKingInCheck(true))
    {
        // King side: e1-f1-g1, rook h1
        if(!whiteRookMoved[1] &&
           board[7][7] == WHITE_ROOK &&
           isEmpty(7,5) && isEmpty(7,6) &&
           !isSquareAttacked(7,5,false) &&
           !isSquareAttacked(7,6,false))
        {
            moves.push_back(
                Move(7,4,7,6,WHITE_KING,EMPTY,EMPTY,false,true)
            );
        }

        // Queen side: e1-d1-c1, rook a1.
        // b1 must also be empty.
        if(!whiteRookMoved[0] &&
           board[7][0] == WHITE_ROOK &&
           isEmpty(7,1) && isEmpty(7,2) && isEmpty(7,3) &&
           !isSquareAttacked(7,3,false) &&
           !isSquareAttacked(7,2,false))
        {
            moves.push_back(
                Move(7,4,7,2,WHITE_KING,EMPTY,EMPTY,false,true)
            );
        }
    }

    if(!white && row == 0 && col == 4 && !blackKingMoved &&
       !isKingInCheck(false))
    {
        // King side
        if(!blackRookMoved[1] &&
           board[0][7] == BLACK_ROOK &&
           isEmpty(0,5) && isEmpty(0,6) &&
           !isSquareAttacked(0,5,true) &&
           !isSquareAttacked(0,6,true))
        {
            moves.push_back(
                Move(0,4,0,6,BLACK_KING,EMPTY,EMPTY,false,true)
            );
        }

        // Queen side
        if(!blackRookMoved[0] &&
           board[0][0] == BLACK_ROOK &&
           isEmpty(0,1) && isEmpty(0,2) && isEmpty(0,3) &&
           !isSquareAttacked(0,3,true) &&
           !isSquareAttacked(0,2,true))
        {
            moves.push_back(
                Move(0,4,0,2,BLACK_KING,EMPTY,EMPTY,false,true)
            );
        }
    }

    return moves;
}

bool Board::hasLegalMoves(bool whiteMove)
{
    for(int row = 0; row < 8; row++)
    {
        for(int col = 0; col < 8; col++)
        {
            if(whiteMove && !isWhitePiece(row,col))
                continue;

            if(!whiteMove && !isBlackPiece(row,col))
                continue;

            PieceType piece = board[row][col];
            std::vector<Move> moves;

            if(piece == WHITE_PAWN || piece == BLACK_PAWN)
                moves = getPawnMoves(row,col);
            else if(piece == WHITE_KNIGHT || piece == BLACK_KNIGHT)
                moves = getKnightMoves(row,col);
            else if(piece == WHITE_BISHOP || piece == BLACK_BISHOP)
                moves = getBishopMoves(row,col);
            else if(piece == WHITE_ROOK || piece == BLACK_ROOK)
                moves = getRookMoves(row,col);
            else if(piece == WHITE_QUEEN || piece == BLACK_QUEEN)
                moves = getQueenMoves(row,col);
            else if(piece == WHITE_KING || piece == BLACK_KING)
                moves = getKingMoves(row,col);

            for(const Move& move : moves)
            {
                if(isLegalMove(move,whiteMove))
                    return true;
            }
        }
    }

    return false;
}

bool Board::isCheckmate(bool whiteMove)
{
    return isKingInCheck(whiteMove) && !hasLegalMoves(whiteMove);
}

bool Board::isStalemate(bool whiteMove)
{
    return !isKingInCheck(whiteMove) && !hasLegalMoves(whiteMove);
}
