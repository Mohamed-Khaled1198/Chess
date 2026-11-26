#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <optional>
#include <vector>
#include <string>

#include "Renderer.h"
#include "Menu.h"
#include "Board.h"
#include "GameLogic.h"
#include "Player.h"
#include "AIPlayer.h"
#include "ChessTimer.h"
#include "GameState.h"
#include "Piece.h"
#include "Move.h"

namespace chess {

class GUI {
public:
    GUI(sf::RenderWindow& window, sf::Font& font, const GameSettings& settings);

    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw();

    bool isGameOver() const;
    std::string getGameOverMessage() const;
    bool shouldReturnToMenu() const;

private:
    struct SidebarButton {
        sf::RectangleShape shape;
        sf::Text label;
        bool hovered = false;
        int actionId = 0;
    };

    sf::RenderWindow& window_;
    sf::Font& font_;
    Renderer renderer_;
    GameSettings settings_;

    Board board_;
    GameState gameState_;
    ChessTimer whiteTimer_;
    ChessTimer blackTimer_;

    Player whitePlayer_;
    Player blackPlayer_;
    std::unique_ptr<AIPlayer> aiPlayer_;
    Color aiColor_ = Color::None;

    Color currentTurn_;
    bool gameOver_;
    bool returnToMenu_ = false;
    std::string gameOverMessage_;
    std::string statusMessage_;

    // Drag and drop state
    bool isDragging_;
    std::optional<Position> selectedSquare_;
    std::optional<Position> draggedFrom_;
    std::optional<DraggedPieceInfo> draggedPiece_;
    sf::Vector2f draggedPiecePos_;
    std::vector<Position> currentLegalMoves_;

    // Promotion state
    bool awaitingPromotion_;
    Move pendingPromotionMove_;
    std::vector<sf::RectangleShape> promotionButtons_;

    // Sidebar action buttons
    std::vector<SidebarButton> sidebarButtons_;

    // AI timing
    bool aiThinking_;
    float aiThinkDelay_;
    sf::Clock aiClock_;

    void initSidebarButtons();
    void drawSidebarButtons();
    bool handleSidebarClick(sf::Vector2f mousePos);
    void updateSidebarHover(sf::Vector2f mousePos);
    sf::Vector2f mapToLogical(int x, int y) const;

    void handleMousePressed(const sf::Event& event);
    void handleMouseReleased(const sf::Event& event);
    void handleMouseMoved(const sf::Event& event);
    void handleKeyPressed(const sf::Event& event);

    void selectPiece(Position pos);
    void tryMovePiece(Position from, Position to);
    void executeMove(Move move);
    void clearSelection();

    void checkGameState();
    void switchTurn();
    void startAITurn();

    void drawPromotionDialog();
    void handlePromotionClick(sf::Vector2f mousePos);

    bool isCurrentPlayerHuman() const;
    std::vector<Position> getLegalMovePositions(Position from);

    void undoMove();
    void saveGame();
    void loadGame();
    void restartGame();
};

} // namespace chess
