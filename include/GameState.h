#pragma once

#include "Board.h"
#include "Move.h"
#include "Piece.h"
#include <optional>
#include <string>
#include <vector>

namespace chess {

enum class GameResult {
    Ongoing,
    WhiteWins,
    BlackWins,
    Draw
};

class GameState {
public:
    struct HistoryEntry {
        Move move;
        std::optional<Position> previousEnPassantTarget;
        int previousHalfMoveClock = 0;
    };

    GameState();

    void addMove(const Move& move,
                 std::optional<Position> prevEnPassant = std::nullopt,
                 int prevHalfMoveClock = 0);

    bool undoLastMove(Board& board);
    bool canUndo() const;

    const std::vector<Move>& getMoveHistory() const;
    Color getCurrentTurn() const;
    void setCurrentTurn(Color turn);

    GameResult getResult() const;
    void setResult(GameResult result);

    void clear();

    bool saveToFile(const std::string& filename, const Board& board,
                    float whiteTimeRemaining = 0.0f,
                    float blackTimeRemaining = 0.0f) const;
    bool loadFromFile(const std::string& filename, Board& board,
                      float* whiteTimeRemaining = nullptr,
                      float* blackTimeRemaining = nullptr);

private:
    std::vector<Move> moveHistory_;
    std::vector<HistoryEntry> undoStack_;
    Color currentTurn_ = Color::White;
    GameResult result_ = GameResult::Ongoing;
};

} // namespace chess
