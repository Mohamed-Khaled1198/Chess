#include "GameLogic.h"
#include <algorithm>
#include <cmath>

namespace chess {

// ============================================================
// Pseudo-legal move generation
// ============================================================

std::vector<Move> GameLogic::generatePseudoLegalMoves(const Board& board, Color color) {
    std::vector<Move> moves;
    moves.reserve(64); // typical game has ~30 legal moves

    auto pieces = board.getAllPieces(color);
    for (const auto& pos : pieces) {
        Piece piece = board.getPiece(pos);
        switch (piece.type) {
            case PieceType::Pawn:   generatePawnMoves(board, pos, color, moves);   break;
            case PieceType::Knight: generateKnightMoves(board, pos, color, moves); break;
            case PieceType::Bishop: generateBishopMoves(board, pos, color, moves); break;
            case PieceType::Rook:   generateRookMoves(board, pos, color, moves);   break;
            case PieceType::Queen:  generateQueenMoves(board, pos, color, moves);  break;
            case PieceType::King:   generateKingMoves(board, pos, color, moves);   break;
            default: break;
        }
    }
    return moves;
}

// ============================================================
// Legal move generation (filter pseudo-legal by check test)
// ============================================================

std::vector<Move> GameLogic::generateLegalMoves(Board& board, Color color) {
    auto pseudoLegal = generatePseudoLegalMoves(board, color);
    std::vector<Move> legal;
    legal.reserve(pseudoLegal.size());

    // Save board clock / en passant state
    auto savedEP = board.getEnPassantTarget();
    int savedHalf = board.getHalfMoveClock();

    for (auto& move : pseudoLegal) {
        // Try the move on the actual board
        board.makeMove(move);

        // Check if our own king is in check after the move
        if (!isInCheck(board, color)) {
            legal.push_back(move);
        }

        // Undo the move
        board.unmakeMove(move);

        // Restore en passant & half-move clock state
        board.setEnPassantTarget(savedEP);
        board.setHalfMoveClock(savedHalf);
    }

    return legal;
}

// ============================================================
// Square attack detection
// ============================================================

bool GameLogic::isSquareAttacked(const Board& board, Position pos, Color byColor) {
    // Check knight attacks
    static const std::pair<int,int> knightOffsets[] = {
        {-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}
    };
    for (auto [dr, dc] : knightOffsets) {
        Position p{pos.row + dr, pos.col + dc};
        if (p.isValid()) {
            Piece piece = board.getPiece(p);
            if (piece.type == PieceType::Knight && piece.color == byColor) {
                return true;
            }
        }
    }

    // Check pawn attacks
    int pawnDir = (byColor == Color::White) ? 1 : -1;
    // A pawn at (pos.row - pawnDir, pos.col ± 1) would attack 'pos'
    for (int dc : {-1, 1}) {
        Position p{pos.row - pawnDir, pos.col + dc};
        if (p.isValid()) {
            Piece piece = board.getPiece(p);
            if (piece.type == PieceType::Pawn && piece.color == byColor) {
                return true;
            }
        }
    }

    // Check king attacks
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            Position p{pos.row + dr, pos.col + dc};
            if (p.isValid()) {
                Piece piece = board.getPiece(p);
                if (piece.type == PieceType::King && piece.color == byColor) {
                    return true;
                }
            }
        }
    }

    // Check sliding attacks (rook/queen on ranks and files)
    static const std::pair<int,int> rookDirs[] = {{0,1},{0,-1},{1,0},{-1,0}};
    for (auto [dr, dc] : rookDirs) {
        for (int i = 1; i < 8; ++i) {
            Position p{pos.row + dr * i, pos.col + dc * i};
            if (!p.isValid()) break;
            Piece piece = board.getPiece(p);
            if (!piece.isEmpty()) {
                if (piece.color == byColor &&
                    (piece.type == PieceType::Rook || piece.type == PieceType::Queen)) {
                    return true;
                }
                break; // blocked
            }
        }
    }

    // Check sliding attacks (bishop/queen on diagonals)
    static const std::pair<int,int> bishopDirs[] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    for (auto [dr, dc] : bishopDirs) {
        for (int i = 1; i < 8; ++i) {
            Position p{pos.row + dr * i, pos.col + dc * i};
            if (!p.isValid()) break;
            Piece piece = board.getPiece(p);
            if (!piece.isEmpty()) {
                if (piece.color == byColor &&
                    (piece.type == PieceType::Bishop || piece.type == PieceType::Queen)) {
                    return true;
                }
                break; // blocked
            }
        }
    }

    return false;
}

// ============================================================
// Check / Checkmate / Stalemate
// ============================================================

bool GameLogic::isInCheck(const Board& board, Color color) {
    Position kingPos = board.findKing(color);
    if (!kingPos.isValid()) return false;
    return isSquareAttacked(board, kingPos, oppositeColor(color));
}

bool GameLogic::isCheckmate(Board& board, Color color) {
    if (!isInCheck(board, color)) return false;
    return generateLegalMoves(board, color).empty();
}

bool GameLogic::isStalemate(Board& board, Color color) {
    if (isInCheck(board, color)) return false;
    return generateLegalMoves(board, color).empty();
}

bool GameLogic::isValidMove(Board& board, const Move& move) {
    Color color = board.getPiece(move.from).color;
    if (color == Color::None) return false;

    auto legalMoves = generateLegalMoves(board, color);
    for (const auto& m : legalMoves) {
        if (m.from == move.from && m.to == move.to) {
            // For promotions, also check promotion piece
            if (m.type == MoveType::Promotion && move.type == MoveType::Promotion) {
                if (m.promotionPiece != move.promotionPiece) continue;
            }
            return true;
        }
    }
    return false;
}

bool GameLogic::isFiftyMoveRule(const Board& board) {
    return board.getHalfMoveClock() >= 100; // 100 half-moves = 50 full moves
}

bool GameLogic::isInsufficientMaterial(const Board& board) {
    std::vector<Position> whitePieces = board.getAllPieces(Color::White);
    std::vector<Position> blackPieces = board.getAllPieces(Color::Black);

    int whiteCount = static_cast<int>(whitePieces.size());
    int blackCount = static_cast<int>(blackPieces.size());

    // King vs King
    if (whiteCount == 1 && blackCount == 1) return true;

    // King + minor piece vs King
    if (whiteCount == 1 && blackCount == 2) {
        for (const auto& pos : blackPieces) {
            Piece p = board.getPiece(pos);
            if (p.type == PieceType::Knight || p.type == PieceType::Bishop) {
                return true;
            }
        }
    }
    if (blackCount == 1 && whiteCount == 2) {
        for (const auto& pos : whitePieces) {
            Piece p = board.getPiece(pos);
            if (p.type == PieceType::Knight || p.type == PieceType::Bishop) {
                return true;
            }
        }
    }

    // King + Bishop vs King + Bishop (same colored squares)
    if (whiteCount == 2 && blackCount == 2) {
        Position whiteBishopPos{-1, -1};
        Position blackBishopPos{-1, -1};
        bool whiteBishopFound = false;
        bool blackBishopFound = false;

        for (const auto& pos : whitePieces) {
            Piece p = board.getPiece(pos);
            if (p.type == PieceType::Bishop) {
                whiteBishopPos = pos;
                whiteBishopFound = true;
            }
        }
        for (const auto& pos : blackPieces) {
            Piece p = board.getPiece(pos);
            if (p.type == PieceType::Bishop) {
                blackBishopPos = pos;
                blackBishopFound = true;
            }
        }

        if (whiteBishopFound && blackBishopFound) {
            // Same color square check: (row + col) % 2 gives square color
            int whiteSquareColor = (whiteBishopPos.row + whiteBishopPos.col) % 2;
            int blackSquareColor = (blackBishopPos.row + blackBishopPos.col) % 2;
            if (whiteSquareColor == blackSquareColor) {
                return true;
            }
        }
    }

    return false;
}

// ============================================================
// Pawn move generation
// ============================================================

void GameLogic::generatePawnMoves(const Board& board, Position pos, Color color,
                                  std::vector<Move>& moves) {
    int direction = (color == Color::White) ? 1 : -1;
    int startRow = (color == Color::White) ? 1 : 6;
    int promotionRow = (color == Color::White) ? 7 : 0;

    // Single push forward
    Position oneForward{pos.row + direction, pos.col};
    if (oneForward.isValid() && board.getPiece(oneForward).isEmpty()) {
        if (oneForward.row == promotionRow) {
            // Promotion
            for (PieceType promType : {PieceType::Queen, PieceType::Rook,
                                        PieceType::Bishop, PieceType::Knight}) {
                Move m;
                m.from = pos;
                m.to = oneForward;
                m.type = MoveType::Promotion;
                m.promotionPiece = promType;
                moves.push_back(m);
            }
        } else {
            Move m;
            m.from = pos;
            m.to = oneForward;
            m.type = MoveType::Normal;
            moves.push_back(m);

            // Double push from start row
            if (pos.row == startRow) {
                Position twoForward{pos.row + 2 * direction, pos.col};
                if (twoForward.isValid() && board.getPiece(twoForward).isEmpty()) {
                    Move m2;
                    m2.from = pos;
                    m2.to = twoForward;
                    m2.type = MoveType::Normal;
                    moves.push_back(m2);
                }
            }
        }
    }

    // Diagonal captures
    for (int dc : {-1, 1}) {
        Position diag{pos.row + direction, pos.col + dc};
        if (!diag.isValid()) continue;

        Piece target = board.getPiece(diag);
        if (!target.isEmpty() && target.color == oppositeColor(color)) {
            if (diag.row == promotionRow) {
                // Capture with promotion
                for (PieceType promType : {PieceType::Queen, PieceType::Rook,
                                            PieceType::Bishop, PieceType::Knight}) {
                    Move m;
                    m.from = pos;
                    m.to = diag;
                    m.type = MoveType::Promotion;
                    m.promotionPiece = promType;
                    moves.push_back(m);
                }
            } else {
                Move m;
                m.from = pos;
                m.to = diag;
                m.type = MoveType::Normal;
                moves.push_back(m);
            }
        }

        // En passant
        auto epTarget = board.getEnPassantTarget();
        if (epTarget.has_value() && diag == epTarget.value()) {
            Move m;
            m.from = pos;
            m.to = diag;
            m.type = MoveType::EnPassant;
            moves.push_back(m);
        }
    }
}

// ============================================================
// Knight move generation
// ============================================================

void GameLogic::generateKnightMoves(const Board& board, Position pos, Color color,
                                     std::vector<Move>& moves) {
    static const std::pair<int,int> offsets[] = {
        {-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}
    };
    for (auto [dr, dc] : offsets) {
        addMoveIfValid(board, pos, {pos.row + dr, pos.col + dc}, color, moves);
    }
}

// ============================================================
// Sliding piece helpers
// ============================================================

void GameLogic::generateSlidingMoves(const Board& board, Position pos, Color color,
                                      const std::vector<std::pair<int,int>>& directions,
                                      std::vector<Move>& moves) {
    for (auto [dr, dc] : directions) {
        for (int i = 1; i < 8; ++i) {
            Position target{pos.row + dr * i, pos.col + dc * i};
            if (!target.isValid()) break;

            Piece piece = board.getPiece(target);
            if (piece.isEmpty()) {
                Move m;
                m.from = pos;
                m.to = target;
                m.type = MoveType::Normal;
                moves.push_back(m);
            } else {
                if (piece.color != color) {
                    // Capture
                    Move m;
                    m.from = pos;
                    m.to = target;
                    m.type = MoveType::Normal;
                    moves.push_back(m);
                }
                break; // blocked either way
            }
        }
    }
}

void GameLogic::generateBishopMoves(const Board& board, Position pos, Color color,
                                     std::vector<Move>& moves) {
    static const std::vector<std::pair<int,int>> dirs = {{1,1},{1,-1},{-1,1},{-1,-1}};
    generateSlidingMoves(board, pos, color, dirs, moves);
}

void GameLogic::generateRookMoves(const Board& board, Position pos, Color color,
                                   std::vector<Move>& moves) {
    static const std::vector<std::pair<int,int>> dirs = {{0,1},{0,-1},{1,0},{-1,0}};
    generateSlidingMoves(board, pos, color, dirs, moves);
}

void GameLogic::generateQueenMoves(const Board& board, Position pos, Color color,
                                    std::vector<Move>& moves) {
    static const std::vector<std::pair<int,int>> dirs = {
        {0,1},{0,-1},{1,0},{-1,0},{1,1},{1,-1},{-1,1},{-1,-1}
    };
    generateSlidingMoves(board, pos, color, dirs, moves);
}

// ============================================================
// King move generation (including castling)
// ============================================================

void GameLogic::generateKingMoves(const Board& board, Position pos, Color color,
                                   std::vector<Move>& moves) {
    // Normal king moves (one square in each direction)
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            addMoveIfValid(board, pos, {pos.row + dr, pos.col + dc}, color, moves);
        }
    }

    // Castling
    Piece king = board.getPiece(pos);
    if (king.hasMoved) return;

    // The king must not be in check to castle
    if (isSquareAttacked(board, pos, oppositeColor(color))) return;

    int row = (color == Color::White) ? 0 : 7;
    if (pos.row != row || pos.col != 4) return; // King not in standard position

    // Kingside castling (O-O)
    {
        Position rookPos{row, 7};
        Piece rook = board.getPiece(rookPos);
        if (rook.type == PieceType::Rook && rook.color == color && !rook.hasMoved) {
            // Check squares between king and rook are empty
            bool pathClear = board.getPiece({row, 5}).isEmpty() &&
                             board.getPiece({row, 6}).isEmpty();
            if (pathClear) {
                // Check king doesn't pass through or end in check
                bool safe = !isSquareAttacked(board, {row, 5}, oppositeColor(color)) &&
                            !isSquareAttacked(board, {row, 6}, oppositeColor(color));
                if (safe) {
                    Move m;
                    m.from = pos;
                    m.to = {row, 6};
                    m.type = MoveType::Castle;
                    moves.push_back(m);
                }
            }
        }
    }

    // Queenside castling (O-O-O)
    {
        Position rookPos{row, 0};
        Piece rook = board.getPiece(rookPos);
        if (rook.type == PieceType::Rook && rook.color == color && !rook.hasMoved) {
            // Check squares between king and rook are empty
            bool pathClear = board.getPiece({row, 1}).isEmpty() &&
                             board.getPiece({row, 2}).isEmpty() &&
                             board.getPiece({row, 3}).isEmpty();
            if (pathClear) {
                // Check king doesn't pass through or end in check
                bool safe = !isSquareAttacked(board, {row, 3}, oppositeColor(color)) &&
                            !isSquareAttacked(board, {row, 2}, oppositeColor(color));
                if (safe) {
                    Move m;
                    m.from = pos;
                    m.to = {row, 2};
                    m.type = MoveType::Castle;
                    moves.push_back(m);
                }
            }
        }
    }
}

// ============================================================
// Helper: add a simple move if the target square is valid
// ============================================================

void GameLogic::addMoveIfValid(const Board& board, Position from, Position to, Color color,
                                std::vector<Move>& moves) {
    if (!to.isValid()) return;
    Piece target = board.getPiece(to);
    if (target.isEmpty() || target.color != color) {
        Move m;
        m.from = from;
        m.to = to;
        m.type = MoveType::Normal;
        moves.push_back(m);
    }
}

} // namespace chess
