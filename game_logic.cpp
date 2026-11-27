#include "game_logic.h"

#include <cstring>

bool isCollision(const int board[ROWS][COLS], const Tetromino& piece) {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (piece.shape[r][c] == 0) {
                continue;
            }
            const int br = piece.row + r;
            const int bc = piece.col + c;

            if (bc < 0 || bc >= COLS || br >= ROWS) {
                return true;
            }
            if (br >= 0 && board[br][bc] != 0) {
                return true;
            }
        }
    }
    return false;
}

bool tryRotateSRS(const int board[ROWS][COLS], Tetromino& piece, bool clockwise) {
    if (piece.type == TETRO_NONE) {
        return false;
    }
    if (piece.type == TETRO_O) {
        return true;
    }

    const int fromRot = piece.rotation & 3;
    const int toRot = clockwise ? ((fromRot + 1) & 3) : ((fromRot + 3) & 3);

    Tetromino rotated = piece;
    rotated.rotation = toRot;
    rotateShapeMatrix(piece.shape, rotated.shape, piece.type, clockwise);

    const auto kicks = getSRSKickOffsets(piece.type, fromRot, toRot);
    for (const auto& kick : kicks) {
        Tetromino candidate = rotated;
        candidate.row += kick.dRow;
        candidate.col += kick.dCol;
        if (!isCollision(board, candidate)) {
            piece = candidate;
            return true;
        }
    }
    return false;
}

void lockPiece(int board[ROWS][COLS], const Tetromino& piece) {
    const int value = static_cast<int>(piece.type);
    if (value == TETRO_NONE) {
        return;
    }
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (piece.shape[r][c] == 0) {
                continue;
            }
            const int br = piece.row + r;
            const int bc = piece.col + c;
            if (br >= 0 && br < ROWS && bc >= 0 && bc < COLS) {
                board[br][bc] = value;
            }
        }
    }
}

int clearFullLines(int board[ROWS][COLS]) {
    int writeRow = ROWS - 1;
    int cleared = 0;

    for (int r = ROWS - 1; r >= 0; --r) {
        bool isFull = true;
        for (int c = 0; c < COLS; ++c) {
            if (board[r][c] == 0) {
                isFull = false;
                break;
            }
        }

        if (isFull) {
            ++cleared;
        } else {
            if (writeRow != r) {
                std::memcpy(board[writeRow], board[r], sizeof(int) * COLS);
            }
            --writeRow;
        }
    }

    for (int r = writeRow; r >= 0; --r) {
        std::memset(board[r], 0, sizeof(int) * COLS);
    }

    return cleared;
}

int calculatePoints(int linesCleared, int level) {
    const int safeLevel = (level < 1) ? 1 : level;
    switch (linesCleared) {
        case 1: return 100 * safeLevel;
        case 2: return 300 * safeLevel;
        case 3: return 500 * safeLevel;
        case 4: return 800 * safeLevel;
        default: return 0;
    }
}

int calculateDropPoints(int cellsDropped, bool isHardDrop) {
    if (cellsDropped <= 0) {
        return 0;
    }
    return cellsDropped * (isHardDrop ? 2 : 1);
}

Tetromino getGhostPiece(const int board[ROWS][COLS], const Tetromino& piece) {
    Tetromino ghost = piece;
    while (true) {
        Tetromino next = ghost;
        next.row += 1;
        if (isCollision(board, next)) {
            break;
        }
        ghost = next;
    }
    return ghost;
}
