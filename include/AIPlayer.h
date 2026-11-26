#pragma once

#include "Board.h"
#include "Move.h"
#include "GameLogic.h"
#include <vector>

namespace chess {

enum class Difficulty { Easy, Medium, Hard };

class AIPlayer {
public:
    explicit AIPlayer(Difficulty difficulty = Difficulty::Medium);

    /// Get the best move for the given color using minimax with alpha-beta pruning.
    Move getBestMove(Board& board, Color color);

    /// Set difficulty (changes search depth).
    void setDifficulty(Difficulty difficulty);
    Difficulty getDifficulty() const;

private:
    Difficulty difficulty_;
    int maxDepth_;

    /// Minimax with alpha-beta pruning. Returns evaluation score.
    int minimax(Board& board, int depth, int alpha, int beta,
                bool isMaximizing, Color aiColor);

    /// Evaluate the board from the perspective of the given color.
    int evaluateBoard(const Board& board, Color aiColor) const;

    /// Evaluate a single piece's positional value using piece-square tables.
    int evaluatePiecePosition(PieceType type, Color color, Position pos) const;

    /// Order moves for better alpha-beta pruning (captures first).
    void orderMoves(const Board& board, std::vector<Move>& moves) const;

    /// Get search depth for current difficulty.
    static int depthForDifficulty(Difficulty d);
};

} // namespace chess
