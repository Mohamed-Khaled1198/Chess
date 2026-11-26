#include "test_framework.h"
#include "Board.h"
#include "ChessTimer.h"
#include "GameLogic.h"
#include "GameState.h"

#include <cstdio>

using namespace chess;

TEST_CASE(FoolsMateCheckmateDetection) {
    Board board;
    board.setupInitialPosition();

    auto play = [&](const std::string& from, const std::string& to) {
        Move m;
        m.from = Position::fromAlgebraic(from);
        m.to = Position::fromAlgebraic(to);
        CHECK_TRUE(GameLogic::isValidMove(board, m));
        board.makeMove(m);
    };

    play("f2", "f3");
    play("e7", "e5");
    play("g2", "g4");
    play("d8", "h4");

    CHECK_TRUE(GameLogic::isInCheck(board, Color::White));
    CHECK_TRUE(GameLogic::isCheckmate(board, Color::White));
    CHECK_FALSE(GameLogic::isStalemate(board, Color::White));
}

TEST_CASE(StalemateDetection) {
    Board board;
    board.setPiece(Position::fromAlgebraic("h8"), {PieceType::King, Color::Black, true});
    board.setPiece(Position::fromAlgebraic("f7"), {PieceType::Queen, Color::White, true});
    board.setPiece(Position::fromAlgebraic("g6"), {PieceType::King, Color::White, true});

    CHECK_FALSE(GameLogic::isInCheck(board, Color::Black));
    CHECK_FALSE(GameLogic::isCheckmate(board, Color::Black));
    CHECK_TRUE(GameLogic::isStalemate(board, Color::Black));
}

TEST_CASE(InsufficientMaterialDetection) {
    Board board;
    board.setPiece(Position::fromAlgebraic("e1"), {PieceType::King, Color::White, true});
    board.setPiece(Position::fromAlgebraic("e8"), {PieceType::King, Color::Black, true});
    CHECK_TRUE(GameLogic::isInsufficientMaterial(board));

    board.setPiece(Position::fromAlgebraic("c1"), {PieceType::Bishop, Color::White, true});
    CHECK_TRUE(GameLogic::isInsufficientMaterial(board));

    // Same-color bishops -> insufficient
    board.setPiece(Position::fromAlgebraic("f8"), {PieceType::Bishop, Color::Black, true});
    // c1 is row=0,col=2 (sum=2); f8 is row=7,col=5 (sum=12) -> both even -> same color!
    CHECK_TRUE(GameLogic::isInsufficientMaterial(board));

    // Opposite-color bishops -> sufficient
    board.setPiece(Position::fromAlgebraic("f8"), Piece{});
    board.setPiece(Position::fromAlgebraic("c8"), {PieceType::Bishop, Color::Black, true});
    CHECK_FALSE(GameLogic::isInsufficientMaterial(board));
}

TEST_CASE(FiftyMoveRuleDetection) {
    Board board;
    board.setupInitialPosition();
    board.setHalfMoveClock(99);
    CHECK_FALSE(GameLogic::isFiftyMoveRule(board));
    board.setHalfMoveClock(100);
    CHECK_TRUE(GameLogic::isFiftyMoveRule(board));
}

TEST_CASE(GameStateUndoAndSaveLoad) {
    Board board;
    board.setupInitialPosition();
    GameState state;

    Move m1;
    m1.from = Position::fromAlgebraic("e2");
    m1.to = Position::fromAlgebraic("e4");
    auto ep1 = board.getEnPassantTarget();
    int half1 = board.getHalfMoveClock();
    board.makeMove(m1);
    state.addMove(m1, ep1, half1);

    Move m2;
    m2.from = Position::fromAlgebraic("e7");
    m2.to = Position::fromAlgebraic("e5");
    auto ep2 = board.getEnPassantTarget();
    int half2 = board.getHalfMoveClock();
    board.makeMove(m2);
    state.addMove(m2, ep2, half2);

    const std::string testFile = "test_savegame.chess";
    CHECK_TRUE(state.saveToFile(testFile, board, 500.0f, 490.0f));

    Board loadedBoard;
    GameState loadedState;
    float wTime = 0.0f;
    float bTime = 0.0f;
    CHECK_TRUE(loadedState.loadFromFile(testFile, loadedBoard, &wTime, &bTime));
    CHECK_EQ(loadedState.getMoveHistory().size(), 2u);
    CHECK_EQ(loadedState.getCurrentTurn(), Color::White);
    CHECK_EQ(loadedBoard.getPiece(Position::fromAlgebraic("e4")).type, PieceType::Pawn);
    CHECK_EQ(loadedBoard.getPiece(Position::fromAlgebraic("e5")).type, PieceType::Pawn);

    // Undo one move and verify en passant from e2-e4 is restored!
    CHECK_TRUE(loadedState.undoLastMove(loadedBoard));
    CHECK_EQ(loadedState.getCurrentTurn(), Color::Black);
    CHECK_TRUE(loadedBoard.getPiece(Position::fromAlgebraic("e5")).isEmpty());
    CHECK_EQ(loadedBoard.getPiece(Position::fromAlgebraic("e7")).type, PieceType::Pawn);
    CHECK_TRUE(loadedBoard.getEnPassantTarget().has_value());
    CHECK_EQ(loadedBoard.getEnPassantTarget().value(), Position::fromAlgebraic("e3"));

    std::remove(testFile.c_str());
}

TEST_CASE(ChessTimerCountdown) {
    ChessTimer timer(125.0f);
    CHECK_EQ(timer.getFormattedTime(), std::string("02:05"));
    timer.start();
    timer.update(5.0f);
    CHECK_EQ(timer.getFormattedTime(), std::string("02:00"));
    timer.update(120.0f);
    CHECK_TRUE(timer.isExpired());
    CHECK_EQ(timer.getFormattedTime(), std::string("00:00"));
}
