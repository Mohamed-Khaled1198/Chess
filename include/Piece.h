#pragma once

#include <string>

namespace chess {

enum class PieceType { None, King, Queen, Rook, Bishop, Knight, Pawn };
enum class Color { White, Black, None };

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::None;
    bool hasMoved = false;

    bool operator==(const Piece& other) const {
        return type == other.type && color == other.color;
    }

    bool operator!=(const Piece& other) const {
        return !(*this == other);
    }

    bool isEmpty() const {
        return type == PieceType::None;
    }

    bool isColor(Color c) const {
        return color == c;
    }

    /// Material value used by AI evaluation.
    int value() const {
        switch (type) {
            case PieceType::Pawn:   return 100;
            case PieceType::Knight: return 320;
            case PieceType::Bishop: return 330;
            case PieceType::Rook:   return 500;
            case PieceType::Queen:  return 900;
            case PieceType::King:   return 20000;
            default:                return 0;
        }
    }

    char toChar() const {
        char c = ' ';
        switch (type) {
            case PieceType::King:   c = 'K'; break;
            case PieceType::Queen:  c = 'Q'; break;
            case PieceType::Rook:   c = 'R'; break;
            case PieceType::Bishop: c = 'B'; break;
            case PieceType::Knight: c = 'N'; break;
            case PieceType::Pawn:   c = 'P'; break;
            default:                c = '.'; break;
        }
        if (color == Color::Black && c != '.') {
            c = static_cast<char>(c + 32); // lowercase for black
        }
        return c;
    }

    static Piece fromChar(char c) {
        Piece p;
        if (c == '.') return p;

        if (c >= 'a' && c <= 'z') {
            p.color = Color::Black;
            c = static_cast<char>(c - 32);
        } else {
            p.color = Color::White;
        }

        switch (c) {
            case 'K': p.type = PieceType::King;   break;
            case 'Q': p.type = PieceType::Queen;  break;
            case 'R': p.type = PieceType::Rook;   break;
            case 'B': p.type = PieceType::Bishop; break;
            case 'N': p.type = PieceType::Knight; break;
            case 'P': p.type = PieceType::Pawn;   break;
            default:  p.type = PieceType::None; p.color = Color::None; break;
        }
        return p;
    }
};

inline Color oppositeColor(Color c) {
    if (c == Color::White) return Color::Black;
    if (c == Color::Black) return Color::White;
    return Color::None;
}

inline std::string colorToString(Color c) {
    switch (c) {
        case Color::White: return "White";
        case Color::Black: return "Black";
        default:           return "None";
    }
}

inline std::string pieceTypeToString(PieceType pt) {
    switch (pt) {
        case PieceType::King:   return "King";
        case PieceType::Queen:  return "Queen";
        case PieceType::Rook:   return "Rook";
        case PieceType::Bishop: return "Bishop";
        case PieceType::Knight: return "Knight";
        case PieceType::Pawn:   return "Pawn";
        default:                return "None";
    }
}

} // namespace chess
