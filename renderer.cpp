#include "renderer.h"

#include <windows.h>

#include <sstream>
#include <string>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

namespace {

HANDLE gConsoleOut = nullptr;
DWORD gOriginalMode = 0;
UINT gOriginalCP = 0;
WORD gDefaultAttr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
bool gConsoleInitialized = false;
bool gVtEnabled = false;

struct RgbColor {
    int r;
    int g;
    int b;
};

RgbColor getPieceRgb(TetrominoType type) {
    switch (type) {
        case TETRO_I: return {0, 229, 255};   // Cyan
        case TETRO_J: return {59, 130, 246};  // Blue
        case TETRO_L: return {249, 115, 22};  // Orange
        case TETRO_O: return {250, 204, 21};  // Yellow
        case TETRO_S: return {34, 197, 94};   // Green
        case TETRO_T: return {168, 85, 247};  // Purple
        case TETRO_Z: return {239, 68, 68};   // Red
        default:      return {203, 213, 225};
    }
}

std::string fgRgb(int r, int g, int b) {
    if (!gVtEnabled) {
        return "";
    }
    return "\x1b[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
}

std::string fgRgb(const RgbColor& c) {
    return fgRgb(c.r, c.g, c.b);
}

std::string resetAnsi() {
    return gVtEnabled ? "\x1b[0m" : "";
}

std::string moveCursorAnsi(int x, int y) {
    // ANSI 1-indexed: row = y + 1, col = x + 1
    return "\x1b[" + std::to_string(y + 1) + ";" + std::to_string(x + 1) + "H";
}

void writeAt(std::string& buf, int x, int y, const std::string& text) {
    if (gVtEnabled) {
        buf += moveCursorAnsi(x, y);
        buf += text;
    } else {
        COORD pos{static_cast<SHORT>(x), static_cast<SHORT>(y)};
        SetConsoleCursorPosition(gConsoleOut, pos);
        DWORD written = 0;
        WriteConsoleA(gConsoleOut, text.c_str(), static_cast<DWORD>(text.size()), &written, nullptr);
    }
}

void flushBuffer(const std::string& buf) {
    if (!gConsoleOut || buf.empty()) {
        return;
    }
    DWORD written = 0;
    WriteConsoleA(gConsoleOut, buf.c_str(), static_cast<DWORD>(buf.size()), &written, nullptr);
}

std::string repeatStr(const std::string& s, int count) {
    std::string out;
    out.reserve(s.size() * static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        out += s;
    }
    return out;
}

int utf8DisplayWidth(const std::string& s) {
    int count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

void appendBox(std::string& buf, int x, int y, int width, int height,
               const std::string& title, const RgbColor& borderColor) {
    const std::string bc = fgRgb(borderColor);
    const std::string tc = fgRgb(241, 245, 249);
    const std::string rst = resetAnsi();
    const int titleWidth = utf8DisplayWidth(title);

    std::string top = bc + "\xE2\x95\xAD"; // ╭
    if (!title.empty() && titleWidth + 4 < width) {
        const int leftDash = 1;
        const int rightDash = width - 2 - leftDash - titleWidth - 2;
        top += repeatStr("\xE2\x94\x80", leftDash); // ─
        top += " " + tc + title + bc + " ";
        top += repeatStr("\xE2\x94\x80", rightDash);
    } else {
        top += repeatStr("\xE2\x94\x80", width - 2);
    }
    top += "\xE2\x95\xAE" + rst; // ╮
    writeAt(buf, x, y, top);

    for (int row = 1; row < height - 1; ++row) {
        writeAt(buf, x, y + row, bc + "\xE2\x94\x82" + rst);                  // │
        writeAt(buf, x + width - 1, y + row, bc + "\xE2\x94\x82" + rst);      // │
    }

    std::string bottom = bc + "\xE2\x95\xB0" + repeatStr("\xE2\x94\x80", width - 2) + "\xE2\x95\xAF" + rst; // ╰─╯
    writeAt(buf, x, y + height - 1, bottom);
}

void appendMiniPiece(std::string& buf, int startX, int startY, TetrominoType type, bool dimmed = false) {
    const std::string rst = resetAnsi();
    const Tetromino piece = (type != TETRO_NONE) ? createTetromino(type, 0, 0) : Tetromino{};
    RgbColor rgb = getPieceRgb(type);
    if (dimmed) {
        rgb = {rgb.r / 3, rgb.g / 3, rgb.b / 3};
    }
    const std::string color = fgRgb(rgb);

    // Dùng ký tự khối đặc UTF-8: █ (\xE2\x96\x88) hoặc ▌ (\xE2\x96\x8C)
    const std::string cellBlock = color + "\xE2\x96\x88\xE2\x96\x88" + rst;

    for (int r = 0; r < 3; ++r) {
        std::string line;
        for (int c = 0; c < 4; ++c) {
            if (type != TETRO_NONE && piece.shape[r][c] != 0) {
                line += cellBlock;
            } else {
                line += "  ";
            }
        }
        writeAt(buf, startX, startY + r, line);
    }
}

void renderPlaying(const GameState& state) {
    std::string buf;
    buf.reserve(8192);

    const bool isVi = (state.language == LANG_VI);
    const RgbColor panelBorder{71, 85, 105};
    const RgbColor boardBorder{148, 163, 184};
    const RgbColor labelColor{148, 163, 184};
    const RgbColor valueColor{248, 250, 252};
    const std::string rst = resetAnsi();

    // Bố cục 3 cột chuẩn:
    // Trái: HOLD + CONTROLS | Giữa: BOARD 20x10 | Phải: NEXT + STATS
    const int leftX = 2;
    const int leftW = 20;
    const int boardX = 24;
    const int boardY = 1;
    const int rightX = boardX + COLS * 2 + 4;
    const int rightW = 20;

    // 1. Cột trái: HOLD
    appendBox(buf, leftX, 1, leftW, 6, isVi ? "GIỮ" : "HOLD",
              state.canHold ? panelBorder : RgbColor{51, 65, 85});
    appendMiniPiece(buf, leftX + 6, 3, state.holdType, !state.canHold);

    // 2. Cột trái: CONTROLS
    appendBox(buf, leftX, 8, leftW, 15, isVi ? "ĐIỀU KHIỂN" : "CONTROLS", panelBorder);
    writeAt(buf, leftX + 2, 10, fgRgb(labelColor) + (isVi ? "Di chuyển " : "Move      ") + fgRgb(valueColor) + "A/D \xE2\x86\x90\xE2\x86\x92" + rst);
    writeAt(buf, leftX + 2, 12, fgRgb(labelColor) + (isVi ? "Xoay      " : "Rotate    ") + fgRgb(valueColor) + "W/\xE2\x86\x91, Z" + rst);
    writeAt(buf, leftX + 2, 14, fgRgb(labelColor) + (isVi ? "Rơi nhẹ   " : "Soft Drop ") + fgRgb(valueColor) + "S / \xE2\x86\x93" + rst);
    writeAt(buf, leftX + 2, 16, fgRgb(labelColor) + (isVi ? "Rơi nhanh " : "Hard Drop ") + fgRgb(valueColor) + "Space" + rst);
    writeAt(buf, leftX + 2, 18, fgRgb(labelColor) + (isVi ? "Giữ khối  " : "Hold      ") + fgRgb(valueColor) + "C/Shift" + rst);
    writeAt(buf, leftX + 2, 20, fgRgb(labelColor) + (isVi ? "Tạm dừng  " : "Pause     ") + fgRgb(valueColor) + "P / Esc" + rst);

    // 3. Cột giữa: BOARD 20x10
    appendBox(buf, boardX, boardY, COLS * 2 + 2, ROWS + 2, "TETRIS", boardBorder);
    const Tetromino ghost = getGhostPiece(state.board, state.currentPiece);

    for (int r = 0; r < ROWS; ++r) {
        std::string rowStr;
        rowStr.reserve(256);
        for (int c = 0; c < COLS; ++c) {
            bool isCurrent = false;
            const int localR = r - state.currentPiece.row;
            const int localC = c - state.currentPiece.col;
            if (localR >= 0 && localR < 4 && localC >= 0 && localC < 4 &&
                state.currentPiece.shape[localR][localC] != 0) {
                isCurrent = true;
            }

            bool isGhost = false;
            if (!isCurrent) {
                const int gR = r - ghost.row;
                const int gC = c - ghost.col;
                if (gR >= 0 && gR < 4 && gC >= 0 && gC < 4 &&
                    ghost.shape[gR][gC] != 0) {
                    isGhost = true;
                }
            }

            if (isCurrent) {
                const RgbColor rgb = getPieceRgb(state.currentPiece.type);
                rowStr += fgRgb(rgb) + "\xE2\x96\x88\xE2\x96\x88" + rst; // ██
            } else if (state.board[r][c] != 0) {
                const RgbColor rgb = getPieceRgb(static_cast<TetrominoType>(state.board[r][c]));
                rowStr += fgRgb(rgb) + "\xE2\x96\x88\xE2\x96\x88" + rst; // ██
            } else if (isGhost) {
                const RgbColor rgb = getPieceRgb(state.currentPiece.type);
                rowStr += fgRgb(rgb.r / 3, rgb.g / 3, rgb.b / 3) + "\xE2\x96\x92\xE2\x96\x92" + rst; // ▒▒
            } else {
                // Lưới nền chấm mờ giống web Tetris
                rowStr += fgRgb(45, 55, 72) + "\xC2\xB7 " + rst; // · 
            }
        }
        writeAt(buf, boardX + 1, boardY + 1 + r, rowStr);
    }

    // 4. Cột phải: NEXT
    appendBox(buf, rightX, 1, rightW, 6, isVi ? "TIẾP THEO" : "NEXT", panelBorder);
    appendMiniPiece(buf, rightX + 6, 3, state.nextType, false);

    // 5. Cột phải: STATS
    appendBox(buf, rightX, 8, rightW, 15, isVi ? "THỐNG KÊ" : "STATS", panelBorder);
    writeAt(buf, rightX + 2, 10, fgRgb(labelColor) + (isVi ? "ĐIỂM" : "SCORE") + rst);
    writeAt(buf, rightX + 2, 11, fgRgb(250, 204, 21) + std::to_string(state.score) + "        " + rst);

    writeAt(buf, rightX + 2, 13, fgRgb(labelColor) + (isVi ? "ĐIỂM CAO" : "HIGH SCORE") + rst);
    writeAt(buf, rightX + 2, 14, fgRgb(34, 197, 94) + std::to_string(state.highScore) + "        " + rst);

    writeAt(buf, rightX + 2, 16, fgRgb(labelColor) + (isVi ? "CẤP ĐỘ  " : "LEVEL   ") + fgRgb(0, 229, 255) + std::to_string(state.level) + "    " + rst);
    writeAt(buf, rightX + 2, 18, fgRgb(labelColor) + (isVi ? "HÀNG    " : "LINES   ") + fgRgb(valueColor) + std::to_string(state.linesCleared) + "    " + rst);
    const std::string soundState = isVi
        ? (state.soundEnabled ? fgRgb(34, 197, 94) + "BẬT" : fgRgb(239, 68, 68) + "TẮT")
        : (state.soundEnabled ? fgRgb(34, 197, 94) + "ON " : fgRgb(239, 68, 68) + "OFF");
    writeAt(buf, rightX + 2, 20, fgRgb(labelColor) + (isVi ? "ÂM     " : "SOUND   ") +
            soundState + fgRgb(labelColor) + " (M)" + rst);

    flushBuffer(buf);
}

void renderLanguage(const GameState& state) {
    std::string buf;
    const RgbColor border{0, 229, 255};
    const RgbColor accent{250, 204, 21};
    const RgbColor muted{148, 163, 184};
    const RgbColor normal{241, 245, 249};
    const std::string rst = resetAnsi();

    appendBox(buf, 10, 2, 46, 15, "TETRIS", border);
    writeAt(buf, 27, 4, fgRgb(border) + "T E T R I S" + rst);
    writeAt(buf, 16, 6, fgRgb(normal) + "Chọn ngôn ngữ / Select Language" + rst);

    auto item = [&](int idx, const std::string& label, int y) {
        const bool sel = (state.langSelection == idx);
        writeAt(buf, 23, y,
                (sel ? fgRgb(accent) + "\xE2\x96\xB6 " : fgRgb(normal) + "  ") + label + rst);
    };

    item(0, "Tiếng Việt", 9);
    item(1, "English", 11);

    writeAt(buf, 22, 14, fgRgb(muted) + "Use \xE2\x86\x91/\xE2\x86\x93 + Enter" + rst);
    flushBuffer(buf);
}

void renderMenu(const GameState& state) {
    std::string buf;
    const bool isVi = (state.language == LANG_VI);
    const RgbColor border{0, 229, 255};
    const RgbColor accent{250, 204, 21};
    const RgbColor muted{148, 163, 184};
    const RgbColor normal{241, 245, 249};
    const std::string rst = resetAnsi();

    appendBox(buf, 10, 2, 46, 19, "TETRIS", border);
    writeAt(buf, 27, 4, fgRgb(border) + "T E T R I S" + rst);
    writeAt(buf, 23, 6, fgRgb(34, 197, 94) + (isVi ? "Điểm cao: " : "High Score: ") + std::to_string(state.highScore) + rst);

    auto item = [&](int idx, const std::string& label, int y) {
        const bool sel = (state.menuSelection == idx);
        writeAt(buf, 20, y,
                (sel ? fgRgb(accent) + "\xE2\x96\xB6 " : fgRgb(normal) + "  ") + label + rst);
    };

    item(0, isVi ? "Bắt đầu" : "Start Game", 9);
    item(1, isVi ? (std::string("Âm thanh: ") + (state.soundEnabled ? "BẬT" : "TẮT"))
                 : (std::string("Sound: ") + (state.soundEnabled ? "ON " : "OFF")), 11);
    item(2, isVi ? "Ngôn ngữ: Tiếng Việt" : "Language: English", 13);
    item(3, isVi ? "Thoát" : "Quit", 15);

    writeAt(buf, 17, 18, fgRgb(muted) + (isVi ? "Dùng \xE2\x86\x91/\xE2\x86\x93 + Enter để chọn" : "Use \xE2\x86\x91/\xE2\x86\x93 + Enter to select") + rst);
    flushBuffer(buf);
}

void renderPaused(const GameState& state) {
    std::string buf;
    const bool isVi = (state.language == LANG_VI);
    const RgbColor border{250, 204, 21};
    const RgbColor accent{0, 229, 255};
    const RgbColor muted{148, 163, 184};
    const RgbColor normal{241, 245, 249};
    const std::string rst = resetAnsi();

    appendBox(buf, 16, 5, 34, 12, isVi ? "TẠM DỪNG" : "PAUSED", border);
    auto item = [&](int idx, const std::string& label, int y) {
        const bool sel = (state.pauseSelection == idx);
        writeAt(buf, 23, y,
                (sel ? fgRgb(accent) + "\xE2\x96\xB6 " : fgRgb(normal) + "  ") + label + rst);
    };

    item(0, isVi ? "Tiếp tục" : "Resume", 8);
    item(1, isVi ? "Chơi lại" : "Restart", 10);
    item(2, isVi ? "Về Menu chính" : "Back to Menu", 12);

    writeAt(buf, 18, 14, fgRgb(muted) + (isVi ? "Nhấn P hoặc Esc để tiếp tục" : "Press P or Esc to resume") + rst);
    flushBuffer(buf);
}

void renderGameOver(const GameState& state) {
    std::string buf;
    const bool isVi = (state.language == LANG_VI);
    const RgbColor border{239, 68, 68};
    const RgbColor accent{250, 204, 21};
    const RgbColor normal{241, 245, 249};
    const std::string rst = resetAnsi();

    appendBox(buf, 14, 3, 38, 16, isVi ? "KẾT THÚC" : "GAME OVER", border);
    writeAt(buf, 21, 5, fgRgb(accent) + (isVi ? "Điểm       : " : "Score      : ") + std::to_string(state.score) + rst);
    writeAt(buf, 21, 6, fgRgb(34, 197, 94) + (isVi ? "Điểm cao   : " : "High Score : ") + std::to_string(state.highScore) + rst);
    writeAt(buf, 21, 7, fgRgb(0, 229, 255) + (isVi ? "Cấp độ     : " : "Level      : ") + std::to_string(state.level) + rst);
    writeAt(buf, 21, 8, fgRgb(normal) + (isVi ? "Số hàng    : " : "Lines      : ") + std::to_string(state.linesCleared) + rst);

    auto item = [&](int idx, const std::string& label, int y) {
        const bool sel = (state.gameOverSelection == idx);
        writeAt(buf, 23, y,
                (sel ? fgRgb(accent) + "\xE2\x96\xB6 " : fgRgb(normal) + "  ") + label + rst);
    };

    item(0, isVi ? "Chơi lại" : "Play Again", 11);
    item(1, isVi ? "Về Menu chính" : "Back to Menu", 13);
    item(2, isVi ? "Thoát" : "Quit", 15);

    flushBuffer(buf);
}

} // namespace

void initConsole() {
    gConsoleOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (gConsoleOut == INVALID_HANDLE_VALUE) {
        gConsoleOut = nullptr;
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (GetConsoleScreenBufferInfo(gConsoleOut, &csbi)) {
        gDefaultAttr = csbi.wAttributes;
    }

    if (GetConsoleMode(gConsoleOut, &gOriginalMode)) {
        const DWORD desiredMode = gOriginalMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        if (SetConsoleMode(gConsoleOut, desiredMode)) {
            gVtEnabled = true;
        }
    }

    gOriginalCP = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);

    CONSOLE_CURSOR_INFO cursorInfo{};
    if (GetConsoleCursorInfo(gConsoleOut, &cursorInfo)) {
        cursorInfo.bVisible = FALSE;
        SetConsoleCursorInfo(gConsoleOut, &cursorInfo);
    }

    SetConsoleTitleA("Tetris");
    gConsoleInitialized = true;
}

void cleanupConsole() {
    if (!gConsoleInitialized || !gConsoleOut) {
        return;
    }

    if (gVtEnabled) {
        flushBuffer("\x1b[0m\x1b[?25h");
        SetConsoleMode(gConsoleOut, gOriginalMode);
    }
    if (gOriginalCP != 0) {
        SetConsoleOutputCP(gOriginalCP);
    }
    SetConsoleTextAttribute(gConsoleOut, gDefaultAttr);

    CONSOLE_CURSOR_INFO cursorInfo{};
    if (GetConsoleCursorInfo(gConsoleOut, &cursorInfo)) {
        cursorInfo.bVisible = TRUE;
        SetConsoleCursorInfo(gConsoleOut, &cursorInfo);
    }
    COORD bottom{0, 26};
    SetConsoleCursorPosition(gConsoleOut, bottom);
}

void clearConsoleScreen() {
    if (!gConsoleOut) {
        return;
    }
    if (gVtEnabled) {
        flushBuffer("\x1b[0m\x1b[2J\x1b[H");
        return;
    }
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(gConsoleOut, &csbi)) {
        return;
    }
    const DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
    COORD home{0, 0};
    DWORD written = 0;
    FillConsoleOutputCharacterA(gConsoleOut, ' ', cellCount, home, &written);
    FillConsoleOutputAttribute(gConsoleOut, gDefaultAttr, cellCount, home, &written);
    SetConsoleCursorPosition(gConsoleOut, home);
}

void renderGame(const GameState& state) {
    switch (state.screen) {
        case STATE_LANGUAGE: renderLanguage(state); break;
        case STATE_MENU:     renderMenu(state); break;
        case STATE_PLAYING:  renderPlaying(state); break;
        case STATE_PAUSED:   renderPaused(state); break;
        case STATE_GAMEOVER: renderGameOver(state); break;
    }
}
