#pragma once

#include "tetromino.h"

const int ROWS = 20;
const int COLS = 10;

// Kiểm tra khối có chạm biên trái/phải/đáy hoặc đè lên ô đã khóa trên bảng hay không.
bool isCollision(const int board[ROWS][COLS], const Tetromino& piece);

// Thử xoay khối theo chuẩn SRS kèm 5 offset Wall Kick. Trả về true nếu xoay thành công.
bool tryRotateSRS(const int board[ROWS][COLS], Tetromino& piece, bool clockwise);

// Khóa khối hiện tại vào bảng theo mã loại khối (1..7).
void lockPiece(int board[ROWS][COLS], const Tetromino& piece);

// Quét và xóa toàn bộ các hàng đầy cùng lúc, dồn các hàng phía trên xuống.
int clearFullLines(int board[ROWS][COLS]);

// Tính điểm xóa hàng chuẩn Tetris (1/2/3/4 hàng nhân theo level).
int calculatePoints(int linesCleared, int level);

// Tính điểm thưởng Soft Drop (+1/ô) và Hard Drop (+2/ô).
int calculateDropPoints(int cellsDropped, bool isHardDrop);

// Tính vị trí hình chiếu Ghost Piece nơi khối sẽ chạm đáy.
Tetromino getGhostPiece(const int board[ROWS][COLS], const Tetromino& piece);
