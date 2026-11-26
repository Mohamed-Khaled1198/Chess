#pragma once

#include "Piece.h"
#include <string>

namespace chess {

struct Position {
    int row = -1;
    int col = -1;

    bool isValid() const {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }

    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }

    bool operator!=(const Position& other) const {
        return !(*this == other);
    }

    /// Convert to algebraic notation, e.g. "e4"
    std::string toAlgebraic() const {
        if (!isValid()) return "??";
        char file = static_cast<char>('a' + col);
        char rank = static_cast<char>('1' + row);
        return std::string(1, file) + std::string(1, rank);
    }

    /// Parse from algebraic notation, e.g. "e4" -> Position{3, 4}
    static Position fromAlgebraic(const std::string& s) {
        if (s.size() < 2) return {-1, -1};
        int c = s[0] - 'a';
        int r = s[1] - '1';
        return {r, c};
    }
};

enum class MoveType { Normal, Castle, EnPassant, Promotion };

struct Move {
    Position from;
    Position to;
    MoveType type = MoveType::Normal;
    PieceType promotionPiece = PieceType::Queen;
    Piece capturedPiece;    // filled in by Board::makeMove
    Piece movedPiece;       // filled in by Board::makeMove
    bool wasFirstMove = false; // was this the moved piece's first move? (for undo)

    bool operator==(const Move& other) const {
        return from == other.from && to == other.to && type == other.type &&
               promotionPiece == other.promotionPiece;
    }

    /// Generate a human-readable notation string.
    std::string toNotation() const {
        std::string result;

        if (type == MoveType::Castle) {
            if (to.col > from.col) {
                result = "O-O";   // kingside
            } else {
                result = "O-O-O"; // queenside
            }
            return result;
        }

        // Piece letter (omit for pawn)
        switch (movedPiece.type) {
            case PieceType::King:   result += "K"; break;
            case PieceType::Queen:  result += "Q"; break;
            case PieceType::Rook:   result += "R"; break;
            case PieceType::Bishop: result += "B"; break;
            case PieceType::Knight: result += "N"; break;
            case PieceType::Pawn:
                if (!capturedPiece.isEmpty() || type == MoveType::EnPassant) {
                    result += std::string(1, static_cast<char>('a' + from.col));
                }
                break;
            default: break;
        }

        // Capture indicator
        if (!capturedPiece.isEmpty() || type == MoveType::EnPassant) {
            result += "x";
        }

        result += to.toAlgebraic();

        // Promotion indicator
        if (type == MoveType::Promotion) {
            result += "=";
            switch (promotionPiece) {
                case PieceType::Queen:  result += "Q"; break;
                case PieceType::Rook:   result += "R"; break;
                case PieceType::Bishop: result += "B"; break;
                case PieceType::Knight: result += "N"; break;
                default: break;
            }
        }

        return result;
    }

    /// Serialize move to a compact string for save/load.
    std::string serialize() const {
        std::string s = from.toAlgebraic() + to.toAlgebraic();
        s += " " + std::to_string(static_cast<int>(type));
        s += " " + std::to_string(static_cast<int>(promotionPiece));
        s += " " + std::string(1, capturedPiece.toChar());
        s += " " + std::string(1, movedPiece.toChar());
        s += " " + std::to_string(wasFirstMove ? 1 : 0);
        return s;
    }

    /// Deserialize move from compact string.
    static Move deserialize(const std::string& s) {
        Move m;
        if (s.size() < 4) return m;
        m.from = Position::fromAlgebraic(s.substr(0, 2));
        m.to = Position::fromAlgebraic(s.substr(2, 2));

        // Parse remaining fields
        size_t pos = 5; // skip space after coordinates
        if (pos < s.size()) {
            int typeInt = 0;
            size_t nextSpace = s.find(' ', pos);
            if (nextSpace != std::string::npos) {
                typeInt = std::stoi(s.substr(pos, nextSpace - pos));
                m.type = static_cast<MoveType>(typeInt);
                pos = nextSpace + 1;
            }
        }
        if (pos < s.size()) {
            size_t nextSpace = s.find(' ', pos);
            if (nextSpace != std::string::npos) {
                int promInt = std::stoi(s.substr(pos, nextSpace - pos));
                m.promotionPiece = static_cast<PieceType>(promInt);
                pos = nextSpace + 1;
            }
        }
        if (pos < s.size()) {
            size_t nextSpace = s.find(' ', pos);
            if (nextSpace != std::string::npos) {
                m.capturedPiece = Piece::fromChar(s[pos]);
                pos = nextSpace + 1;
            }
        }
        if (pos < s.size()) {
            size_t nextSpace = s.find(' ', pos);
            if (nextSpace != std::string::npos) {
                m.movedPiece = Piece::fromChar(s[pos]);
                pos = nextSpace + 1;
            } else {
                m.movedPiece = Piece::fromChar(s[pos]);
                pos = s.size();
            }
        }
        if (pos < s.size()) {
            m.wasFirstMove = (s[pos] == '1');
        }
        return m;
    }
};

} // namespace chess
