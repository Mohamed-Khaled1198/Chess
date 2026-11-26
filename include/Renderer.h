#pragma once

#include "Move.h"
#include "Piece.h"

#include <SFML/Graphics.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace chess {

class Board;
class ChessTimer;

struct DraggedPieceInfo {
    PieceType type;
    Color color;
};

class Renderer {
public:
    static constexpr int BOARD_SIZE = 640;
    static constexpr int SQUARE_SIZE = 80;
    static constexpr int BOARD_OFFSET_X = 60;
    static constexpr int BOARD_OFFSET_Y = 70;
    static constexpr int PIECE_TEX_SIZE = 240;

    Renderer(sf::RenderWindow& window, sf::Font& font);

    void drawBoard();
    void drawPieces(const Board& board, sf::Vector2f draggedPiecePos,
                    const std::optional<DraggedPieceInfo>& draggedPiece,
                    std::optional<Position> draggedFrom);
    void drawPieceIcon(PieceType type, Color color, sf::Vector2f center, float size, bool withShadow = true);
    void drawHighlights(const std::vector<Position>& legalMoves, const Board& board,
                        std::optional<Position> selectedPos = std::nullopt);
    void drawLastMove(const Move& lastMove);
    void drawCheck(Position kingPos);
    void drawSelectedSquare(Position pos);
    void drawMoveHistory(const std::vector<Move>& moves);
    void drawTimers(const ChessTimer& whiteTimer, const ChessTimer& blackTimer, Color currentTurn);
    void drawGameStatus(const std::string& status);
    void drawCoordinates();
    void drawControlsHint();

    std::optional<Position> screenToBoard(sf::Vector2i mousePos) const;
    sf::Vector2f boardToScreen(Position pos) const;

private:
    sf::RenderWindow& window_;
    sf::Font& font_;

    sf::Color lightSquare_;
    sf::Color darkSquare_;
    sf::Color highlightColor_;
    sf::Color captureHighlightColor_;
    sf::Color checkColor_;
    sf::Color checkBorderColor_;
    sf::Color selectedColor_;
    sf::Color selectedBorderColor_;
    sf::Color lastMoveColor_;

    // Pre-rendered supersampled textures: [colorIdx (0=White,1=Black)][pieceTypeIdx (0..5)]
    std::array<std::array<sf::Texture, 6>, 2> pieceTextures_;
    bool texturesReady_ = false;

    void initPieceTextures();
    bool buildPieceTexture(PieceType type, Color color, sf::Texture& outTexture);
    static int pieceTypeIndex(PieceType type);
    void drawPieceShape(PieceType type, Color color, sf::Vector2f center);
};

} // namespace chess
