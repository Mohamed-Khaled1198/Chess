#include "test_framework.h"
#include "AIPlayer.h"
#include "Board.h"
#include "GameLogic.h"

using namespace chess;

TEST_CASE(AIFindsMateInOne) {
    Board board;
    board.setPiece(Position::fromAlgebraic("h8"), {PieceType::King, Color::Black, true});
    board.setPiece(Position::fromAlgebraic("f7"), {PieceType::King, Color::White, true});
    board.setPiece(Position::fromAlgebraic("a1"), {PieceType::Queen, Color::White, true});

    AIPlayer ai(Difficulty::Medium);
    Move best = ai.getBestMove(board, Color::White);
    CHECK_TRUE(best.from.isValid());
    CHECK_TRUE(best.to.isValid());

    board.makeMove(best);
    CHECK_TRUE(GameLogic::isCheckmate(board, Color::Black));
}

TEST_CASE(AICapturesFreeQueen) {
    Board board;
    board.setPiece(Position::fromAlgebraic("e1"), {PieceType::King, Color::White, true});
    board.setPiece(Position::fromAlgebraic("e8"), {PieceType::King, Color::Black, true});
    board.setPiece(Position::fromAlgebraic("d1"), {PieceType::Rook, Color::White, true});
    board.setPiece(Position::fromAlgebraic("d5"), {PieceType::Queen, Color::Black, true});

    AIPlayer ai(Difficulty::Easy);
    Move best = ai.getBestMove(board, Color::White);
    CHECK_EQ(best.from, Position::fromAlgebraic("d1"));
    CHECK_EQ(best.to, Position::fromAlgebraic("d5"));
}

TEST_CASE(AIDifficultyLevelsReturnLegalMoves) {
    for (Difficulty diff : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard}) {
        Board board;
        board.setupInitialPosition();

        AIPlayer ai(diff);
        Move best = ai.getBestMove(board, Color::White);
        CHECK_TRUE(GameLogic::isValidMove(board, best));
        // Verify board was not mutated by search
        CHECK_EQ(board.getAllPieces(Color::White).size(), 16u);
        CHECK_EQ(board.getAllPieces(Color::Black).size(), 16u);
    }
}
