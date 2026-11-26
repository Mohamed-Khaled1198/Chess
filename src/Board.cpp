#include "Board.h"
#include <sstream>

namespace chess {

Board::Board() {
    clear();
}

void Board::clear() {
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            grid_[r][c] = Piece{};
        }
    }
    enPassantTarget_ = std::nullopt;
    halfMoveClock_ = 0;
    fullMoveNumber_ = 1;
}

void Board::setupInitialPosition() {
    clear();

    // White pieces (row 0 = rank 1)
    grid_[0][0] = {PieceType::Rook,   Color::White, false};
    grid_[0][1] = {PieceType::Knight, Color::White, false};
    grid_[0][2] = {PieceType::Bishop, Color::White, false};
    grid_[0][3] = {PieceType::Queen,  Color::White, false};
    grid_[0][4] = {PieceType::King,   Color::White, false};
    grid_[0][5] = {PieceType::Bishop, Color::White, false};
    grid_[0][6] = {PieceType::Knight, Color::White, false};
    grid_[0][7] = {PieceType::Rook,   Color::White, false};
    for (int c = 0; c < 8; ++c) {
        grid_[1][c] = {PieceType::Pawn, Color::White, false};
    }

    // Black pieces (row 7 = rank 8)
    grid_[7][0] = {PieceType::Rook,   Color::Black, false};
    grid_[7][1] = {PieceType::Knight, Color::Black, false};
    grid_[7][2] = {PieceType::Bishop, Color::Black, false};
    grid_[7][3] = {PieceType::Queen,  Color::Black, false};
    grid_[7][4] = {PieceType::King,   Color::Black, false};
    grid_[7][5] = {PieceType::Bishop, Color::Black, false};
    grid_[7][6] = {PieceType::Knight, Color::Black, false};
    grid_[7][7] = {PieceType::Rook,   Color::Black, false};
    for (int c = 0; c < 8; ++c) {
        grid_[6][c] = {PieceType::Pawn, Color::Black, false};
    }
}

Piece Board::getPiece(Position pos) const {
    if (!pos.isValid()) return Piece{};
    return grid_[pos.row][pos.col];
}

void Board::setPiece(Position pos, Piece piece) {
    if (pos.isValid()) {
        grid_[pos.row][pos.col] = piece;
    }
}

void Board::makeMove(Move& move) {
    Piece movingPiece = getPiece(move.from);
    Piece targetPiece = getPiece(move.to);

    // Fill in move metadata for undo
    move.movedPiece = movingPiece;
    move.capturedPiece = targetPiece;
    move.wasFirstMove = !movingPiece.hasMoved;

    // Update half-move clock
    if (movingPiece.type == PieceType::Pawn || !targetPiece.isEmpty()) {
        halfMoveClock_ = 0;
    } else {
        halfMoveClock_++;
    }

    // Clear en passant from previous move (will be set below if applicable)
    enPassantTarget_ = std::nullopt;

    switch (move.type) {
        case MoveType::Normal: {
            movingPiece.hasMoved = true;
            setPiece(move.to, movingPiece);
            setPiece(move.from, Piece{});

            // Check for pawn double push to set en passant target
            if (movingPiece.type == PieceType::Pawn) {
                int diff = move.to.row - move.from.row;
                if (diff == 2 || diff == -2) {
                    int epRow = (move.from.row + move.to.row) / 2;
                    enPassantTarget_ = Position{epRow, move.from.col};
                }
            }
            break;
        }
        case MoveType::Castle: {
            // Move the king
            movingPiece.hasMoved = true;
            setPiece(move.to, movingPiece);
            setPiece(move.from, Piece{});

            // Move the rook
            if (move.to.col > move.from.col) {
                // Kingside: rook from col 7 to col 5
                Position rookFrom{move.from.row, 7};
                Position rookTo{move.from.row, 5};
                Piece rook = getPiece(rookFrom);
                rook.hasMoved = true;
                setPiece(rookTo, rook);
                setPiece(rookFrom, Piece{});
            } else {
                // Queenside: rook from col 0 to col 3
                Position rookFrom{move.from.row, 0};
                Position rookTo{move.from.row, 3};
                Piece rook = getPiece(rookFrom);
                rook.hasMoved = true;
                setPiece(rookTo, rook);
                setPiece(rookFrom, Piece{});
            }
            break;
        }
        case MoveType::EnPassant: {
            movingPiece.hasMoved = true;
            setPiece(move.to, movingPiece);
            setPiece(move.from, Piece{});

            // Remove the captured pawn (it's on the same row as 'from', same col as 'to')
            Position capturedPawnPos{move.from.row, move.to.col};
            move.capturedPiece = getPiece(capturedPawnPos);
            setPiece(capturedPawnPos, Piece{});
            break;
        }
        case MoveType::Promotion: {
            Piece promoted;
            promoted.type = move.promotionPiece;
            promoted.color = movingPiece.color;
            promoted.hasMoved = true;
            setPiece(move.to, promoted);
            setPiece(move.from, Piece{});
            break;
        }
    }

    // Update full move number
    if (movingPiece.color == Color::Black) {
        fullMoveNumber_++;
    }
}

void Board::unmakeMove(const Move& move) {
    // Restore the moving piece (with its original hasMoved state)
    Piece originalPiece = move.movedPiece;
    if (move.wasFirstMove) {
        originalPiece.hasMoved = false;
    }

    switch (move.type) {
        case MoveType::Normal: {
            setPiece(move.from, originalPiece);
            setPiece(move.to, move.capturedPiece);
            break;
        }
        case MoveType::Castle: {
            // Restore king
            setPiece(move.from, originalPiece);
            setPiece(move.to, Piece{});

            // Restore rook
            if (move.to.col > move.from.col) {
                // Kingside: rook goes back from col 5 to col 7
                Position rookTo{move.from.row, 5};
                Position rookFrom{move.from.row, 7};
                Piece rook = getPiece(rookTo);
                rook.hasMoved = false; // rook was unmoved before castling
                setPiece(rookFrom, rook);
                setPiece(rookTo, Piece{});
            } else {
                // Queenside: rook goes back from col 3 to col 0
                Position rookTo{move.from.row, 3};
                Position rookFrom{move.from.row, 0};
                Piece rook = getPiece(rookTo);
                rook.hasMoved = false;
                setPiece(rookFrom, rook);
                setPiece(rookTo, Piece{});
            }
            break;
        }
        case MoveType::EnPassant: {
            setPiece(move.from, originalPiece);
            setPiece(move.to, Piece{}); // en passant target square was empty
            // Restore the captured pawn
            Position capturedPawnPos{move.from.row, move.to.col};
            setPiece(capturedPawnPos, move.capturedPiece);
            break;
        }
        case MoveType::Promotion: {
            setPiece(move.from, originalPiece);
            setPiece(move.to, move.capturedPiece);
            break;
        }
    }

    // Restore full move number
    if (move.movedPiece.color == Color::Black) {
        fullMoveNumber_--;
    }

    // Note: halfMoveClock_ is not perfectly restored here.
    // For perfect undo, the caller (GameState) should track it.
}

Position Board::findKing(Color color) const {
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            const Piece& p = grid_[r][c];
            if (p.type == PieceType::King && p.color == color) {
                return {r, c};
            }
        }
    }
    return {-1, -1}; // should never happen in a valid game
}

std::vector<Position> Board::getAllPieces(Color color) const {
    std::vector<Position> positions;
    positions.reserve(16);
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (grid_[r][c].color == color) {
                positions.push_back({r, c});
            }
        }
    }
    return positions;
}

std::optional<Position> Board::getEnPassantTarget() const {
    return enPassantTarget_;
}

void Board::setEnPassantTarget(std::optional<Position> target) {
    enPassantTarget_ = target;
}

std::string Board::serialize() const {
    std::ostringstream oss;
    // Board grid
    for (int r = 7; r >= 0; --r) {
        for (int c = 0; c < 8; ++c) {
            oss << grid_[r][c].toChar();
        }
        oss << '\n';
    }
    // hasMoved flags (separate line for each row)
    for (int r = 7; r >= 0; --r) {
        for (int c = 0; c < 8; ++c) {
            oss << (grid_[r][c].hasMoved ? '1' : '0');
        }
        oss << '\n';
    }
    // En passant target
    if (enPassantTarget_.has_value()) {
        oss << enPassantTarget_->toAlgebraic() << '\n';
    } else {
        oss << "-\n";
    }
    // Clocks
    oss << halfMoveClock_ << '\n';
    oss << fullMoveNumber_ << '\n';
    return oss.str();
}

void Board::deserialize(const std::string& data) {
    clear();
    std::istringstream iss(data);
    std::string line;

    // Read grid (from rank 8 down to rank 1)
    for (int r = 7; r >= 0; --r) {
        if (!std::getline(iss, line)) return;
        for (int c = 0; c < 8 && c < static_cast<int>(line.size()); ++c) {
            grid_[r][c] = Piece::fromChar(line[c]);
        }
    }

    // Read hasMoved flags
    for (int r = 7; r >= 0; --r) {
        if (!std::getline(iss, line)) return;
        for (int c = 0; c < 8 && c < static_cast<int>(line.size()); ++c) {
            grid_[r][c].hasMoved = (line[c] == '1');
        }
    }

    // Read en passant target
    if (std::getline(iss, line)) {
        if (line != "-" && line.size() >= 2) {
            enPassantTarget_ = Position::fromAlgebraic(line);
        } else {
            enPassantTarget_ = std::nullopt;
        }
    }

    // Read clocks
    if (std::getline(iss, line)) {
        halfMoveClock_ = std::stoi(line);
    }
    if (std::getline(iss, line)) {
        fullMoveNumber_ = std::stoi(line);
    }
}

int Board::getHalfMoveClock() const {
    return halfMoveClock_;
}

void Board::setHalfMoveClock(int clock) {
    halfMoveClock_ = clock;
}

int Board::getFullMoveNumber() const {
    return fullMoveNumber_;
}

void Board::setFullMoveNumber(int num) {
    fullMoveNumber_ = num;
}

} // namespace chess
