#include "GUI.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace chess {

namespace {
constexpr int ACTION_UNDO = 1;
constexpr int ACTION_RESTART = 2;
constexpr int ACTION_SAVE = 3;
constexpr int ACTION_LOAD = 4;
constexpr int ACTION_MENU = 5;
} // namespace

GUI::GUI(sf::RenderWindow& window, sf::Font& font, const GameSettings& settings)
    : window_(window)
    , font_(font)
    , renderer_(window, font)
    , settings_(settings)
    , board_()
    , gameState_()
    , whiteTimer_(settings.timerMinutes * 60.0f)
    , blackTimer_(settings.timerMinutes * 60.0f)
    , whitePlayer_("White", Color::White, true)
    , blackPlayer_("Black", Color::Black, settings.mode == GameMode::PlayerVsPlayer)
    , aiPlayer_(nullptr)
    , aiColor_(Color::None)
    , currentTurn_(Color::White)
    , gameOver_(false)
    , returnToMenu_(false)
    , gameOverMessage_("")
    , statusMessage_("White to move")
    , isDragging_(false)
    , selectedSquare_(std::nullopt)
    , draggedFrom_(std::nullopt)
    , draggedPiece_(std::nullopt)
    , draggedPiecePos_(0.0f, 0.0f)
    , currentLegalMoves_()
    , awaitingPromotion_(false)
    , pendingPromotionMove_()
    , promotionButtons_()
    , aiThinking_(false)
    , aiThinkDelay_(0.25f)
    , aiClock_()
{
    board_.setupInitialPosition();
    initSidebarButtons();

    if (settings.mode == GameMode::PlayerVsAI) {
        Difficulty diff = Difficulty::Medium;
        switch (settings.aiDifficultyLevel) {
            case 0: diff = Difficulty::Easy; break;
            case 2: diff = Difficulty::Hard; break;
            default: diff = Difficulty::Medium; break;
        }

        if (settings.playerColorIndex == 0) {
            whitePlayer_ = Player("Human", Color::White, true);
            blackPlayer_ = Player("AI", Color::Black, false);
            aiColor_ = Color::Black;
        } else {
            whitePlayer_ = Player("AI", Color::White, false);
            blackPlayer_ = Player("Human", Color::Black, true);
            aiColor_ = Color::White;
        }
        aiPlayer_ = std::make_unique<AIPlayer>(diff);
    }

    if (settings_.timerMinutes > 0.0f) {
        whiteTimer_.start();
    }

    if (!isCurrentPlayerHuman()) {
        startAITurn();
    }
}

void GUI::initSidebarButtons() {
    sidebarButtons_.clear();
    float panelX = static_cast<float>(Renderer::BOARD_OFFSET_X + Renderer::BOARD_SIZE + 26);
    float panelW = 216.0f;
    float btnH = 38.0f;
    float halfW = (panelW - 10.0f) / 2.0f;
    float startY = static_cast<float>(Renderer::BOARD_OFFSET_Y + 466);

    auto makeBtn = [this](const std::string& text, float x, float y, float w, float h, int id) {
        SidebarButton btn;
        btn.shape.setPosition(x, y);
        btn.shape.setSize({w, h});
        btn.shape.setFillColor(sf::Color(50, 54, 64));
        btn.shape.setOutlineColor(sf::Color(92, 98, 114));
        btn.shape.setOutlineThickness(1.5f);
        btn.actionId = id;

        btn.label.setFont(font_);
        btn.label.setCharacterSize(13);
        btn.label.setStyle(sf::Text::Bold);
        btn.label.setFillColor(sf::Color(236, 238, 244));
        btn.label.setString(text);
        sf::FloatRect b = btn.label.getLocalBounds();
        btn.label.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
        btn.label.setPosition(x + w / 2.0f, y + h / 2.0f);
        sidebarButtons_.push_back(btn);
    };

    makeBtn("Undo (Ctrl+Z)", panelX, startY, halfW, btnH, ACTION_UNDO);
    makeBtn("Restart (R)", panelX + halfW + 10.0f, startY, halfW, btnH, ACTION_RESTART);
    makeBtn("Save (Ctrl+S)", panelX, startY + btnH + 10.0f, halfW, btnH, ACTION_SAVE);
    makeBtn("Load (Ctrl+L)", panelX + halfW + 10.0f, startY + btnH + 10.0f, halfW, btnH, ACTION_LOAD);
    makeBtn("Main Menu (Esc)", panelX, startY + (btnH + 10.0f) * 2.0f, panelW, btnH + 2.0f, ACTION_MENU);
}

void GUI::drawSidebarButtons() {
    for (auto& btn : sidebarButtons_) {
        bool isMenuBtn = (btn.actionId == ACTION_MENU);
        if (btn.hovered) {
            btn.shape.setFillColor(isMenuBtn ? sf::Color(88, 76, 56) : sf::Color(70, 76, 90));
            btn.shape.setOutlineColor(sf::Color(238, 206, 132));
        } else {
            btn.shape.setFillColor(isMenuBtn ? sf::Color(58, 52, 46) : sf::Color(46, 50, 60));
            btn.shape.setOutlineColor(isMenuBtn ? sf::Color(148, 126, 86) : sf::Color(86, 92, 108));
        }
        window_.draw(btn.shape);
        window_.draw(btn.label);
    }
}

sf::Vector2f GUI::mapToLogical(int x, int y) const {
    return window_.mapPixelToCoords(sf::Vector2i(x, y));
}

void GUI::updateSidebarHover(sf::Vector2f mousePos) {
    for (auto& btn : sidebarButtons_) {
        btn.hovered = btn.shape.getGlobalBounds().contains(mousePos);
    }
}

bool GUI::handleSidebarClick(sf::Vector2f mousePos) {
    for (const auto& btn : sidebarButtons_) {
        if (btn.shape.getGlobalBounds().contains(mousePos)) {
            switch (btn.actionId) {
                case ACTION_UNDO:    undoMove(); break;
                case ACTION_RESTART: restartGame(); break;
                case ACTION_SAVE:    saveGame(); break;
                case ACTION_LOAD:    loadGame(); break;
                case ACTION_MENU:    returnToMenu_ = true; break;
                default: break;
            }
            return true;
        }
    }
    return false;
}

void GUI::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        updateSidebarHover(mapToLogical(event.mouseMove.x, event.mouseMove.y));
    }

    if (awaitingPromotion_) {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            handlePromotionClick(mapToLogical(event.mouseButton.x, event.mouseButton.y));
        }
        return;
    }

    if (gameOver_) {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            handleSidebarClick(mapToLogical(event.mouseButton.x, event.mouseButton.y));
        } else if (event.type == sf::Event::KeyPressed) {
            handleKeyPressed(event);
        }
        return;
    }

    switch (event.type) {
        case sf::Event::MouseButtonPressed:
            handleMousePressed(event);
            break;
        case sf::Event::MouseButtonReleased:
            handleMouseReleased(event);
            break;
        case sf::Event::MouseMoved:
            handleMouseMoved(event);
            break;
        case sf::Event::KeyPressed:
            handleKeyPressed(event);
            break;
        default:
            break;
    }
}

void GUI::handleMousePressed(const sf::Event& event) {
    if (event.mouseButton.button != sf::Mouse::Left) return;

    sf::Vector2f mousePos = mapToLogical(event.mouseButton.x, event.mouseButton.y);
    if (handleSidebarClick(mousePos)) {
        return;
    }

    if (!isCurrentPlayerHuman()) return;

    sf::Vector2i boardPixel(static_cast<int>(std::floor(mousePos.x)), static_cast<int>(std::floor(mousePos.y)));
    auto boardPos = renderer_.screenToBoard(boardPixel);
    if (!boardPos.has_value()) {
        clearSelection();
        return;
    }

    Position pos = boardPos.value();
    Piece piece = board_.getPiece(pos);

    if (selectedSquare_.has_value() && !currentLegalMoves_.empty()) {
        bool isLegalTarget = std::any_of(currentLegalMoves_.begin(), currentLegalMoves_.end(),
            [&pos](const Position& p) { return p == pos; });
        if (isLegalTarget) {
            tryMovePiece(selectedSquare_.value(), pos);
            return;
        }
    }

    if (piece.type != PieceType::None && piece.color == currentTurn_) {
        selectPiece(pos);
        isDragging_ = true;
        draggedFrom_ = pos;
        draggedPiece_ = DraggedPieceInfo{piece.type, piece.color};
        draggedPiecePos_ = mousePos;
    } else {
        clearSelection();
    }
}

void GUI::handleMouseReleased(const sf::Event& event) {
    if (event.mouseButton.button != sf::Mouse::Left) return;
    if (!isDragging_ || !draggedFrom_.has_value()) {
        isDragging_ = false;
        return;
    }

    sf::Vector2f mousePos = mapToLogical(event.mouseButton.x, event.mouseButton.y);
    sf::Vector2i boardPixel(static_cast<int>(std::floor(mousePos.x)), static_cast<int>(std::floor(mousePos.y)));
    auto boardPos = renderer_.screenToBoard(boardPixel);

    if (boardPos.has_value() && boardPos.value() != draggedFrom_.value()) {
        tryMovePiece(draggedFrom_.value(), boardPos.value());
    }

    isDragging_ = false;
    draggedFrom_ = std::nullopt;
    draggedPiece_ = std::nullopt;
}

void GUI::handleMouseMoved(const sf::Event& event) {
    if (isDragging_) {
        draggedPiecePos_ = mapToLogical(event.mouseMove.x, event.mouseMove.y);
    }
}

void GUI::handleKeyPressed(const sf::Event& event) {
    bool ctrl = event.key.control;

    if (ctrl && event.key.code == sf::Keyboard::Z) {
        undoMove();
    } else if (ctrl && event.key.code == sf::Keyboard::S) {
        saveGame();
    } else if (ctrl && event.key.code == sf::Keyboard::L) {
        loadGame();
    } else if (event.key.code == sf::Keyboard::R) {
        restartGame();
    }
}

void GUI::selectPiece(Position pos) {
    selectedSquare_ = pos;
    currentLegalMoves_ = getLegalMovePositions(pos);
}

void GUI::tryMovePiece(Position from, Position to) {
    auto legalMoves = GameLogic::generateLegalMoves(board_, currentTurn_);

    for (const auto& move : legalMoves) {
        if (move.from == from && move.to == to) {
            if (move.type == MoveType::Promotion) {
                pendingPromotionMove_ = move;
                awaitingPromotion_ = true;
                clearSelection();
                return;
            }

            executeMove(move);
            return;
        }
    }

    clearSelection();
}

void GUI::executeMove(Move move) {
    auto prevEP = board_.getEnPassantTarget();
    int prevHalf = board_.getHalfMoveClock();

    board_.makeMove(move);
    gameState_.addMove(move, prevEP, prevHalf);

    clearSelection();

    if (settings_.timerMinutes > 0.0f) {
        if (currentTurn_ == Color::White) {
            whiteTimer_.stop();
            blackTimer_.start();
        } else {
            blackTimer_.stop();
            whiteTimer_.start();
        }
    }

    switchTurn();
    checkGameState();

    if (gameOver_) {
        whiteTimer_.stop();
        blackTimer_.stop();
    } else if (!isCurrentPlayerHuman()) {
        startAITurn();
    }
}

void GUI::clearSelection() {
    selectedSquare_ = std::nullopt;
    currentLegalMoves_.clear();
    isDragging_ = false;
    draggedFrom_ = std::nullopt;
    draggedPiece_ = std::nullopt;
}

void GUI::switchTurn() {
    currentTurn_ = oppositeColor(currentTurn_);
    statusMessage_ = (currentTurn_ == Color::White) ? "White to move" : "Black to move";
}

void GUI::checkGameState() {
    if (GameLogic::isCheckmate(board_, currentTurn_)) {
        gameOver_ = true;
        Color winner = oppositeColor(currentTurn_);
        gameState_.setResult(winner == Color::White ? GameResult::WhiteWins : GameResult::BlackWins);
        gameOverMessage_ = (winner == Color::White) ? "White wins by checkmate!" : "Black wins by checkmate!";
        statusMessage_ = gameOverMessage_;
        return;
    }

    if (GameLogic::isStalemate(board_, currentTurn_)) {
        gameOver_ = true;
        gameState_.setResult(GameResult::Draw);
        gameOverMessage_ = "Draw by stalemate!";
        statusMessage_ = gameOverMessage_;
        return;
    }

    if (GameLogic::isFiftyMoveRule(board_)) {
        gameOver_ = true;
        gameState_.setResult(GameResult::Draw);
        gameOverMessage_ = "Draw by 50-move rule!";
        statusMessage_ = gameOverMessage_;
        return;
    }

    if (GameLogic::isInsufficientMaterial(board_)) {
        gameOver_ = true;
        gameState_.setResult(GameResult::Draw);
        gameOverMessage_ = "Draw by insufficient material!";
        statusMessage_ = gameOverMessage_;
        return;
    }

    if (GameLogic::isInCheck(board_, currentTurn_)) {
        statusMessage_ = (currentTurn_ == Color::White) ? "White is in check!" : "Black is in check!";
    }
}

void GUI::startAITurn() {
    aiThinking_ = true;
    aiClock_.restart();
}

void GUI::update(float dt) {
    if (gameOver_) return;

    if (settings_.timerMinutes > 0.0f) {
        if (currentTurn_ == Color::White) {
            whiteTimer_.update(dt);
            if (whiteTimer_.isExpired()) {
                gameOver_ = true;
                blackTimer_.stop();
                gameState_.setResult(GameResult::BlackWins);
                gameOverMessage_ = "Black wins on time!";
                statusMessage_ = gameOverMessage_;
                return;
            }
        } else {
            blackTimer_.update(dt);
            if (blackTimer_.isExpired()) {
                gameOver_ = true;
                whiteTimer_.stop();
                gameState_.setResult(GameResult::WhiteWins);
                gameOverMessage_ = "White wins on time!";
                statusMessage_ = gameOverMessage_;
                return;
            }
        }
    }

    if (aiThinking_ && aiPlayer_ && !awaitingPromotion_) {
        if (aiClock_.getElapsedTime().asSeconds() >= aiThinkDelay_) {
            aiThinking_ = false;
            Move aiMove = aiPlayer_->getBestMove(board_, currentTurn_);
            if (aiMove.from.isValid() && aiMove.to.isValid()) {
                executeMove(aiMove);
            } else {
                checkGameState();
            }
        }
    }
}

void GUI::draw() {
    sf::RectangleShape bg(sf::Vector2f(960.0f, 800.0f));
    bg.setFillColor(sf::Color(40, 42, 48));
    window_.draw(bg);

    renderer_.drawBoard();

    const auto& history = gameState_.getMoveHistory();
    if (!history.empty()) {
        renderer_.drawLastMove(history.back());
    }

    if (selectedSquare_.has_value()) {
        renderer_.drawSelectedSquare(selectedSquare_.value());
    }

    if (GameLogic::isInCheck(board_, currentTurn_)) {
        Position kingPos = board_.findKing(currentTurn_);
        if (kingPos.isValid()) {
            renderer_.drawCheck(kingPos);
        }
    }

    if (settings_.showLegalMoves && !currentLegalMoves_.empty()) {
        renderer_.drawHighlights(currentLegalMoves_, board_);
    }

    renderer_.drawPieces(board_, draggedPiecePos_, draggedPiece_, draggedFrom_);
    renderer_.drawTimers(whiteTimer_, blackTimer_, currentTurn_);
    renderer_.drawMoveHistory(history);
    drawSidebarButtons();
    renderer_.drawGameStatus(statusMessage_);

    if (awaitingPromotion_) {
        drawPromotionDialog();
    }
}

void GUI::drawPromotionDialog() {
    sf::RectangleShape overlay(sf::Vector2f(960.0f, 800.0f));
    overlay.setFillColor(sf::Color(0, 0, 0, 155));
    window_.draw(overlay);

    float dialogW = 320.0f;
    float dialogH = 128.0f;
    float dialogX = (960.0f - dialogW) / 2.0f;
    float dialogY = (800.0f - dialogH) / 2.0f;

    sf::RectangleShape dialogBg(sf::Vector2f(dialogW, dialogH));
    dialogBg.setPosition(dialogX, dialogY);
    dialogBg.setFillColor(sf::Color(48, 50, 56));
    dialogBg.setOutlineColor(sf::Color(220, 205, 170));
    dialogBg.setOutlineThickness(2.0f);
    window_.draw(dialogBg);

    sf::Text title;
    title.setFont(font_);
    title.setCharacterSize(18);
    title.setFillColor(sf::Color(240, 220, 180));
    title.setString("Choose Promotion Piece");
    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin(titleBounds.left + titleBounds.width / 2.0f, 0.0f);
    title.setPosition(dialogX + dialogW / 2.0f, dialogY + 12.0f);
    window_.draw(title);

    const std::string labels[] = {"Q", "R", "B", "N"};
    promotionButtons_.clear();

    float btnSize = 60.0f;
    float btnGap = 12.0f;
    float totalW = 4 * btnSize + 3 * btnGap;
    float startX = dialogX + (dialogW - totalW) / 2.0f;
    float btnY = dialogY + 48.0f;

    Color promColor = currentTurn_;
    Piece promPiece = board_.getPiece(pendingPromotionMove_.from);
    if (!promPiece.isEmpty()) {
        promColor = promPiece.color;
    }

    for (int i = 0; i < 4; ++i) {
        sf::RectangleShape btn(sf::Vector2f(btnSize, btnSize));
        btn.setPosition(startX + i * (btnSize + btnGap), btnY);
        if (promColor == Color::White) {
            btn.setFillColor(sf::Color(244, 242, 232));
            btn.setOutlineColor(sf::Color(60, 60, 60));
        } else {
            btn.setFillColor(sf::Color(55, 55, 60));
            btn.setOutlineColor(sf::Color(200, 200, 180));
        }
        btn.setOutlineThickness(2.0f);
        window_.draw(btn);
        promotionButtons_.push_back(btn);

        sf::Text label;
        label.setFont(font_);
        label.setCharacterSize(30);
        label.setStyle(sf::Text::Bold);
        label.setString(labels[i]);
        label.setFillColor(promColor == Color::White ? sf::Color(35, 35, 40) : sf::Color(240, 238, 224));
        sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
        label.setPosition(startX + i * (btnSize + btnGap) + btnSize / 2.0f, btnY + btnSize / 2.0f);
        window_.draw(label);
    }
}

void GUI::handlePromotionClick(sf::Vector2f mousePos) {
    PieceType choices[] = {PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight};

    for (size_t i = 0; i < promotionButtons_.size() && i < 4; ++i) {
        if (promotionButtons_[i].getGlobalBounds().contains(mousePos)) {
            Move promMove = pendingPromotionMove_;
            promMove.promotionPiece = choices[i];
            awaitingPromotion_ = false;
            executeMove(promMove);
            return;
        }
    }
}

bool GUI::isCurrentPlayerHuman() const {
    if (currentTurn_ == Color::White) {
        return whitePlayer_.isHuman();
    }
    return blackPlayer_.isHuman();
}

std::vector<Position> GUI::getLegalMovePositions(Position from) {
    auto allMoves = GameLogic::generateLegalMoves(board_, currentTurn_);
    std::vector<Position> targets;
    for (const auto& move : allMoves) {
        if (move.from == from) {
            if (std::find(targets.begin(), targets.end(), move.to) == targets.end()) {
                targets.push_back(move.to);
            }
        }
    }
    return targets;
}

void GUI::undoMove() {
    if (!gameState_.canUndo()) return;

    aiThinking_ = false;
    awaitingPromotion_ = false;

    if (settings_.mode == GameMode::PlayerVsAI) {
        // Undo AI move if it's currently human's turn, then undo human's move
        if (isCurrentPlayerHuman() && gameState_.getMoveHistory().size() >= 2) {
            gameState_.undoLastMove(board_);
            gameState_.undoLastMove(board_);
        } else if (!isCurrentPlayerHuman()) {
            // Undo human's move while AI was thinking
            gameState_.undoLastMove(board_);
        } else {
            return;
        }
    } else {
        gameState_.undoLastMove(board_);
    }

    currentTurn_ = gameState_.getCurrentTurn();
    gameOver_ = false;
    gameOverMessage_.clear();
    clearSelection();

    if (settings_.timerMinutes > 0.0f) {
        if (currentTurn_ == Color::White) {
            blackTimer_.stop();
            whiteTimer_.start();
        } else {
            whiteTimer_.stop();
            blackTimer_.start();
        }
    }

    statusMessage_ = (currentTurn_ == Color::White) ? "White to move" : "Black to move";
    if (GameLogic::isInCheck(board_, currentTurn_)) {
        statusMessage_ = (currentTurn_ == Color::White) ? "White is in check!" : "Black is in check!";
    }
}

void GUI::saveGame() {
    if (gameState_.saveToFile("savegame.chess", board_,
                              whiteTimer_.getTimeRemaining(),
                              blackTimer_.getTimeRemaining())) {
        statusMessage_ = "Game saved to savegame.chess!";
    } else {
        statusMessage_ = "Failed to save game!";
    }
}

void GUI::loadGame() {
    float wTime = settings_.timerMinutes * 60.0f;
    float bTime = settings_.timerMinutes * 60.0f;
    if (gameState_.loadFromFile("savegame.chess", board_, &wTime, &bTime)) {
        aiThinking_ = false;
        awaitingPromotion_ = false;
        currentTurn_ = gameState_.getCurrentTurn();
        gameOver_ = (gameState_.getResult() != GameResult::Ongoing);
        gameOverMessage_.clear();
        clearSelection();

        if (settings_.timerMinutes > 0.0f) {
            whiteTimer_.setTimeRemaining(wTime);
            blackTimer_.setTimeRemaining(bTime);
            if (!gameOver_) {
                if (currentTurn_ == Color::White) {
                    blackTimer_.stop();
                    whiteTimer_.start();
                } else {
                    whiteTimer_.stop();
                    blackTimer_.start();
                }
            }
        }

        statusMessage_ = "Game loaded!";
        checkGameState();
        if (!gameOver_ && !isCurrentPlayerHuman()) {
            startAITurn();
        }
    } else {
        statusMessage_ = "No saved game found (savegame.chess)";
    }
}

void GUI::restartGame() {
    board_.setupInitialPosition();
    gameState_.clear();
    currentTurn_ = Color::White;
    gameOver_ = false;
    gameOverMessage_.clear();
    awaitingPromotion_ = false;
    clearSelection();
    statusMessage_ = "White to move";
    aiThinking_ = false;

    if (settings_.timerMinutes > 0.0f) {
        whiteTimer_.reset(settings_.timerMinutes * 60.0f);
        blackTimer_.reset(settings_.timerMinutes * 60.0f);
        whiteTimer_.start();
    }

    if (!isCurrentPlayerHuman()) {
        startAITurn();
    }
}

bool GUI::isGameOver() const {
    return gameOver_;
}

std::string GUI::getGameOverMessage() const {
    return gameOverMessage_;
}

bool GUI::shouldReturnToMenu() const {
    return returnToMenu_;
}

} // namespace chess
