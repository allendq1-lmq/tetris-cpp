#pragma once

#include "game_state.h"

// Cấu hình Console Win32: ẩn con trỏ, bật UTF-8 và lưu handle chuẩn.
void initConsole();

// Khôi phục trạng thái con trỏ Console khi thoát chương trình.
void cleanupConsole();

// Xóa toàn màn hình Console bằng Win32 API (chỉ dùng khi chuyển ScreenState).
void clearConsoleScreen();

// Vẽ toàn bộ giao diện theo ScreenState hiện tại (không dùng system("cls")).
void renderGame(const GameState& state);
