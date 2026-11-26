#include "AIPlayer.h"

#include <algorithm>
#include <limits>

namespace chess {

namespace {

constexpr int INF = 10000000;
constexpr int MATE_SCORE = 1000000;

// Piece-square tables defined from White's perspective where row 0 = rank 1, row 7 = rank 8.
constexpr int PAWN_TABLE[8][8] = {
    {  0,  0,  0,  0,  0,  0,  0,  0 },
    {  5, 10, 10,-20,-20, 10, 10,  5 },
    {  5, -5,-10,  0,  0,-10, -5,  5 },
    {  0,  0,  0, 20, 20,  0,  0,  0 },
    {  5,  5, 10, 25, 25, 10,  5,  5 },
    { 10, 10, 20, 30, 30, 20, 10, 10 },
    { 50, 50, 50, 50, 50, 50, 50, 50 },
    {  0,  0,  0,  0,  0,  0,  0,  0 }
};

constexpr int KNIGHT_TABLE[8][8] = {
    {-50,-40,-30,-30,-30,-30,-40,-50 },
    {-40,-20,  0,  5,  5,  0,-20,-40 },
    {-30,  5, 10, 15, 15, 10,  5,-30 },
    {-30,  0, 15, 20, 20, 15,  0,-30 },
    {-30,  5, 15, 20, 20, 15,  5,-30 },
    {-30,  0, 10, 15, 15, 10,  0,-30 },
    {-40,-20,  0,  0,  0,  0,-20,-40 },
    {-50,-40,-30,-30,-30,-30,-40,-50 }
};

constexpr int BISHOP_TABLE[8][8] = {
    {-20,-10,-10,-10,-10,-10,-10,-20 },
    {-10,  5,  0,  0,  0,  0,  5,-10 },
    {-10, 10, 10, 10, 10, 10, 10,-10 },
    {-10,  0, 10, 10, 10, 10,  0,-10 },
    {-10,  5,  5, 10, 10,  5,  5,-10 },
    {-10,  0,  5, 10, 10,  5,  0,-10 },
    {-10,  0,  0,  0,  0,  0,  0,-10 },
    {-20,-10,-10,-10,-10,-10,-10,-20 }
};

constexpr int ROOK_TABLE[8][8] = {
    {  0,  0,  0,  5,  5,  0,  0,  0 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    {  5, 10, 10, 10, 10, 10, 10,  5 },
    {  0,  0,  0,  0,  0,  0,  0,  0 }
};

constexpr int QUEEN_TABLE[8][8] = {
    {-20,-10,-10, -5, -5,-10,-10,-20 },
    {-10,  0,  5,  0,  0,  0,  0,-10 },
    {-10,  5,  5,  5,  5,  5,  0,-10 },
    {  0,  0,  5,  5,  5,  5,  0, -5 },
    { -5,  0,  5,  5,  5,  5,  0, -5 },
    {-10,  0,  5,  5,  5,  5,  0,-10 },
    {-10,  0,  0,  0,  0,  0,  0,-10 },
    {-20,-10,-10, -5, -5,-10,-10,-20 }
};

constexpr int KING_TABLE[8][8] = {
    { 20, 30, 10,  0,  0, 10, 30, 20 },
    { 20, 20,  0,  0,  0,  0, 20, 20 },
    {-10,-20,-20,-20,-20,-20,-20,-10 },
    {-20,-30,-30,-40,-40,-30,-30,-20 },
    {-30,-40,-40,-50,-50,-40,-40,-30 },
    {-30,-40,-40,-50,-50,-40,-40,-30 },
    {-30,-40,-40,-50,-50,-40,-40,-30 },
    {-30,-40,-40,-50,-50,-40,-40,-30 }
};

} // namespace

AIPlayer::AIPlayer(Difficulty difficulty)
    : difficulty_(difficulty)
    , maxDepth_(depthForDifficulty(difficulty))
{
}

int AIPlayer::depthForDifficulty(Difficulty d) {
    switch (d) {
        case Difficulty::Easy:   return 2;
        case Difficulty::Medium: return 3;
        case Difficulty::Hard:   return 4;
        default:                 return 3;
    }
}

void AIPlayer::setDifficulty(Difficulty difficulty) {
    difficulty_ = difficulty;
    maxDepth_ = depthForDifficulty(difficulty);
}

Difficulty AIPlayer::getDifficulty() const {
    return difficulty_;
}

Move AIPlayer::getBestMove(Board& board, Color color) {
    auto legalMoves = GameLogic::generateLegalMoves(board, color);
    if (legalMoves.empty()) {
        return Move{};
    }

    orderMoves(board, legalMoves);

    Move bestMove = legalMoves.front();
    int bestScore = -INF;
    int alpha = -INF;
    int beta = INF;

    auto savedEP = board.getEnPassantTarget();
    int savedHalf = board.getHalfMoveClock();

    for (auto& move : legalMoves) {
        board.makeMove(move);
        int score = minimax(board, maxDepth_ - 1, alpha, beta, false, color);
        board.unmakeMove(move);
        board.setEnPassantTarget(savedEP);
        board.setHalfMoveClock(savedHalf);

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
        alpha = std::max(alpha, bestScore);
    }

    return bestMove;
}

int AIPlayer::minimax(Board& board, int depth, int alpha, int beta,
                      bool isMaximizing, Color aiColor) {
    Color sideToMove = isMaximizing ? aiColor : oppositeColor(aiColor);

    if (depth <= 0) {
        return evaluateBoard(board, aiColor);
    }

    auto legalMoves = GameLogic::generateLegalMoves(board, sideToMove);
    if (legalMoves.empty()) {
        if (GameLogic::isInCheck(board, sideToMove)) {
            // Prefer faster checkmates by adding depth bonus
            return isMaximizing ? (-MATE_SCORE - depth) : (MATE_SCORE + depth);
        }
        return 0; // Stalemate
    }

    if (GameLogic::isFiftyMoveRule(board) || GameLogic::isInsufficientMaterial(board)) {
        return 0;
    }

    orderMoves(board, legalMoves);

    auto savedEP = board.getEnPassantTarget();
    int savedHalf = board.getHalfMoveClock();

    if (isMaximizing) {
        int maxEval = -INF;
        for (auto& move : legalMoves) {
            board.makeMove(move);
            int eval = minimax(board, depth - 1, alpha, beta, false, aiColor);
            board.unmakeMove(move);
            board.setEnPassantTarget(savedEP);
            board.setHalfMoveClock(savedHalf);

            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) {
                break;
            }
        }
        return maxEval;
    } else {
        int minEval = INF;
        for (auto& move : legalMoves) {
            board.makeMove(move);
            int eval = minimax(board, depth - 1, alpha, beta, true, aiColor);
            board.unmakeMove(move);
            board.setEnPassantTarget(savedEP);
            board.setHalfMoveClock(savedHalf);

            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) {
                break;
            }
        }
        return minEval;
    }
}

int AIPlayer::evaluateBoard(const Board& board, Color aiColor) const {
    int score = 0;

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Piece piece = board.getPiece({r, c});
            if (piece.isEmpty()) continue;

            int pieceScore = piece.value() + evaluatePiecePosition(piece.type, piece.color, {r, c});

            // Small center-control bonus for central 4 squares (d4, d5, e4, e5)
            if ((r == 3 || r == 4) && (c == 3 || c == 4)) {
                pieceScore += 10;
            }

            if (piece.color == aiColor) {
                score += pieceScore;
            } else {
                score -= pieceScore;
            }
        }
    }

    // Mobility bonus (pseudo-legal move count difference)
    int aiMobility = static_cast<int>(GameLogic::generatePseudoLegalMoves(board, aiColor).size());
    int oppMobility = static_cast<int>(GameLogic::generatePseudoLegalMoves(board, oppositeColor(aiColor)).size());
    score += (aiMobility - oppMobility) * 2;

    return score;
}

int AIPlayer::evaluatePiecePosition(PieceType type, Color color, Position pos) const {
    int row = (color == Color::White) ? pos.row : (7 - pos.row);
    int col = pos.col;

    switch (type) {
        case PieceType::Pawn:   return PAWN_TABLE[row][col];
        case PieceType::Knight: return KNIGHT_TABLE[row][col];
        case PieceType::Bishop: return BISHOP_TABLE[row][col];
        case PieceType::Rook:   return ROOK_TABLE[row][col];
        case PieceType::Queen:  return QUEEN_TABLE[row][col];
        case PieceType::King:   return KING_TABLE[row][col];
        default:                return 0;
    }
}

void AIPlayer::orderMoves(const Board& board, std::vector<Move>& moves) const {
    auto moveScore = [&board](const Move& m) -> int {
        int s = 0;
        Piece target = board.getPiece(m.to);
        if (!target.isEmpty()) {
            Piece attacker = board.getPiece(m.from);
            // MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
            s += 10 * target.value() - attacker.value();
        }
        if (m.type == MoveType::EnPassant) {
            s += 1000;
        }
        if (m.type == MoveType::Promotion) {
            s += 900;
        }
        if (m.type == MoveType::Castle) {
            s += 60;
        }
        return s;
    };

    std::sort(moves.begin(), moves.end(), [&moveScore](const Move& a, const Move& b) {
        return moveScore(a) > moveScore(b);
    });
}

} // namespace chess
