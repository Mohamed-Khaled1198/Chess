#pragma once

#include "Piece.h"
#include "Move.h"
#include <array>
#include <vector>
#include <string>
#include <optional>

namespace chess {

class Board {
public:
    Board();

    /// Set up the standard initial chess position.
    void setupInitialPosition();

    /// Clear the board to empty.
    void clear();

    /// Get piece at the given position. Returns empty piece if invalid.
    Piece getPiece(Position pos) const;

    /// Set piece at the given position.
    void setPiece(Position pos, Piece piece);

    /// Execute a move on the board. Fills in capturedPiece, movedPiece, wasFirstMove.
    void makeMove(Move& move);

    /// Reverse a previously made move.
    void unmakeMove(const Move& move);

    /// Find the position of the king of the given color.
    Position findKing(Color color) const;

    /// Get positions of all pieces of the given color.
    std::vector<Position> getAllPieces(Color color) const;

    /// En passant target square. Set after a pawn double-push.
    std::optional<Position> getEnPassantTarget() const;
    void setEnPassantTarget(std::optional<Position> target);

    /// Serialize the board to a string for save/load.
    std::string serialize() const;

    /// Deserialize the board from a string.
    void deserialize(const std::string& data);

    /// Half-move clock for 50-move rule (incremented on non-pawn, non-capture moves).
    int getHalfMoveClock() const;
    void setHalfMoveClock(int clock);

    /// Full move number (starts at 1, incremented after black's move).
    int getFullMoveNumber() const;
    void setFullMoveNumber(int num);

private:
    std::array<std::array<Piece, 8>, 8> grid_;
    std::optional<Position> enPassantTarget_;
    int halfMoveClock_ = 0;
    int fullMoveNumber_ = 1;
};

} // namespace chess
