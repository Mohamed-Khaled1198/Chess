cmake_minimum_required(VERSION 3.20)
project(ChessApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Help CLion / Windows CMake find MSYS2 UCRT64 SFML automatically
if(WIN32 AND EXISTS "C:/msys64/ucrt64")
    list(APPEND CMAKE_PREFIX_PATH "C:/msys64/ucrt64")
endif()

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# Core chess engine library (independent of SFML)
add_library(chess_core STATIC
    src/Board.cpp
    src/GameLogic.cpp
    src/Player.cpp
    src/AIPlayer.cpp
    src/ChessTimer.cpp
    src/GameState.cpp
)

target_include_directories(chess_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(chess_core PRIVATE /W4)
else()
    target_compile_options(chess_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Main SFML graphical application
add_executable(ChessApp
    src/main.cpp
    src/App.cpp
    src/GUI.cpp
    src/Menu.cpp
    src/Renderer.cpp
)

target_include_directories(ChessApp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ChessApp PRIVATE
    chess_core
    sfml-graphics
    sfml-window
    sfml-system
)

if(MSVC)
    target_compile_options(ChessApp PRIVATE /W4)
else()
    target_compile_options(ChessApp PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy assets folder to build output directory if present
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET ChessApp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:ChessApp>/assets"
    )
endif()

# Copy SFML & MinGW runtime DLLs next to the executable on Windows so it runs cleanly from Explorer or CLion
if(WIN32)
    set(_dll_search_dirs "")
    if(EXISTS "C:/msys64/ucrt64/bin")
        list(APPEND _dll_search_dirs "C:/msys64/ucrt64/bin")
    endif()
    get_filename_component(_cxx_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    if(EXISTS "${_cxx_dir}")
        list(APPEND _dll_search_dirs "${_cxx_dir}")
    endif()
    list(REMOVE_DUPLICATES _dll_search_dirs)

    foreach(_dll_dir ${_dll_search_dirs})
        file(GLOB _sfml_dlls
            "${_dll_dir}/*sfml-graphics*.dll"
            "${_dll_dir}/*sfml-window*.dll"
            "${_dll_dir}/*sfml-system*.dll"
            "${_dll_dir}/libstdc++-*.dll"
            "${_dll_dir}/libgcc_s_*.dll"
            "${_dll_dir}/libwinpthread-*.dll"
            "${_dll_dir}/libfreetype-*.dll"
            "${_dll_dir}/libpng*.dll"
            "${_dll_dir}/zlib*.dll"
            "${_dll_dir}/libbz2-*.dll"
            "${_dll_dir}/libharfbuzz-*.dll"
            "${_dll_dir}/libglib-*.dll"
            "${_dll_dir}/libintl-*.dll"
            "${_dll_dir}/libiconv-*.dll"
            "${_dll_dir}/libpcre2-*.dll"
            "${_dll_dir}/libgraphite2.dll"
            "${_dll_dir}/libbrotli*.dll"
        )
        foreach(_dll ${_sfml_dlls})
            add_custom_command(TARGET ChessApp POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_dll}"
                    "$<TARGET_FILE_DIR:ChessApp>"
            )
        endforeach()
    endforeach()
endif()

enable_testing()
add_subdirectory(tests)
