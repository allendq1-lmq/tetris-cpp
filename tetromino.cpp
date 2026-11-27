#include "tetromino.h"

#include <algorithm>
#include <cstring>

namespace {

constexpr int kShapes[8][4][4] = {
    // TETRO_NONE
    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_I (4x4)
    {{0, 0, 0, 0}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_J (3x3)
    {{1, 0, 0, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_L (3x3)
    {{0, 0, 1, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_O (4x4)
    {{0, 1, 1, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_S (3x3)
    {{0, 1, 1, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_T (3x3)
    {{0, 1, 0, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // TETRO_Z (3x3)
    {{1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
};

int transitionIndex(int fromRot, int toRot) {
    // 0: 0->1, 1: 1->0, 2: 1->2, 3: 2->1, 4: 2->3, 5: 3->2, 6: 3->0, 7: 0->3
    if (fromRot == 0 && toRot == 1) return 0;
    if (fromRot == 1 && toRot == 0) return 1;
    if (fromRot == 1 && toRot == 2) return 2;
    if (fromRot == 2 && toRot == 1) return 3;
    if (fromRot == 2 && toRot == 3) return 4;
    if (fromRot == 3 && toRot == 2) return 5;
    if (fromRot == 3 && toRot == 0) return 6;
    if (fromRot == 0 && toRot == 3) return 7;
    return -1;
}

// Bảng Wall Kick SRS (dRow = -dy, dCol = +dx) cho nhóm J, L, S, T, Z.
constexpr KickOffset kJLSTZKicks[8][5] = {
    {{0, 0}, {0, -1}, {-1, -1}, {2, 0}, {2, -1}}, // 0 -> 1
    {{0, 0}, {0, 1}, {1, 1}, {-2, 0}, {-2, 1}},   // 1 -> 0
    {{0, 0}, {0, 1}, {1, 1}, {-2, 0}, {-2, 1}},   // 1 -> 2
    {{0, 0}, {0, -1}, {-1, -1}, {2, 0}, {2, -1}}, // 2 -> 1
    {{0, 0}, {0, 1}, {-1, 1}, {2, 0}, {2, 1}},    // 2 -> 3
    {{0, 0}, {0, -1}, {1, -1}, {-2, 0}, {-2, -1}},// 3 -> 2
    {{0, 0}, {0, -1}, {1, -1}, {-2, 0}, {-2, -1}},// 3 -> 0
    {{0, 0}, {0, 1}, {-1, 1}, {2, 0}, {2, 1}}     // 0 -> 3
};

// Bảng Wall Kick SRS (dRow = -dy, dCol = +dx) cho khối I.
constexpr KickOffset kIKicks[8][5] = {
    {{0, 0}, {0, -2}, {0, 1}, {1, -2}, {-2, 1}},  // 0 -> 1
    {{0, 0}, {0, 2}, {0, -1}, {-1, 2}, {2, -1}},  // 1 -> 0
    {{0, 0}, {0, -1}, {0, 2}, {-2, -1}, {1, 2}},  // 1 -> 2
    {{0, 0}, {0, 1}, {0, -2}, {2, 1}, {-1, -2}},  // 2 -> 1
    {{0, 0}, {0, 2}, {0, -1}, {-1, 2}, {2, -1}},  // 2 -> 3
    {{0, 0}, {0, -2}, {0, 1}, {1, -2}, {-2, 1}},  // 3 -> 2
    {{0, 0}, {0, 1}, {0, -2}, {2, 1}, {-1, -2}},  // 3 -> 0
    {{0, 0}, {0, -1}, {0, 2}, {-2, -1}, {1, 2}}   // 0 -> 3
};

} // namespace

Tetromino createTetromino(TetrominoType type, int spawnRow, int spawnCol) {
    Tetromino t;
    t.type = type;
    t.rotation = 0;
    t.row = spawnRow;
    t.col = spawnCol;

    const int idx = static_cast<int>(type);
    if (idx >= 0 && idx <= 7) {
        std::memcpy(t.shape, kShapes[idx], sizeof(t.shape));
    }
    return t;
}

void rotateShapeMatrix(const int src[4][4], int dst[4][4], TetrominoType type, bool clockwise) {
    int temp[4][4]{};

    if (type == TETRO_O || type == TETRO_NONE) {
        std::memcpy(temp, src, sizeof(temp));
    } else if (type == TETRO_I) {
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                if (clockwise) {
                    temp[c][3 - r] = src[r][c];
                } else {
                    temp[3 - c][r] = src[r][c];
                }
            }
        }
    } else {
        // Nhóm J, L, S, T, Z xoay quanh tâm ma trận 3x3.
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (clockwise) {
                    temp[c][2 - r] = src[r][c];
                } else {
                    temp[2 - c][r] = src[r][c];
                }
            }
        }
    }

    std::memcpy(dst, temp, sizeof(temp));
}

std::array<KickOffset, 5> getSRSKickOffsets(TetrominoType type, int fromRot, int toRot) {
    std::array<KickOffset, 5> result{{{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}};
    if (type == TETRO_O || type == TETRO_NONE) {
        return result;
    }

    const int idx = transitionIndex(fromRot & 3, toRot & 3);
    if (idx < 0) {
        return result;
    }

    const KickOffset* table = (type == TETRO_I) ? kIKicks[idx] : kJLSTZKicks[idx];
    for (int i = 0; i < 5; ++i) {
        result[static_cast<std::size_t>(i)] = table[i];
    }
    return result;
}

SevenBag::SevenBag()
    : rng_(std::random_device{}()) {
    refillBag();
}

SevenBag::SevenBag(std::uint32_t seed)
    : rng_(seed) {
    refillBag();
}

void SevenBag::refillBag() {
    bag_ = {TETRO_I, TETRO_J, TETRO_L, TETRO_O, TETRO_S, TETRO_T, TETRO_Z};
    std::shuffle(bag_.begin(), bag_.end(), rng_);
    index_ = 0;
}

TetrominoType SevenBag::next() {
    if (index_ >= 7) {
        refillBag();
    }
    const TetrominoType piece = bag_[static_cast<std::size_t>(index_)];
    ++index_;
    if (index_ >= 7) {
        refillBag();
    }
    return piece;
}

TetrominoType SevenBag::peek() const {
    return bag_[static_cast<std::size_t>(index_)];
}

void SevenBag::reset() {
    refillBag();
}
