#include "input_audio.h"

#include <conio.h>
#include <windows.h>

#include <fstream>
#include <thread>

KeyAction pollInput() {
    static bool shiftWasDown = false;
    const HWND consoleWnd = GetConsoleWindow();
    const bool isFocused = (consoleWnd != nullptr && GetForegroundWindow() == consoleWnd);
    const bool shiftDown = isFocused && ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0);
    const bool shiftPressed = shiftDown && !shiftWasDown;
    shiftWasDown = shiftDown;
    if (shiftPressed) {
        return ACT_HOLD;
    }

    if (!_kbhit()) {
        return ACT_NONE;
    }

    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int ext = _getch();
        switch (ext) {
            case 75: return ACT_LEFT;      // Mũi tên trái
            case 77: return ACT_RIGHT;     // Mũi tên phải
            case 72: return ACT_UP;        // Mũi tên lên (Menu Up / Rotate CW)
            case 80: return ACT_DOWN;      // Mũi tên xuống (Menu Down / Soft Drop)
            default: return ACT_NONE;
        }
    }

    switch (ch) {
        case 'a':
        case 'A': return ACT_LEFT;
        case 'd':
        case 'D': return ACT_RIGHT;
        case 'w':
        case 'W':
        case 'x':
        case 'X': return ACT_ROTATE_CW;
        case 'z':
        case 'Z': return ACT_ROTATE_CCW;
        case 's':
        case 'S': return ACT_SOFT_DROP;
        case ' ': return ACT_HARD_DROP;
        case 'c':
        case 'C': return ACT_HOLD;
        case 'p':
        case 'P':
        case 27:  return ACT_PAUSE; // P hoặc Esc
        case 13:  return ACT_SELECT; // Enter
        case 'q':
        case 'Q': return ACT_QUIT;
        case 'm':
        case 'M': return ACT_TOGGLE_SOUND;
        default:  return ACT_NONE;
    }
}

int loadHighScore(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        return 0;
    }
    int score = 0;
    if (!(in >> score) || score < 0) {
        return 0;
    }
    return score;
}

bool saveHighScore(const std::string& filename, int score) {
    if (score < 0) {
        score = 0;
    }
    std::ofstream out(filename, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << score << '\n';
    return out.good();
}

void playSoundAsync(SoundEffect effect, bool soundEnabled) {
    if (!soundEnabled) {
        return;
    }

    DWORD freq = 0;
    DWORD duration = 0;
    switch (effect) {
        case SFX_MOVE:       freq = 320; duration = 20; break;
        case SFX_ROTATE:     freq = 520; duration = 25; break;
        case SFX_DROP:       freq = 220; duration = 35; break;
        case SFX_LINE_CLEAR: freq = 780; duration = 80; break;
        case SFX_GAMEOVER:   freq = 180; duration = 220; break;
        default: return;
    }

    std::thread([freq, duration]() {
        Beep(freq, duration);
    }).detach();
}
