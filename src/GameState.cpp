#include "GameState.h"

#include <fstream>
#include <sstream>

namespace chess {

GameState::GameState()
    : currentTurn_(Color::White)
    , result_(GameResult::Ongoing)
{
}

void GameState::addMove(const Move& move,
                        std::optional<Position> prevEnPassant,
                        int prevHalfMoveClock) {
    moveHistory_.push_back(move);
    undoStack_.push_back(HistoryEntry{move, prevEnPassant, prevHalfMoveClock});
    currentTurn_ = oppositeColor(currentTurn_);
}

bool GameState::undoLastMove(Board& board) {
    if (undoStack_.empty()) {
        return false;
    }

    HistoryEntry entry = undoStack_.back();
    undoStack_.pop_back();
    moveHistory_.pop_back();

    board.unmakeMove(entry.move);
    board.setEnPassantTarget(entry.previousEnPassantTarget);
    board.setHalfMoveClock(entry.previousHalfMoveClock);

    currentTurn_ = oppositeColor(currentTurn_);
    result_ = GameResult::Ongoing;
    return true;
}

bool GameState::canUndo() const {
    return !undoStack_.empty();
}

const std::vector<Move>& GameState::getMoveHistory() const {
    return moveHistory_;
}

Color GameState::getCurrentTurn() const {
    return currentTurn_;
}

void GameState::setCurrentTurn(Color turn) {
    currentTurn_ = turn;
}

GameResult GameState::getResult() const {
    return result_;
}

void GameState::setResult(GameResult result) {
    result_ = result;
}

void GameState::clear() {
    moveHistory_.clear();
    undoStack_.clear();
    currentTurn_ = Color::White;
    result_ = GameResult::Ongoing;
}

bool GameState::saveToFile(const std::string& filename, const Board& board,
                           float whiteTimeRemaining,
                           float blackTimeRemaining) const {
    std::ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    out << "CHESS_SAVE_V1\n";
    out << static_cast<int>(currentTurn_) << ' '
        << static_cast<int>(result_) << ' '
        << whiteTimeRemaining << ' '
        << blackTimeRemaining << '\n';

    out << moveHistory_.size() << '\n';
    for (const auto& m : moveHistory_) {
        out << m.serialize() << '\n';
    }

    // Also store serialized board snapshot for verification/fallback
    out << "---BOARD---\n";
    out << board.serialize();

    return out.good();
}

bool GameState::loadFromFile(const std::string& filename, Board& board,
                             float* whiteTimeRemaining,
                             float* blackTimeRemaining) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    std::string header;
    if (!std::getline(in, header) || header != "CHESS_SAVE_V1") {
        return false;
    }

    std::string metaLine;
    if (!std::getline(in, metaLine)) {
        return false;
    }

    int turnInt = 0;
    int resultInt = 0;
    float wTime = 0.0f;
    float bTime = 0.0f;
    {
        std::istringstream iss(metaLine);
        if (!(iss >> turnInt >> resultInt >> wTime >> bTime)) {
            return false;
        }
    }

    std::string countLine;
    if (!std::getline(in, countLine)) {
        return false;
    }
    size_t moveCount = 0;
    try {
        moveCount = static_cast<size_t>(std::stoul(countLine));
    } catch (...) {
        return false;
    }

    std::vector<Move> loadedMoves;
    loadedMoves.reserve(moveCount);
    for (size_t i = 0; i < moveCount; ++i) {
        std::string moveLine;
        if (!std::getline(in, moveLine)) {
            return false;
        }
        loadedMoves.push_back(Move::deserialize(moveLine));
    }

    // Replay moves from initial position so undo stack is completely valid
    clear();
    board.setupInitialPosition();
    for (auto m : loadedMoves) {
        auto prevEP = board.getEnPassantTarget();
        int prevHalf = board.getHalfMoveClock();
        board.makeMove(m);
        addMove(m, prevEP, prevHalf);
    }

    currentTurn_ = static_cast<Color>(turnInt);
    result_ = static_cast<GameResult>(resultInt);
    if (whiteTimeRemaining) *whiteTimeRemaining = wTime;
    if (blackTimeRemaining) *blackTimeRemaining = bTime;

    return true;
}

} // namespace chess
