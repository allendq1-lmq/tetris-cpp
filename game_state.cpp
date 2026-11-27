#include "game_state.h"
#include "input_audio.h"
#include "renderer.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <thread>

namespace {

constexpr const char* kHighScoreFile = "highscore.txt";
constexpr double kInputFrameMs = 1000.0 / 60.0; // Nhịp đọc phím ~60 FPS

double computeDropInterval(int level) {
    const double interval = 800.0 - static_cast<double>(level - 1) * 70.0;
    return std::max(80.0, interval);
}

void updateHighScoreIfNeeded(GameState& state) {
    if (state.score > state.highScore) {
        state.highScore = state.score;
        saveHighScore(kHighScoreFile, state.highScore);
    }
}

void spawnNextPiece(GameState& state) {
    state.currentPiece = createTetromino(state.nextType, 0, 3);
    state.nextType = state.bag.next();
    state.canHold = true;
    state.dropTimerMs = 0.0;

    if (isCollision(state.board, state.currentPiece)) {
        updateHighScoreIfNeeded(state);
        state.screen = STATE_GAMEOVER;
        state.gameOverSelection = 0;
        playSoundAsync(SFX_GAMEOVER, state.soundEnabled);
    }
    state.needRedraw = true;
}

void lockAndAdvance(GameState& state) {
    lockPiece(state.board, state.currentPiece);
    const int cleared = clearFullLines(state.board);
    if (cleared > 0) {
        state.score += calculatePoints(cleared, state.level);
        state.linesCleared += cleared;
        state.level = (state.linesCleared / 10) + 1;
        state.dropIntervalMs = computeDropInterval(state.level);
        playSoundAsync(SFX_LINE_CLEAR, state.soundEnabled);
    } else {
        playSoundAsync(SFX_DROP, state.soundEnabled);
    }
    updateHighScoreIfNeeded(state);
    spawnNextPiece(state);
}

bool tryMovePiece(GameState& state, int dRow, int dCol) {
    Tetromino moved = state.currentPiece;
    moved.row += dRow;
    moved.col += dCol;
    if (!isCollision(state.board, moved)) {
        state.currentPiece = moved;
        state.needRedraw = true;
        return true;
    }
    return false;
}

void handleHoldPiece(GameState& state) {
    if (!state.canHold) {
        return;
    }
    const TetrominoType currentType = state.currentPiece.type;
    if (state.holdType == TETRO_NONE) {
        state.holdType = currentType;
        state.currentPiece = createTetromino(state.nextType, 0, 3);
        state.nextType = state.bag.next();
    } else {
        const TetrominoType swapType = state.holdType;
        state.holdType = currentType;
        state.currentPiece = createTetromino(swapType, 0, 3);
    }
    state.canHold = false;
    state.dropTimerMs = 0.0;
    if (isCollision(state.board, state.currentPiece)) {
        updateHighScoreIfNeeded(state);
        state.screen = STATE_GAMEOVER;
        playSoundAsync(SFX_GAMEOVER, state.soundEnabled);
    }
    state.needRedraw = true;
}

void handlePlayingInput(GameState& state, KeyAction action) {
    switch (action) {
        case ACT_LEFT:
            if (tryMovePiece(state, 0, -1)) {
                playSoundAsync(SFX_MOVE, state.soundEnabled);
            }
            break;
        case ACT_RIGHT:
            if (tryMovePiece(state, 0, 1)) {
                playSoundAsync(SFX_MOVE, state.soundEnabled);
            }
            break;
        case ACT_UP:
        case ACT_ROTATE_CW:
            if (tryRotateSRS(state.board, state.currentPiece, true)) {
                state.needRedraw = true;
                playSoundAsync(SFX_ROTATE, state.soundEnabled);
            }
            break;
        case ACT_ROTATE_CCW:
            if (tryRotateSRS(state.board, state.currentPiece, false)) {
                state.needRedraw = true;
                playSoundAsync(SFX_ROTATE, state.soundEnabled);
            }
            break;
        case ACT_DOWN:
        case ACT_SOFT_DROP:
            if (tryMovePiece(state, 1, 0)) {
                state.score += calculateDropPoints(1, false);
                updateHighScoreIfNeeded(state);
                state.dropTimerMs = 0.0;
            } else {
                lockAndAdvance(state);
            }
            break;
        case ACT_HARD_DROP: {
            int dropped = 0;
            while (tryMovePiece(state, 1, 0)) {
                ++dropped;
            }
            state.score += calculateDropPoints(dropped, true);
            lockAndAdvance(state);
            break;
        }
        case ACT_HOLD:
            handleHoldPiece(state);
            break;
        case ACT_PAUSE:
            state.screen = STATE_PAUSED;
            state.pauseSelection = 0;
            state.needRedraw = true;
            break;
        case ACT_TOGGLE_SOUND:
            state.soundEnabled = !state.soundEnabled;
            state.needRedraw = true;
            break;
        case ACT_QUIT:
            state.isRunning = false;
            break;
        default:
            break;
    }
}

void handleLanguageInput(GameState& state, KeyAction action) {
    switch (action) {
        case ACT_UP:
        case ACT_DOWN:
            state.langSelection = (state.langSelection + 1) % 2;
            state.needRedraw = true;
            break;
        case ACT_SELECT:
            state.language = (state.langSelection == 0) ? LANG_VI : LANG_EN;
            state.screen = STATE_MENU;
            state.menuSelection = 0;
            state.needRedraw = true;
            break;
        case ACT_QUIT:
            state.isRunning = false;
            break;
        default:
            break;
    }
}

void handleMenuInput(GameState& state, KeyAction action) {
    switch (action) {
        case ACT_UP:
            state.menuSelection = (state.menuSelection + 3) % 4;
            state.needRedraw = true;
            break;
        case ACT_DOWN:
            state.menuSelection = (state.menuSelection + 1) % 4;
            state.needRedraw = true;
            break;
        case ACT_SELECT:
            if (state.menuSelection == 0) {
                startNewGame(state);
            } else if (state.menuSelection == 1) {
                state.soundEnabled = !state.soundEnabled;
                state.needRedraw = true;
            } else if (state.menuSelection == 2) {
                state.language = (state.language == LANG_VI) ? LANG_EN : LANG_VI;
                state.needRedraw = true;
            } else {
                state.isRunning = false;
            }
            break;
        case ACT_QUIT:
            state.isRunning = false;
            break;
        default:
            break;
    }
}

void handlePausedInput(GameState& state, KeyAction action) {
    switch (action) {
        case ACT_UP:
            state.pauseSelection = (state.pauseSelection + 2) % 3;
            state.needRedraw = true;
            break;
        case ACT_DOWN:
            state.pauseSelection = (state.pauseSelection + 1) % 3;
            state.needRedraw = true;
            break;
        case ACT_PAUSE:
            state.screen = STATE_PLAYING;
            state.needRedraw = true;
            break;
        case ACT_SELECT:
            if (state.pauseSelection == 0) {
                state.screen = STATE_PLAYING;
                state.needRedraw = true;
            } else if (state.pauseSelection == 1) {
                startNewGame(state);
            } else {
                state.screen = STATE_MENU;
                state.menuSelection = 0;
                state.needRedraw = true;
            }
            break;
        case ACT_QUIT:
            state.isRunning = false;
            break;
        default:
            break;
    }
}

void handleGameOverInput(GameState& state, KeyAction action) {
    switch (action) {
        case ACT_UP:
            state.gameOverSelection = (state.gameOverSelection + 2) % 3;
            state.needRedraw = true;
            break;
        case ACT_DOWN:
            state.gameOverSelection = (state.gameOverSelection + 1) % 3;
            state.needRedraw = true;
            break;
        case ACT_SELECT:
            if (state.gameOverSelection == 0) {
                startNewGame(state);
            } else if (state.gameOverSelection == 1) {
                state.screen = STATE_MENU;
                state.menuSelection = 0;
                state.needRedraw = true;
            } else {
                state.isRunning = false;
            }
            break;
        case ACT_QUIT:
            state.isRunning = false;
            break;
        default:
            break;
    }
}

} // namespace

void initGameState(GameState& state) {
    std::memset(state.board, 0, sizeof(state.board));
    state.highScore = loadHighScore(kHighScoreFile);
    state.score = 0;
    state.level = 1;
    state.linesCleared = 0;
    state.dropIntervalMs = computeDropInterval(1);
    state.dropTimerMs = 0.0;
    state.screen = STATE_LANGUAGE;
    state.lastRenderedScreen = STATE_LANGUAGE;
    state.language = LANG_VI;
    state.langSelection = 0;
    state.needRedraw = true;
    state.isRunning = true;
    state.menuSelection = 0;
}

void startNewGame(GameState& state) {
    std::memset(state.board, 0, sizeof(state.board));
    state.bag.reset();
    state.score = 0;
    state.level = 1;
    state.linesCleared = 0;
    state.dropIntervalMs = computeDropInterval(1);
    state.dropTimerMs = 0.0;
    state.holdType = TETRO_NONE;
    state.canHold = true;

    state.currentPiece = createTetromino(state.bag.next(), 0, 3);
    state.nextType = state.bag.next();
    state.screen = STATE_PLAYING;
    state.needRedraw = true;
}

void runGameLoop(GameState& state) {
    using Clock = std::chrono::steady_clock;
    auto prevTime = Clock::now();
    double inputAccumulatorMs = 0.0;

    clearConsoleScreen();
    renderGame(state);
    state.lastRenderedScreen = state.screen;
    state.needRedraw = false;

    while (state.isRunning) {
        const auto now = Clock::now();
        const double deltaMs =
            std::chrono::duration<double, std::milli>(now - prevTime).count();
        prevTime = now;

        inputAccumulatorMs += deltaMs;

        // Nhịp đọc phím 60 FPS không chặn luồng
        if (inputAccumulatorMs >= kInputFrameMs) {
            inputAccumulatorMs -= kInputFrameMs;
            if (inputAccumulatorMs > kInputFrameMs * 2.0) {
                inputAccumulatorMs = 0.0;
            }

            const KeyAction action = pollInput();
            if (action != ACT_NONE) {
                switch (state.screen) {
                    case STATE_LANGUAGE: handleLanguageInput(state, action); break;
                    case STATE_MENU:     handleMenuInput(state, action); break;
                    case STATE_PLAYING:  handlePlayingInput(state, action); break;
                    case STATE_PAUSED:   handlePausedInput(state, action); break;
                    case STATE_GAMEOVER: handleGameOverInput(state, action); break;
                }
            }
        }

        // Nhịp rơi khối độc lập theo level
        if (state.screen == STATE_PLAYING) {
            state.dropTimerMs += deltaMs;
            if (state.dropTimerMs >= state.dropIntervalMs) {
                state.dropTimerMs -= state.dropIntervalMs;
                if (!tryMovePiece(state, 1, 0)) {
                    lockAndAdvance(state);
                }
            }
        }

        if (state.needRedraw) {
            if (state.screen != state.lastRenderedScreen) {
                clearConsoleScreen();
                state.lastRenderedScreen = state.screen;
            }
            renderGame(state);
            state.needRedraw = false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
