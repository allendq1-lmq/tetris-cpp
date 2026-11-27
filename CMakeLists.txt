cmake_minimum_required(VERSION 3.16)
project(Tetris LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(TETRIS_SOURCES
    src/main.cpp
    src/game_state.cpp
    src/game_logic.cpp
    src/tetromino.cpp
    src/renderer.cpp
    src/input_audio.cpp
)

if(WIN32)
    list(APPEND TETRIS_SOURCES assets/tetris.rc)
endif()

add_executable(tetris ${TETRIS_SOURCES})
target_include_directories(tetris PRIVATE src)

add_executable(test_tetris
    tests/test_tetris.cpp
    src/game_logic.cpp
    src/tetromino.cpp
)
target_include_directories(test_tetris PRIVATE src)

if(MSVC)
    target_compile_options(tetris PRIVATE /W4)
    target_compile_options(test_tetris PRIVATE /W4)
else()
    target_compile_options(tetris PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(test_tetris PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME TetrisUnitTests COMMAND test_tetris)
