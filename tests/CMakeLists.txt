add_executable(chess_tests
    test_main.cpp
    test_board.cpp
    test_moves.cpp
    test_gamelogic.cpp
    test_ai.cpp
)

target_link_libraries(chess_tests PRIVATE chess_core)

if(MSVC)
    target_compile_options(chess_tests PRIVATE /W4)
else()
    target_compile_options(chess_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME ChessEngineTests COMMAND chess_tests)
