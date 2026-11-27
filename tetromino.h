#pragma once

#include <array>
#include <cstdint>
#include <random>

enum TetrominoType {
    TETRO_NONE = 0,
    TETRO_I = 1,
    TETRO_J = 2,
    TETRO_L = 3,
    TETRO_O = 4,
    TETRO_S = 5,
    TETRO_T = 6,
    TETRO_Z = 7
};

struct Tetromino {
    int shape[4][4]{};
    TetrominoType type = TETRO_NONE;
    int rotation = 0; // 0: Spawn, 1: R (90 CW), 2: 2 (180), 3: L (90 CCW)
    int row = 0;
    int col = 3;
};

struct KickOffset {
    int dRow;
    int dCol;
};

// Tạo khối Tetromino chuẩn SRS ở trạng thái rotation = 0.
Tetromino createTetromino(TetrominoType type, int spawnRow = 0, int spawnCol = 3);

// Xoay ma trận 4x4 (I: 4x4, O: giữ nguyên, JLSTZ: 3x3 góc trên-trái) theo chuẩn SRS.
void rotateShapeMatrix(const int src[4][4], int dst[4][4], TetrominoType type, bool clockwise);

// Trả về danh sách 5 offset Wall Kick SRS cho phép xoay từ fromRot -> toRot.
std::array<KickOffset, 5> getSRSKickOffsets(TetrominoType type, int fromRot, int toRot);

// Bộ sinh ngẫu nhiên 7-Bag đảm bảo mỗi túi 7 khối không trùng lặp.
class SevenBag {
public:
    SevenBag();
    explicit SevenBag(std::uint32_t seed);

    TetrominoType next();
    TetrominoType peek() const;
    void reset();

private:
    void refillBag();

    std::mt19937 rng_;
    std::array<TetrominoType, 7> bag_{};
    int index_ = 7;
};
