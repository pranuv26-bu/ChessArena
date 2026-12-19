#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <optional>
#include <string>
#include <sstream>
#include <algorithm>
#include <array>
#include <memory>

#include "move.h"
#include "Board.h"

// =====================================================
// WINDOW / LAYOUT
// =====================================================
constexpr unsigned int WINDOW_WIDTH = 1200;
constexpr unsigned int WINDOW_HEIGHT = 760;
float TILE_SIZE = 80.f;
float BOARD_SIZE = 640.f;
float BOARD_X = 280.f;
float BOARD_Y = 60.f;

float LEFT_PANEL_X = 30.f;
float LEFT_PANEL_Y = 60.f;
float LEFT_PANEL_W = 210.f;
float RIGHT_PANEL_X = 950.f;
float RIGHT_PANEL_Y = 60.f;
float RIGHT_PANEL_W = 220.f;
float PANEL_HEIGHT = 640.f;
float UI_SCALE = 1.f;

void updateResponsiveLayout(const sf::RenderWindow& window)
{
    const sf::Vector2u size = window.getSize();
    const float width = static_cast<float>(size.x);
    const float height = static_cast<float>(size.y);
    const float margin = std::max(12.f, height * 0.035f);
    const float gap = std::max(12.f, height * 0.022f);

    // Keep the board square and use as much of the available window as possible.
    const float maxByHeight = std::max(240.f, height - 2.f * margin);
    const float maxByWidth = std::max(240.f,
        (width - 2.f * margin - 2.f * gap) / (1.f + 0.32f + 0.36f));
    BOARD_SIZE = std::min(maxByHeight, maxByWidth);
    TILE_SIZE = BOARD_SIZE / 8.f;
    UI_SCALE = BOARD_SIZE / 640.f;

    LEFT_PANEL_W = BOARD_SIZE * 0.32f;
    RIGHT_PANEL_W = BOARD_SIZE * 0.36f;
    PANEL_HEIGHT = BOARD_SIZE;

    const float totalWidth = LEFT_PANEL_W + gap + BOARD_SIZE + gap + RIGHT_PANEL_W;
    const float startX = (width - totalWidth) / 2.f;
    BOARD_X = startX + LEFT_PANEL_W + gap;
    BOARD_Y = (height - BOARD_SIZE) / 2.f;
    LEFT_PANEL_X = startX;
    LEFT_PANEL_Y = BOARD_Y;
    RIGHT_PANEL_X = BOARD_X + BOARD_SIZE + gap;
    RIGHT_PANEL_Y = BOARD_Y;
}

// =====================================================
// MOVE HISTORY / UNDO DATA
// =====================================================
struct MoveRecord
{
    std::string whiteMove;
    std::string blackMove;
};

struct GameSnapshot
{
    Board board;
    bool whiteTurn;
    bool gameOver;
    std::string gameOverMessage;
    std::vector<MoveRecord> history;
};

// =====================================================
// SMALL DRAWING HELPERS
// =====================================================
void drawText(sf::RenderWindow& window,
              const sf::Font& font,
              const std::string& value,
              unsigned int size,
              float x,
              float y,
              sf::Color color = sf::Color::White,
              bool bold = false)
{
    sf::Text text(font);
    text.setString(value);
    text.setCharacterSize(static_cast<unsigned int>(std::max(10.f, size * UI_SCALE)));
    text.setFillColor(color);
    if(bold)
        text.setStyle(sf::Text::Bold);
    text.setPosition({x, y});
    window.draw(text);
}

void drawPanel(sf::RenderWindow& window,
               float x, float y, float width, float height)
{
    sf::RectangleShape panel({width, height});
    panel.setPosition({x, y});
    panel.setFillColor(sf::Color(38, 42, 50));
    panel.setOutlineColor(sf::Color(75, 82, 94));
    panel.setOutlineThickness(2.f);
    window.draw(panel);
}

std::string pieceToLetter(PieceType piece)
{
    switch(piece)
    {
        case WHITE_KING: case BLACK_KING: return "K";
        case WHITE_QUEEN: case BLACK_QUEEN: return "Q";
        case WHITE_ROOK: case BLACK_ROOK: return "R";
        case WHITE_BISHOP: case BLACK_BISHOP: return "B";
        case WHITE_KNIGHT: case BLACK_KNIGHT: return "N";
        default: return "";
    }
}

std::string squareName(int row, int col)
{
    std::string result;
    result += static_cast<char>('a' + col);
    result += static_cast<char>('8' - row);
    return result;
}

std::string moveToText(const Move& move)
{
    if(move.isCastling)
        return move.toCol > move.fromCol ? "O-O" : "O-O-O";

    std::string result;
    result += squareName(move.fromRow, move.fromCol);
    result += (move.capturedPiece != EMPTY || move.isEnPassant) ? "x" : "-";
    result += squareName(move.toRow, move.toCol);

    if(move.promotionPiece != EMPTY)
        result += "=" + pieceToLetter(move.promotionPiece);

    return result;
}

void addMoveToHistory(std::vector<MoveRecord>& history,
                      const Move& move,
                      bool movingWhite)
{
    if(movingWhite)
    {
        MoveRecord record;
        record.whiteMove = moveToText(move);
        history.push_back(record);
    }
    else
    {
        if(history.empty())
            history.push_back({"", moveToText(move)});
        else
            history.back().blackMove = moveToText(move);
    }
}

// =====================================================
// MOVE GENERATION
// =====================================================
std::vector<Move> getPseudoMoves(Board& board, int row, int col)
{
    PieceType piece = board.getPiece(row, col);

    if(piece == WHITE_PAWN || piece == BLACK_PAWN)
        return board.getPawnMoves(row, col);
    if(piece == WHITE_KNIGHT || piece == BLACK_KNIGHT)
        return board.getKnightMoves(row, col);
    if(piece == WHITE_BISHOP || piece == BLACK_BISHOP)
        return board.getBishopMoves(row, col);
    if(piece == WHITE_ROOK || piece == BLACK_ROOK)
        return board.getRookMoves(row, col);
    if(piece == WHITE_QUEEN || piece == BLACK_QUEEN)
        return board.getQueenMoves(row, col);
    if(piece == WHITE_KING || piece == BLACK_KING)
        return board.getKingMoves(row, col);

    return {};
}

std::vector<Move> getLegalMovesForPiece(Board& board,
                                       int row,
                                       int col,
                                       bool whiteTurn)
{
    std::vector<Move> legal;
    for(const Move& move : getPseudoMoves(board, row, col))
    {
        if(board.isLegalMove(move, whiteTurn))
            legal.push_back(move);
    }
    return legal;
}

PieceType promotionPieceFromKey(sf::Keyboard::Key key, bool white)
{
    if(key == sf::Keyboard::Key::Q) return white ? WHITE_QUEEN : BLACK_QUEEN;
    if(key == sf::Keyboard::Key::R) return white ? WHITE_ROOK : BLACK_ROOK;
    if(key == sf::Keyboard::Key::B) return white ? WHITE_BISHOP : BLACK_BISHOP;
    if(key == sf::Keyboard::Key::N) return white ? WHITE_KNIGHT : BLACK_KNIGHT;
    return EMPTY;
}

// =====================================================
// MAIN
// =====================================================
int main()
{
    sf::Font font;
    if(!font.openFromFile("arial.ttf"))
        return -1;

    // =====================================================
    // CHESS PIECE TEXTURES
    // =====================================================
    // PieceType values range from EMPTY (0) to BLACK_KING (12).
    std::array<sf::Texture, 13> pieceTextures;

    auto loadPieceTexture = [&](PieceType piece, const std::string& path)
    {
        return pieceTextures[static_cast<std::size_t>(piece)].loadFromFile(path);
    };

    if(!loadPieceTexture(WHITE_PAWN,   "assets/pieces/white_pawn.png") ||
       !loadPieceTexture(WHITE_ROOK,   "assets/pieces/white_rook.png") ||
       !loadPieceTexture(WHITE_KNIGHT, "assets/pieces/white_knight.png") ||
       !loadPieceTexture(WHITE_BISHOP, "assets/pieces/white_bishop.png") ||
       !loadPieceTexture(WHITE_QUEEN,  "assets/pieces/white_queen.png") ||
       !loadPieceTexture(WHITE_KING,   "assets/pieces/white_king.png") ||
       !loadPieceTexture(BLACK_PAWN,   "assets/pieces/black_pawn.png") ||
       !loadPieceTexture(BLACK_ROOK,   "assets/pieces/black_rook.png") ||
       !loadPieceTexture(BLACK_KNIGHT, "assets/pieces/black_knight.png") ||
       !loadPieceTexture(BLACK_BISHOP, "assets/pieces/black_bishop.png") ||
       !loadPieceTexture(BLACK_QUEEN,  "assets/pieces/black_queen.png") ||
       !loadPieceTexture(BLACK_KING,   "assets/pieces/black_king.png"))
    {
        return -1;
    }

    // =====================================================
    // SOUND EFFECTS (OPTIONAL: missing files do not stop game)
    // =====================================================
    enum SoundId
    {
        SOUND_MOVE,
        SOUND_CAPTURE,
        SOUND_CHECK,
        SOUND_CASTLE,
        SOUND_PROMOTION,
        SOUND_GAME_END,
        SOUND_UNDO,
        SOUND_COUNT
    };

    const std::array<std::string, SOUND_COUNT> soundPaths =
    {
        "assets/sounds/move.wav",
        "assets/sounds/capture.wav",
        "assets/sounds/check.wav",
        "assets/sounds/castle.wav",
        "assets/sounds/promotion.wav",
        "assets/sounds/game_end.wav",
        "assets/sounds/undo.wav"
    };

    // SoundBuffer objects must remain alive while their sf::Sound uses them.
    std::array<sf::SoundBuffer, SOUND_COUNT> soundBuffers;
    std::array<std::unique_ptr<sf::Sound>, SOUND_COUNT> sounds;

    for(std::size_t i = 0; i < soundPaths.size(); ++i)
    {
        if(soundBuffers[i].loadFromFile(soundPaths[i]))
            sounds[i] = std::make_unique<sf::Sound>(soundBuffers[i]);
    }

    auto playSound = [&](SoundId id)
    {
        const std::size_t index = static_cast<std::size_t>(id);
        if(index < sounds.size() && sounds[index])
            sounds[index]->play();
    };

    Board chessBoard;

    // CHESS WORLD mode navigation and Blindfold feedback state.
    bool showHome = true;
    bool blindfoldMode = false;
    bool selectionBlinkActive = false;
    bool moveBlinkActive = false;
    bool invalidBlinkActive = false;
    bool checkFlashActive = false;
    int feedbackRow = -1;
    int feedbackCol = -1;
    int moveBlinkRow = -1;
    int moveBlinkCol = -1;
    int invalidBlinkRow = -1;
    int invalidBlinkCol = -1;
    sf::Clock selectionBlinkClock;
    sf::Clock moveBlinkClock;
    sf::Clock invalidBlinkClock;
    sf::Clock checkFlashClock;

    bool pieceSelected = false;
    bool whiteTurn = true;
    bool gameOver = false;
    bool promotionPending = false;

    std::string gameOverMessage;
    int selectedRow = -1;
    int selectedCol = -1;

    std::vector<Move> legalMoves;
    std::vector<Move> promotionChoices;
    std::vector<MoveRecord> moveHistory;
    std::vector<GameSnapshot> undoStack;

    sf::RenderWindow window(
        sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
        "Chess Engine - Developer Build",
        sf::Style::Default
    );
    updateResponsiveLayout(window);
    window.setTitle("ChessArena - CHESS WORLD");

    // Save the complete state immediately before a move is committed.
    auto saveUndoState = [&]()
    {
        undoStack.push_back({chessBoard, whiteTurn, gameOver,
                             gameOverMessage, moveHistory});
    };

    auto resetSelection = [&]()
    {
        pieceSelected = false;
        selectedRow = -1;
        selectedCol = -1;
        legalMoves.clear();
    };

    auto resetGameForMode = [&]()
    {
        chessBoard = Board();
        pieceSelected = false;
        whiteTurn = true;
        gameOver = false;
        promotionPending = false;
        gameOverMessage.clear();
        selectedRow = -1;
        selectedCol = -1;
        legalMoves.clear();
        promotionChoices.clear();
        moveHistory.clear();
        undoStack.clear();
        selectionBlinkActive = false;
        moveBlinkActive = false;
        invalidBlinkActive = false;
        checkFlashActive = false;
        feedbackRow = feedbackCol = -1;
        moveBlinkRow = moveBlinkCol = -1;
        invalidBlinkRow = invalidBlinkCol = -1;
    };

    auto updateGameStatus = [&]()
    {
        if(chessBoard.isCheckmate(whiteTurn))
        {
            gameOver = true;
            gameOverMessage = whiteTurn ? "CHECKMATE!\nBLACK WINS"
                                        : "CHECKMATE!\nWHITE WINS";
            window.setTitle(whiteTurn ? "Checkmate - Black Wins"
                                      : "Checkmate - White Wins");
        }
        else if(chessBoard.isStalemate(whiteTurn))
        {
            gameOver = true;
            gameOverMessage = "STALEMATE!\nDRAW";
            window.setTitle("Stalemate - Draw");
        }
        else if(chessBoard.isKingInCheck(whiteTurn))
        {
            window.setTitle(whiteTurn ? "Chess Engine - White in Check"
                                      : "Chess Engine - Black in Check");
        }
        else
        {
            window.setTitle("Chess Engine - Developer Build");
        }
    };

    auto commitMove = [&](const Move& move)
    {
        if(blindfoldMode)
        {
            moveBlinkRow = move.toRow;
            moveBlinkCol = move.toCol;
            moveBlinkActive = true;
            moveBlinkClock.restart();
            selectionBlinkActive = false;
            invalidBlinkActive = false;
        }
        saveUndoState();
        addMoveToHistory(moveHistory, move, whiteTurn);
        chessBoard.makeMove(move);
        whiteTurn = !whiteTurn;
        resetSelection();
        promotionPending = false;
        promotionChoices.clear();
        updateGameStatus();
        if(blindfoldMode && chessBoard.isKingInCheck(whiteTurn))
        {
            checkFlashActive = true;
            checkFlashClock.restart();
        }

        // Choose one sound for the completed move. Game-ending and check
        // sounds take priority over the ordinary move/capture sounds.
        if(gameOver)
        {
            playSound(SOUND_GAME_END);
        }
        else if(chessBoard.isKingInCheck(whiteTurn))
        {
            playSound(SOUND_CHECK);
        }
        else if(move.promotionPiece != EMPTY)
        {
            playSound(SOUND_PROMOTION);
        }
        else if(move.isCastling)
        {
            playSound(SOUND_CASTLE);
        }
        else if(move.capturedPiece != EMPTY || move.isEnPassant)
        {
            playSound(SOUND_CAPTURE);
        }
        else
        {
            playSound(SOUND_MOVE);
        }

        // Add a simple check/checkmate marker to the move just played.
        if(gameOver && gameOverMessage.find("CHECKMATE") != std::string::npos)
        {
            if(!moveHistory.empty())
            {
                if(whiteTurn) moveHistory.back().blackMove += "#";
                else moveHistory.back().whiteMove += "#";
            }
        }
        else if(!gameOver && chessBoard.isKingInCheck(whiteTurn))
        {
            if(!moveHistory.empty())
            {
                if(whiteTurn) moveHistory.back().blackMove += "+";
                else moveHistory.back().whiteMove += "+";
            }
        }
    };

    auto undoMove = [&]()
    {
        if(promotionPending)
        {
            promotionPending = false;
            promotionChoices.clear();
            resetSelection();
            return;
        }

        if(undoStack.empty())
            return;

        GameSnapshot previous = undoStack.back();
        undoStack.pop_back();

        chessBoard = previous.board;
        playSound(SOUND_UNDO);
        whiteTurn = previous.whiteTurn;
        gameOver = previous.gameOver;
        gameOverMessage = previous.gameOverMessage;
        moveHistory = previous.history;

        promotionPending = false;
        promotionChoices.clear();
        resetSelection();
        selectionBlinkActive = false;
        moveBlinkActive = false;
        invalidBlinkActive = false;
        checkFlashActive = false;
        updateGameStatus();
    };

    // =================================================
    // GAME LOOP
    // =================================================
    while(window.isOpen())
    {
        updateResponsiveLayout(window);

        while(const std::optional event = window.pollEvent())
        {
            if(event->is<sf::Event::Closed>())
                window.close();

            // Keep the drawing coordinate system aligned with the window
            // after maximize, restore, or fullscreen resize.
            if(const auto* resized = event->getIf<sf::Event::Resized>())
            {
                sf::View resizedView(sf::FloatRect(
                    {0.f, 0.f},
                    {static_cast<float>(resized->size.x),
                     static_cast<float>(resized->size.y)}));
                window.setView(resizedView);
                updateResponsiveLayout(window);
            }

            // Promotion choice via Q / R / B / N.
            if(const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if(keyPressed->code == sf::Keyboard::Key::Escape)
                {
                    if(!showHome)
                    {
                        showHome = true;
                        resetSelection();
                        promotionPending = false;
                        promotionChoices.clear();
                    }
                    else
                        window.close();
                }

                if(promotionPending && !gameOver && !showHome)
                {
                    PieceType chosen = promotionPieceFromKey(keyPressed->code, whiteTurn);
                    if(chosen != EMPTY)
                    {
                        for(const Move& move : promotionChoices)
                        {
                            if(move.promotionPiece == chosen)
                            {
                                commitMove(move);
                                break;
                            }
                        }
                    }
                }
            }

            if(const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if(mousePressed->button != sf::Mouse::Button::Left)
                    continue;

                // Convert pixel coordinates to the same world coordinates
                // used for drawing. This remains correct after resizing.
                const sf::Vector2f mousePosition =
                    window.mapPixelToCoords(mousePressed->position);
                const float mouseX = mousePosition.x;
                const float mouseY = mousePosition.y;

                // CHESS WORLD: choose a game mode from the home screen.
                if(showHome)
                {
                    const float screenW = static_cast<float>(window.getSize().x);
                    const float screenH = static_cast<float>(window.getSize().y);
                    const float cardW = std::min(430.f, screenW * 0.38f);
                    const float cardH = std::min(250.f, screenH * 0.38f);
                    const float gap = 34.f;
                    const float totalW = cardW * 2.f + gap;
                    const float startX = (screenW - totalW) / 2.f;
                    const float cardY = (screenH - cardH) / 2.f + 35.f;
                    const bool normalCard = mouseX >= startX && mouseX <= startX + cardW &&
                                            mouseY >= cardY && mouseY <= cardY + cardH;
                    const bool blindCard = mouseX >= startX + cardW + gap &&
                                           mouseX <= startX + 2.f * cardW + gap &&
                                           mouseY >= cardY && mouseY <= cardY + cardH;
                    if(normalCard || blindCard)
                    {
                        blindfoldMode = blindCard;
                        resetGameForMode();
                        showHome = false;
                        window.setTitle(blindfoldMode ? "ChessArena - Blindfold Mode"
                                                      : "ChessArena - Chess Board");
                    }
                    continue;
                }

                // HOME button remains available in either game mode.
                if(mouseX >= static_cast<float>(window.getSize().x) - 112.f &&
                   mouseX <= static_cast<float>(window.getSize().x) - 12.f &&
                   mouseY >= 10.f && mouseY <= 46.f)
                {
                    showHome = true;
                    resetSelection();
                    promotionPending = false;
                    promotionChoices.clear();
                    continue;
                }

                // LEFT PANEL: UNDO BUTTON
                const bool undoClicked =
                    mouseX >= static_cast<int>(LEFT_PANEL_X + 15.f * UI_SCALE) &&
                    mouseX <= static_cast<int>(LEFT_PANEL_X + LEFT_PANEL_W - 15.f * UI_SCALE) &&
                    mouseY >= static_cast<int>(LEFT_PANEL_Y + 55.f * UI_SCALE) &&
                    mouseY <= static_cast<int>(LEFT_PANEL_Y + 115.f * UI_SCALE);

                if(undoClicked)
                {
                    undoMove();
                    continue;
                }

                if(gameOver || promotionPending)
                    continue;

                // Convert window coordinates to board coordinates.
                if(mouseX < BOARD_X || mouseX >= BOARD_X + BOARD_SIZE ||
                   mouseY < BOARD_Y || mouseY >= BOARD_Y + BOARD_SIZE)
                    continue;

                int col = static_cast<int>((mouseX - BOARD_X) / TILE_SIZE);
                int row = static_cast<int>((mouseY - BOARD_Y) / TILE_SIZE);

                PieceType piece = chessBoard.getPiece(row, col);

                if(!pieceSelected)
                {
                    bool belongsToTurn = piece != EMPTY &&
                        ((whiteTurn && chessBoard.isWhitePiece(row, col)) ||
                         (!whiteTurn && chessBoard.isBlackPiece(row, col)));

                    if(belongsToTurn)
                    {
                        pieceSelected = true;
                        selectedRow = row;
                        selectedCol = col;
                        legalMoves = getLegalMovesForPiece(chessBoard, row, col, whiteTurn);
                        if(blindfoldMode)
                        {
                            feedbackRow = row;
                            feedbackCol = col;
                            selectionBlinkActive = true;
                            selectionBlinkClock.restart();
                        }
                    }
                }
                else
                {
                    std::vector<Move> destinationMoves;
                    for(const Move& move : legalMoves)
                    {
                        if(move.toRow == row && move.toCol == col)
                            destinationMoves.push_back(move);
                    }

                    if(!destinationMoves.empty())
                    {
                        // Promotion: wait for the player to choose a piece.
                        if(destinationMoves.size() > 1 &&
                           destinationMoves[0].promotionPiece != EMPTY)
                        {
                            promotionPending = true;
                            promotionChoices = destinationMoves;
                            continue;
                        }
                        commitMove(destinationMoves[0]);
                    }
                    else
                    {
                        bool belongsToTurn = piece != EMPTY &&
                            ((whiteTurn && chessBoard.isWhitePiece(row, col)) ||
                             (!whiteTurn && chessBoard.isBlackPiece(row, col)));

                        if(belongsToTurn)
                        {
                            selectedRow = row;
                            selectedCol = col;
                            legalMoves = getLegalMovesForPiece(chessBoard, row, col, whiteTurn);
                            if(blindfoldMode)
                            {
                                feedbackRow = row;
                                feedbackCol = col;
                                selectionBlinkActive = true;
                                selectionBlinkClock.restart();
                            }
                        }
                        else
                        {
                            if(blindfoldMode)
                            {
                                invalidBlinkRow = row;
                                invalidBlinkCol = col;
                                invalidBlinkActive = true;
                                invalidBlinkClock.restart();
                            }
                            resetSelection();
                            selectionBlinkActive = false;
                        }
                    }
                }
            }
        }

        // Expire short-lived Blindfold visual feedback.
        if(selectionBlinkActive && selectionBlinkClock.getElapsedTime().asSeconds() >= 1.f)
            selectionBlinkActive = false;
        if(moveBlinkActive && moveBlinkClock.getElapsedTime().asSeconds() >= 1.5f)
            moveBlinkActive = false;
        if(invalidBlinkActive && invalidBlinkClock.getElapsedTime().asSeconds() >= 0.9f)
            invalidBlinkActive = false;
        if(checkFlashActive && checkFlashClock.getElapsedTime().asSeconds() >= 1.2f)
            checkFlashActive = false;

        // =================================================
        // DRAW BACKGROUND / PANELS
        // =================================================
        window.clear(sf::Color(22, 25, 31));

        if(showHome)
        {
            const float screenW = static_cast<float>(window.getSize().x);
            const float screenH = static_cast<float>(window.getSize().y);
            drawText(window, font, "CHESS WORLD", 54, screenW * 0.5f - 205.f,
                     screenH * 0.16f, sf::Color(240, 217, 181), true);
            drawText(window, font, "Choose your way to play", 22,
                     screenW * 0.5f - 132.f, screenH * 0.27f,
                     sf::Color(190, 195, 205));

            const float cardW = std::min(430.f, screenW * 0.38f);
            const float cardH = std::min(250.f, screenH * 0.38f);
            const float gap = 34.f;
            const float totalW = cardW * 2.f + gap;
            const float startX = (screenW - totalW) / 2.f;
            const float cardY = (screenH - cardH) / 2.f + 35.f;

            sf::RectangleShape normalCard({cardW, cardH});
            normalCard.setPosition({startX, cardY});
            normalCard.setFillColor(sf::Color(43, 55, 68));
            normalCard.setOutlineColor(sf::Color(240, 217, 181));
            normalCard.setOutlineThickness(3.f);
            window.draw(normalCard);
            drawText(window, font, "CHESS BOARD", 30, startX + 95.f,
                     cardY + 62.f, sf::Color(240, 217, 181), true);
            drawText(window, font, "Classic chess with visible pieces", 16,
                     startX + 54.f, cardY + 125.f, sf::Color(220, 225, 232));
            drawText(window, font, "Play the traditional way", 15,
                     startX + 94.f, cardY + 158.f, sf::Color(170, 180, 192));

            sf::RectangleShape blindCard({cardW, cardH});
            blindCard.setPosition({startX + cardW + gap, cardY});
            blindCard.setFillColor(sf::Color(43, 55, 68));
            blindCard.setOutlineColor(sf::Color(112, 170, 145));
            blindCard.setOutlineThickness(3.f);
            window.draw(blindCard);
            drawText(window, font, "BLINDFOLD", 30, startX + cardW + gap + 112.f,
                     cardY + 62.f, sf::Color(180, 225, 200), true);
            drawText(window, font, "Pieces hidden from both players", 16,
                     startX + cardW + gap + 54.f, cardY + 125.f,
                     sf::Color(220, 225, 232));
            drawText(window, font, "Play using memory and sound", 15,
                     startX + cardW + gap + 78.f, cardY + 158.f,
                     sf::Color(170, 180, 192));
            drawText(window, font, "Click a mode to begin  |  ESC to exit",
                     15, screenW * 0.5f - 145.f, screenH - 48.f,
                     sf::Color(150, 160, 175));
            window.display();
            continue;
        }

        drawPanel(window, LEFT_PANEL_X, LEFT_PANEL_Y, LEFT_PANEL_W, PANEL_HEIGHT);
        drawPanel(window, RIGHT_PANEL_X, RIGHT_PANEL_Y, RIGHT_PANEL_W, PANEL_HEIGHT);

        drawText(window, font, blindfoldMode ? "BLINDFOLD" : "CONTROLS", 21,
                 LEFT_PANEL_X + 18.f * UI_SCALE, LEFT_PANEL_Y + 18.f * UI_SCALE,
                 sf::Color(240, 217, 181), true);

        sf::RectangleShape homeButton({100.f, 36.f});
        homeButton.setPosition({static_cast<float>(window.getSize().x) - 112.f, 10.f});
        homeButton.setFillColor(sf::Color(55, 70, 82));
        homeButton.setOutlineColor(sf::Color(150, 160, 170));
        homeButton.setOutlineThickness(1.f);
        window.draw(homeButton);
        drawText(window, font, "HOME", 15,
                 static_cast<float>(window.getSize().x) - 85.f, 18.f,
                 sf::Color::White, true);

        sf::RectangleShape undoButton({LEFT_PANEL_W - 30.f * UI_SCALE, 60.f * UI_SCALE});
        undoButton.setPosition({LEFT_PANEL_X + 15.f * UI_SCALE, LEFT_PANEL_Y + 55.f * UI_SCALE});
        undoButton.setFillColor(undoStack.empty() && !promotionPending
                                ? sf::Color(75, 79, 87)
                                : sf::Color(64, 112, 82));
        undoButton.setOutlineColor(sf::Color(150, 160, 170));
        undoButton.setOutlineThickness(1.5f);
        window.draw(undoButton);
        drawText(window, font, "UNDO", 22, LEFT_PANEL_X + 77.f * UI_SCALE,
                 LEFT_PANEL_Y + 72.f * UI_SCALE, sf::Color::White, true);
        drawText(window, font, "Click to take back", 14,
                 LEFT_PANEL_X + 28.f * UI_SCALE, LEFT_PANEL_Y + 135.f * UI_SCALE,
                 sf::Color(190, 195, 205));
        drawText(window, font, "Turn:", 17, LEFT_PANEL_X + 18.f * UI_SCALE,
                 LEFT_PANEL_Y + 205.f * UI_SCALE, sf::Color(190, 195, 205), true);
        drawText(window, font, whiteTurn ? "WHITE" : "BLACK", 22,
                 LEFT_PANEL_X + 18.f * UI_SCALE, LEFT_PANEL_Y + 232.f * UI_SCALE,
                 whiteTurn ? sf::Color(245, 245, 245) : sf::Color(210, 210, 210), true);
        drawText(window, font, "Moves played:", 16, LEFT_PANEL_X + 18.f * UI_SCALE,
                 LEFT_PANEL_Y + 290.f * UI_SCALE, sf::Color(190, 195, 205));
        drawText(window, font, std::to_string(moveHistory.size()), 25,
                 LEFT_PANEL_X + 18.f * UI_SCALE, LEFT_PANEL_Y + 315.f * UI_SCALE,
                 sf::Color(240, 217, 181), true);

        // =================================================
        // DRAW CHESSBOARD
        // =================================================
        for(int row = 0; row < 8; ++row)
        {
            for(int col = 0; col < 8; ++col)
            {
                sf::RectangleShape square({static_cast<float>(TILE_SIZE),
                                           static_cast<float>(TILE_SIZE)});
                square.setPosition({static_cast<float>(BOARD_X + col * TILE_SIZE),
                                    static_cast<float>(BOARD_Y + row * TILE_SIZE)});

                square.setFillColor((row + col) % 2 == 0
                    ? sf::Color(240, 217, 181)
                    : sf::Color(181, 136, 99));

                if(!blindfoldMode && pieceSelected && row == selectedRow && col == selectedCol)
                    square.setFillColor(sf::Color(35, 190, 70));

                if(!blindfoldMode)
                {
                    for(const Move& move : legalMoves)
                    {
                        if(move.toRow == row && move.toCol == col)
                            square.setFillColor(sf::Color(100, 200, 100));
                    }
                }

                // Blindfold feedback: a destination/attempted square flashes,
                // while selecting a piece uses a circular outline only.
                if(blindfoldMode && moveBlinkActive && row == moveBlinkRow &&
                   col == moveBlinkCol && moveBlinkClock.getElapsedTime().asSeconds() < 1.5f)
                {
                    const int phase = static_cast<int>(moveBlinkClock.getElapsedTime().asSeconds() * 4.f);
                    if(phase % 2 == 0) square.setFillColor(sf::Color(90, 190, 130));
                }
                if(blindfoldMode && invalidBlinkActive && row == invalidBlinkRow &&
                   col == invalidBlinkCol && invalidBlinkClock.getElapsedTime().asSeconds() < 0.9f)
                {
                    const int phase = static_cast<int>(invalidBlinkClock.getElapsedTime().asSeconds() * 6.f);
                    if(phase % 2 == 0) square.setFillColor(sf::Color(210, 90, 85));
                }

                window.draw(square);

                // Coordinates stay visible in Blindfold mode.
                if(blindfoldMode && (row == 7 || col == 0))
                {
                    const sf::Color coordinateColor = (row + col) % 2 == 0
                        ? sf::Color(90, 75, 60) : sf::Color(245, 235, 220);
                    if(row == 7)
                        drawText(window, font, std::string(1, static_cast<char>('a' + col)),
                                 12, BOARD_X + col * TILE_SIZE + TILE_SIZE - 13.f,
                                 BOARD_Y + 7.f * TILE_SIZE + TILE_SIZE - 17.f,
                                 coordinateColor, true);
                    if(col == 0)
                        drawText(window, font, std::to_string(8 - row), 12,
                                 BOARD_X + 3.f, BOARD_Y + row * TILE_SIZE + 2.f,
                                 coordinateColor, true);
                }

                // A red flash identifies the checked king's square without
                // drawing or naming the king itself.
                if(blindfoldMode && checkFlashActive && chessBoard.isKingInCheck(whiteTurn))
                {
                    const float elapsed = checkFlashClock.getElapsedTime().asSeconds();
                    if(elapsed < 1.2f)
                    {
                        const int kingFlash = static_cast<int>(elapsed / 0.15f);
                        if(kingFlash % 2 == 0)
                        {
                            PieceType here = chessBoard.getPiece(row, col);
                            if((whiteTurn && here == WHITE_KING) ||
                               (!whiteTurn && here == BLACK_KING))
                            {
                                sf::RectangleShape redFlash({TILE_SIZE, TILE_SIZE});
                                redFlash.setPosition({BOARD_X + col * TILE_SIZE,
                                                      BOARD_Y + row * TILE_SIZE});
                                redFlash.setFillColor(sf::Color(220, 35, 35, 125));
                                window.draw(redFlash);
                            }
                        }
                    }
                }

                // Circle blink on selected own piece square, for one second.
                if(blindfoldMode && selectionBlinkActive && row == feedbackRow &&
                   col == feedbackCol && selectionBlinkClock.getElapsedTime().asSeconds() < 1.f)
                {
                    const int phase = static_cast<int>(selectionBlinkClock.getElapsedTime().asSeconds() * 4.f);
                    if(phase % 2 == 0)
                    {
                        sf::CircleShape ring(TILE_SIZE * 0.27f);
                        ring.setOrigin({TILE_SIZE * 0.27f, TILE_SIZE * 0.27f});
                        ring.setPosition({BOARD_X + col * TILE_SIZE + TILE_SIZE / 2.f,
                                          BOARD_Y + row * TILE_SIZE + TILE_SIZE / 2.f});
                        ring.setFillColor(sf::Color::Transparent);
                        ring.setOutlineColor(sf::Color(35, 115, 75));
                        ring.setOutlineThickness(std::max(2.f, TILE_SIZE * 0.045f));
                        window.draw(ring);
                    }
                }

                if(blindfoldMode)
                    continue;

                PieceType piece = chessBoard.getPiece(row, col);
                if(piece == EMPTY)
                    continue;

                bool whitePiece = chessBoard.isWhitePiece(row, col);
                float centerX = BOARD_X + col * TILE_SIZE + TILE_SIZE / 2.f;
                float centerY = BOARD_Y + row * TILE_SIZE + TILE_SIZE / 2.f;

                // Draw the matching white/black chess-piece image.
                sf::Sprite sprite(
                    pieceTextures[static_cast<std::size_t>(piece)]
                );

                const sf::FloatRect bounds = sprite.getLocalBounds();
                float targetSize = TILE_SIZE * 0.88f;
                if(piece == WHITE_PAWN || piece == BLACK_PAWN)
                    targetSize = TILE_SIZE * 0.68f;

                const float largestDimension = std::max(bounds.size.x, bounds.size.y);

                if(largestDimension > 0.f)
                {
                    sprite.setOrigin({
                        bounds.position.x + bounds.size.x / 2.f,
                        bounds.position.y + bounds.size.y / 2.f
                    });

                    const float scale = targetSize / largestDimension;
                    sprite.setScale({scale, scale});
                    sprite.setPosition({centerX, centerY});
                    window.draw(sprite);
                }
            }
        }

        // =================================================
        // RIGHT PANEL: MOVE HISTORY TABLE
        // =================================================
        drawText(window, font, "MOVE HISTORY", 21,
                 RIGHT_PANEL_X + 16.f * UI_SCALE, RIGHT_PANEL_Y + 18.f * UI_SCALE,
                 sf::Color(240, 217, 181), true);

        sf::RectangleShape header({RIGHT_PANEL_W - 24.f * UI_SCALE, 32.f * UI_SCALE});
        header.setPosition({RIGHT_PANEL_X + 12.f * UI_SCALE, RIGHT_PANEL_Y + 58.f * UI_SCALE});
        header.setFillColor(sf::Color(65, 72, 84));
        window.draw(header);
        drawText(window, font, "No.", 15, RIGHT_PANEL_X + 20.f * UI_SCALE, RIGHT_PANEL_Y + 64.f * UI_SCALE,
                 sf::Color::White, true);
        drawText(window, font, "White", 15, RIGHT_PANEL_X + 65.f * UI_SCALE, RIGHT_PANEL_Y + 64.f * UI_SCALE,
                 sf::Color::White, true);
        drawText(window, font, "Black", 15, RIGHT_PANEL_X + 140.f * UI_SCALE, RIGHT_PANEL_Y + 64.f * UI_SCALE,
                 sf::Color::White, true);

        // Show the latest 22 move-number rows in the panel.
        const std::size_t maxVisibleRows = 22;
        std::size_t firstVisible = moveHistory.size() > maxVisibleRows
            ? moveHistory.size() - maxVisibleRows : 0;

        for(std::size_t i = firstVisible; i < moveHistory.size(); ++i)
        {
            float y = RIGHT_PANEL_Y + 98.f * UI_SCALE +
                      static_cast<float>(i - firstVisible) * 24.f * UI_SCALE;
            if((i - firstVisible) % 2 == 0)
            {
                sf::RectangleShape rowBg({RIGHT_PANEL_W - 24.f * UI_SCALE, 23.f * UI_SCALE});
                rowBg.setPosition({RIGHT_PANEL_X + 12.f * UI_SCALE, y - 2.f * UI_SCALE});
                rowBg.setFillColor(sf::Color(48, 53, 63));
                window.draw(rowBg);
            }

            drawText(window, font, std::to_string(i + 1) + ".", 14,
                     RIGHT_PANEL_X + 19.f * UI_SCALE, y,
                     sf::Color(190, 195, 205));
            drawText(window, font, moveHistory[i].whiteMove, 14,
                     RIGHT_PANEL_X + 65.f * UI_SCALE, y,
                     sf::Color(250, 250, 250));
            drawText(window, font, moveHistory[i].blackMove, 14,
                     RIGHT_PANEL_X + 140.f * UI_SCALE, y,
                     sf::Color(220, 220, 220));
        }

        if(moveHistory.empty())
            drawText(window, font, "Moves will appear here", 13,
                     RIGHT_PANEL_X + 18.f * UI_SCALE, RIGHT_PANEL_Y + 110.f * UI_SCALE,
                     sf::Color(160, 165, 175));

        // =================================================
        // PROMOTION OVERLAY (POSITIONED OVER THE BOARD)
        // =================================================
        if(promotionPending)
        {
            sf::RectangleShape overlay({static_cast<float>(BOARD_SIZE),
                                         static_cast<float>(BOARD_SIZE)});
            overlay.setPosition({static_cast<float>(BOARD_X), static_cast<float>(BOARD_Y)});
            overlay.setFillColor(sf::Color(0, 0, 0, 155));
            window.draw(overlay);

            sf::Text promotionText(font);
            promotionText.setString("PROMOTION\nPress Q = Queen   R = Rook\nB = Bishop   N = Knight");
            promotionText.setCharacterSize(static_cast<unsigned int>(28.f * UI_SCALE));
            promotionText.setFillColor(sf::Color::White);
            promotionText.setStyle(sf::Text::Bold);
            sf::FloatRect bounds = promotionText.getLocalBounds();
            promotionText.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                                      bounds.position.y + bounds.size.y / 2.f});
            promotionText.setPosition({BOARD_X + BOARD_SIZE / 2.f,
                                       BOARD_Y + BOARD_SIZE / 2.f});
            window.draw(promotionText);
        }

        // =====================================================
        // GAME OVER OVERLAY (BOARD ONLY)
        // =====================================================
        if(gameOver)
        {
            sf::RectangleShape overlay({static_cast<float>(BOARD_SIZE),
                                         static_cast<float>(BOARD_SIZE)});
            overlay.setPosition({static_cast<float>(BOARD_X), static_cast<float>(BOARD_Y)});
            overlay.setFillColor(sf::Color(0, 0, 0, 170));
            window.draw(overlay);

            sf::Text resultText(font);
            resultText.setString(gameOverMessage);
            resultText.setCharacterSize(static_cast<unsigned int>(52.f * UI_SCALE));
            resultText.setFillColor(sf::Color::White);
            resultText.setStyle(sf::Text::Bold);
            sf::FloatRect bounds = resultText.getLocalBounds();
            resultText.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                                  bounds.position.y + bounds.size.y / 2.f});
            resultText.setPosition({BOARD_X + BOARD_SIZE / 2.f,
                                    BOARD_Y + BOARD_SIZE / 2.f});
            window.draw(resultText);
        }

        window.display();
    }

    return 0;
}
