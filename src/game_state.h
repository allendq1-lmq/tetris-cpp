#pragma once

#include "game_logic.h"
#include "tetromino.h"

enum Language {
    LANG_VI = 0,
    LANG_EN = 1
};

enum ScreenState {
    STATE_LANGUAGE = 0,
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER
};

struct GameState {
    int board[ROWS][COLS]{};
    Tetromino currentPiece{};
    TetrominoType nextType = TETRO_NONE;
    TetrominoType holdType = TETRO_NONE;
    bool canHold = true;

    SevenBag bag{};

    int score = 0;
    int highScore = 0;
    int level = 1;
    int linesCleared = 0;

    double dropIntervalMs = 800.0;
    double dropTimerMs = 0.0;

    Language language = LANG_VI;
    ScreenState screen = STATE_LANGUAGE;
    ScreenState lastRenderedScreen = STATE_LANGUAGE;
    bool needRedraw = true;
    bool isRunning = true;
    bool soundEnabled = true;

    int langSelection = 0;
    int menuSelection = 0;
    int pauseSelection = 0;
    int gameOverSelection = 0;
};

// Khởi tạo trạng thái ban đầu và nạp High Score từ file.
void initGameState(GameState& state);

// Bắt đầu ván chơi mới.
void startNewGame(GameState& state);

// Chạy vòng lặp chính Non-blocking Delta Time (60 FPS input + gravity theo level).
void runGameLoop(GameState& state);
