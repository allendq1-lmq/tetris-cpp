#pragma once

#include <string>

enum KeyAction {
    ACT_NONE = 0,
    ACT_LEFT,
    ACT_RIGHT,
    ACT_ROTATE_CW,
    ACT_ROTATE_CCW,
    ACT_SOFT_DROP,
    ACT_HARD_DROP,
    ACT_HOLD,
    ACT_PAUSE,
    ACT_SELECT,
    ACT_QUIT,
    ACT_UP,
    ACT_DOWN,
    ACT_TOGGLE_SOUND
};

enum SoundEffect {
    SFX_MOVE = 0,
    SFX_ROTATE,
    SFX_DROP,
    SFX_LINE_CLEAR,
    SFX_GAMEOVER
};

// Đọc phím không chặn luồng qua _kbhit() / _getch() (hỗ trợ phím mũi tên 2 byte).
KeyAction pollInput();

// Đọc / lưu High Score an toàn với file văn bản.
int loadHighScore(const std::string& filename);
bool saveHighScore(const std::string& filename, int score);

// Phát âm thanh Beep() bất đồng bộ không gây khựng vòng lặp game.
void playSoundAsync(SoundEffect effect, bool soundEnabled);
