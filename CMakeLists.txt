cmake_minimum_required(VERSION 3.16)
project(Tetris LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(TETRIS_SOURCES
    main.cpp
    game_state.cpp
    game_logic.cpp
    tetromino.cpp
    renderer.cpp
    input_audio.cpp
)

if(WIN32)
    list(APPEND TETRIS_SOURCES assets/tetris.rc)
endif()

add_executable(tetris ${TETRIS_SOURCES})

add_executable(test_tetris
    tests/test_tetris.cpp
    game_logic.cpp
    tetromino.cpp
)

if(MSVC)
    target_compile_options(tetris PRIVATE /W4)
    target_compile_options(test_tetris PRIVATE /W4)
else()
    target_compile_options(tetris PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(test_tetris PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME TetrisUnitTests COMMAND test_tetris)
