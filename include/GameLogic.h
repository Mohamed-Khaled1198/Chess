#pragma once

#include "Board.h"
#include "Move.h"
#include <vector>

namespace chess {

class GameLogic {
public:
    /// Generate all pseudo-legal moves for the given color (ignoring check).
    static std::vector<Move> generatePseudoLegalMoves(const Board& board, Color color);

    /// Generate all legal moves for the given color (filtered for check).
    static std::vector<Move> generateLegalMoves(Board& board, Color color);

    /// Check if a square is attacked by any piece of the given color.
    static bool isSquareAttacked(const Board& board, Position pos, Color byColor);

    /// Check if the given color's king is currently in check.
    static bool isInCheck(const Board& board, Color color);

    /// Check if the given color is in checkmate.
    static bool isCheckmate(Board& board, Color color);

    /// Check if the given color is in stalemate.
    static bool isStalemate(Board& board, Color color);

    /// Validate a specific move (checks if it's in the legal moves list).
    static bool isValidMove(Board& board, const Move& move);

    /// Check the 50-move rule (100 half-moves without capture or pawn move).
    static bool isFiftyMoveRule(const Board& board);

    /// Check if the position has insufficient material for checkmate.
    static bool isInsufficientMaterial(const Board& board);

private:
    /// Generate pseudo-legal moves for a specific piece at the given position.
    static void generatePawnMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves);
    static void generateKnightMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves);
    static void generateBishopMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves);
    static void generateRookMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves);
    static void generateQueenMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves);
    static void generateKingMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves);

    /// Helper: generate sliding moves along given directions.
    static void generateSlidingMoves(const Board& board, Position pos, Color color,
                                     const std::vector<std::pair<int,int>>& directions,
                                     std::vector<Move>& moves);

    /// Helper: add a move if the target is valid and empty or enemy.
    static void addMoveIfValid(const Board& board, Position from, Position to, Color color,
                               std::vector<Move>& moves);
};

} // namespace chess
