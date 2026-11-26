#include "test_framework.h"
#include "Board.h"

using namespace chess;

TEST_CASE(BoardInitialPosition) {
    Board board;
    board.setupInitialPosition();

    // Kings and Queens
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e1")).type, PieceType::King);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e1")).color, Color::White);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("d1")).type, PieceType::Queen);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e8")).type, PieceType::King);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e8")).color, Color::Black);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("d8")).type, PieceType::Queen);

    // Pawns
    for (int col = 0; col < 8; ++col) {
        CHECK_EQ(board.getPiece({1, col}).type, PieceType::Pawn);
        CHECK_EQ(board.getPiece({1, col}).color, Color::White);
        CHECK_EQ(board.getPiece({6, col}).type, PieceType::Pawn);
        CHECK_EQ(board.getPiece({6, col}).color, Color::Black);
    }

    // Empty middle ranks
    for (int r = 2; r < 6; ++r) {
        for (int c = 0; c < 8; ++c) {
            CHECK_TRUE(board.getPiece({r, c}).isEmpty());
        }
    }

    CHECK_EQ(board.getAllPieces(Color::White).size(), 16u);
    CHECK_EQ(board.getAllPieces(Color::Black).size(), 16u);
    CHECK_EQ(board.findKing(Color::White), Position::fromAlgebraic("e1"));
    CHECK_EQ(board.findKing(Color::Black), Position::fromAlgebraic("e8"));
}

TEST_CASE(BoardMakeAndUnmakeNormalMove) {
    Board board;
    board.setupInitialPosition();

    Move e2e4;
    e2e4.from = Position::fromAlgebraic("e2");
    e2e4.to = Position::fromAlgebraic("e4");
    e2e4.type = MoveType::Normal;

    board.makeMove(e2e4);
    CHECK_TRUE(board.getPiece(Position::fromAlgebraic("e2")).isEmpty());
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e4")).type, PieceType::Pawn);
    CHECK_TRUE(board.getPiece(Position::fromAlgebraic("e4")).hasMoved);
    CHECK_TRUE(board.getEnPassantTarget().has_value());
    CHECK_EQ(board.getEnPassantTarget().value(), Position::fromAlgebraic("e3"));

    board.unmakeMove(e2e4);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e2")).type, PieceType::Pawn);
    CHECK_FALSE(board.getPiece(Position::fromAlgebraic("e2")).hasMoved);
    CHECK_TRUE(board.getPiece(Position::fromAlgebraic("e4")).isEmpty());
}

TEST_CASE(BoardMakeAndUnmakeCaptureAndPromotion) {
    Board board;
    board.setPiece(Position::fromAlgebraic("e7"), {PieceType::Pawn, Color::White, true});
    board.setPiece(Position::fromAlgebraic("f8"), {PieceType::Rook, Color::Black, true});
    board.setPiece(Position::fromAlgebraic("e1"), {PieceType::King, Color::White, false});
    board.setPiece(Position::fromAlgebraic("a8"), {PieceType::King, Color::Black, false});

    Move prom;
    prom.from = Position::fromAlgebraic("e7");
    prom.to = Position::fromAlgebraic("f8");
    prom.type = MoveType::Promotion;
    prom.promotionPiece = PieceType::Queen;

    board.makeMove(prom);
    CHECK_TRUE(board.getPiece(Position::fromAlgebraic("e7")).isEmpty());
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("f8")).type, PieceType::Queen);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("f8")).color, Color::White);

    board.unmakeMove(prom);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e7")).type, PieceType::Pawn);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("e7")).color, Color::White);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("f8")).type, PieceType::Rook);
    CHECK_EQ(board.getPiece(Position::fromAlgebraic("f8")).color, Color::Black);
}

TEST_CASE(BoardSerializationRoundTrip) {
    Board board;
    board.setupInitialPosition();

    Move e2e4;
    e2e4.from = Position::fromAlgebraic("e2");
    e2e4.to = Position::fromAlgebraic("e4");
    board.makeMove(e2e4);

    std::string data = board.serialize();
    Board restored;
    restored.deserialize(data);

    CHECK_EQ(restored.getPiece(Position::fromAlgebraic("e4")).type, PieceType::Pawn);
    CHECK_TRUE(restored.getPiece(Position::fromAlgebraic("e4")).hasMoved);
    CHECK_TRUE(restored.getEnPassantTarget().has_value());
    CHECK_EQ(restored.getEnPassantTarget().value(), Position::fromAlgebraic("e3"));
}
