#include "test_framework.h"
#include "Board.h"
#include "GameLogic.h"

#include <algorithm>

using namespace chess;

namespace {

int perft(Board& board, Color turn, int depth) {
    if (depth == 0) return 1;

    auto moves = GameLogic::generateLegalMoves(board, turn);
    if (depth == 1) return static_cast<int>(moves.size());

    int nodes = 0;
    auto savedEP = board.getEnPassantTarget();
    int savedHalf = board.getHalfMoveClock();

    for (auto& m : moves) {
        board.makeMove(m);
        nodes += perft(board, oppositeColor(turn), depth - 1);
        board.unmakeMove(m);
        board.setEnPassantTarget(savedEP);
        board.setHalfMoveClock(savedHalf);
    }
    return nodes;
}

bool containsMove(const std::vector<Move>& moves, const std::string& from, const std::string& to,
                  MoveType type = MoveType::Normal) {
    Position f = Position::fromAlgebraic(from);
    Position t = Position::fromAlgebraic(to);
    return std::any_of(moves.begin(), moves.end(), [&](const Move& m) {
        return m.from == f && m.to == t && m.type == type;
    });
}

} // namespace

TEST_CASE(InitialPositionPerft) {
    Board board;
    board.setupInitialPosition();

    CHECK_EQ(perft(board, Color::White, 1), 20);
    CHECK_EQ(perft(board, Color::White, 2), 400);
    CHECK_EQ(perft(board, Color::White, 3), 8902);
}

TEST_CASE(CastlingRules) {
    Board board;
    board.setPiece(Position::fromAlgebraic("e1"), {PieceType::King, Color::White, false});
    board.setPiece(Position::fromAlgebraic("h1"), {PieceType::Rook, Color::White, false});
    board.setPiece(Position::fromAlgebraic("a1"), {PieceType::Rook, Color::White, false});
    board.setPiece(Position::fromAlgebraic("e8"), {PieceType::King, Color::Black, false});

    // Both kingside and queenside castling allowed
    auto moves = GameLogic::generateLegalMoves(board, Color::White);
    CHECK_TRUE(containsMove(moves, "e1", "g1", MoveType::Castle));
    CHECK_TRUE(containsMove(moves, "e1", "c1", MoveType::Castle));

    // Attack f1 (square king passes through on kingside) -> kingside blocked, queenside allowed
    board.setPiece(Position::fromAlgebraic("f8"), {PieceType::Rook, Color::Black, true});
    moves = GameLogic::generateLegalMoves(board, Color::White);
    CHECK_FALSE(containsMove(moves, "e1", "g1", MoveType::Castle));
    CHECK_TRUE(containsMove(moves, "e1", "c1", MoveType::Castle));

    // Put king in check -> neither castling allowed
    board.setPiece(Position::fromAlgebraic("f8"), Piece{});
    board.setPiece(Position::fromAlgebraic("e5"), {PieceType::Rook, Color::Black, true});
    moves = GameLogic::generateLegalMoves(board, Color::White);
    CHECK_FALSE(containsMove(moves, "e1", "g1", MoveType::Castle));
    CHECK_FALSE(containsMove(moves, "e1", "c1", MoveType::Castle));
}

TEST_CASE(EnPassantCapture) {
    Board board;
    board.setPiece(Position::fromAlgebraic("e1"), {PieceType::King, Color::White, false});
    board.setPiece(Position::fromAlgebraic("e8"), {PieceType::King, Color::Black, false});
    board.setPiece(Position::fromAlgebraic("e5"), {PieceType::Pawn, Color::White, true});
    board.setPiece(Position::fromAlgebraic("d7"), {PieceType::Pawn, Color::Black, false});

    Move d7d5;
    d7d5.from = Position::fromAlgebraic("d7");
    d7d5.to = Position::fromAlgebraic("d5");
    board.makeMove(d7d5);

    auto moves = GameLogic::generateLegalMoves(board, Color::White);
    CHECK_TRUE(containsMove(moves, "e5", "d6", MoveType::EnPassant));

    Move ep;
    ep.from = Position::fromAlgebraic("e5");
    ep.to = Position::fromAlgebraic("d6");
    ep.type = MoveType::EnPassant;
    board.makeMove(ep);

    CHECK_TRUE(board.getPiece(Position::fromAlgebraic("d5")).isEmpty());
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("d6")).type, PieceType::Pawn);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("d6")).color, Color::White);
}

TEST_CASE(PinnedPieceCannotExposeKing) {
    Board board;
    board.setPiece(Position::fromAlgebraic("e1"), {PieceType::King, Color::White, true});
    board.setPiece(Position::fromAlgebraic("e2"), {PieceType::Rook, Color::White, true});
    board.setPiece(Position::fromAlgebraic("e8"), {PieceType::Rook, Color::Black, true});
    board.setPiece(Position::fromAlgebraic("a8"), {PieceType::King, Color::Black, true});

    auto moves = GameLogic::generateLegalMoves(board, Color::White);
    // Pinned rook on e2 cannot move horizontally to d2 or f2
    CHECK_FALSE(containsMove(moves, "e2", "d2"));
    CHECK_FALSE(containsMove(moves, "e2", "f2"));
    // Can move along the pin file
    CHECK_TRUE(containsMove(moves, "e2", "e5"));
    CHECK_TRUE(containsMove(moves, "e2", "e8"));
}
