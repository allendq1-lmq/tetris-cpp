#include "../src/game_logic.h"
#include "../src/tetromino.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>

namespace {

int gTestsRun = 0;
int gTestsPassed = 0;

#define CHECK_TRUE(cond, msg)                                                      \
    do {                                                                           \
        ++gTestsRun;                                                               \
        if (cond) {                                                                \
            ++gTestsPassed;                                                        \
        } else {                                                                   \
            std::cerr << "[FAIL] " << __func__ << ": " << (msg)                    \
                      << " (line " << __LINE__ << ")\n";                           \
        }                                                                          \
    } while (false)

void fillRow(int board[ROWS][COLS], int row, int value = 1) {
    for (int c = 0; c < COLS; ++c) {
        board[row][c] = value;
    }
}

void testCollisionBoundaries() {
    int board[ROWS][COLS]{};
    Tetromino t = createTetromino(TETRO_T, 0, 3);
    CHECK_TRUE(!isCollision(board, t), "Spawn giua bang khong duoc va cham");

    // Cham bien trai
    t.col = -1;
    CHECK_TRUE(isCollision(board, t), "Cham bien trai phai bao va cham");

    // Cham bien phai (T rong 3 cot: 0,1,2 -> col = 8 chiem 8,9,10 -> tran)
    t.col = 8;
    CHECK_TRUE(isCollision(board, t), "Cham bien phai phai bao va cham");

    // Sat bien phai hop le (col = 7 -> chiem 7,8,9)
    t.col = 7;
    CHECK_TRUE(!isCollision(board, t), "Sat bien phai hop le khong duoc va cham");

    // Cham day (T cao 2 hang 0,1 -> row = 19 chiem 19,20 -> tran)
    t.col = 3;
    t.row = 19;
    CHECK_TRUE(isCollision(board, t), "Cham day phai bao va cham");

    // Cham khoi da khoa
    t.row = 5;
    board[6][4] = TETRO_J;
    CHECK_TRUE(isCollision(board, t), "De len o da khoa phai bao va cham");
}

void testClearFullLinesSingleDoubleTetris() {
    // 1. Xoa 1 hang
    {
        int board[ROWS][COLS]{};
        fillRow(board, ROWS - 1, TETRO_I);
        board[ROWS - 2][0] = TETRO_T;
        const int cleared = clearFullLines(board);
        CHECK_TRUE(cleared == 1, "Phai xoa dung 1 hang");
        CHECK_TRUE(board[ROWS - 1][0] == TETRO_T && board[ROWS - 1][1] == 0,
                   "Hang phia tren phai don xuong day sau khi xoa 1 hang");
    }

    // 2. Xoa 2 hang (khong lien tiep va lien tiep)
    {
        int board[ROWS][COLS]{};
        fillRow(board, ROWS - 1, TETRO_J);
        board[ROWS - 2][4] = TETRO_L;
        fillRow(board, ROWS - 3, TETRO_S);
        board[ROWS - 4][9] = TETRO_Z;

        const int cleared = clearFullLines(board);
        CHECK_TRUE(cleared == 2, "Phai xoa dung 2 hang");
        CHECK_TRUE(board[ROWS - 1][4] == TETRO_L && board[ROWS - 1][0] == 0,
                   "Hang giua phai don xuong ROWS-1");
        CHECK_TRUE(board[ROWS - 2][9] == TETRO_Z && board[ROWS - 2][0] == 0,
                   "Hang tren cung co khoi phai don xuong ROWS-2");
    }

    // 3. Xoa 4 hang lien tiep (Tetris)
    {
        int board[ROWS][COLS]{};
        for (int r = ROWS - 4; r < ROWS; ++r) {
            fillRow(board, r, TETRO_I);
        }
        board[ROWS - 5][2] = TETRO_O;
        const int cleared = clearFullLines(board);
        CHECK_TRUE(cleared == 4, "Phai xoa dung 4 hang (Tetris)");
        CHECK_TRUE(board[ROWS - 1][2] == TETRO_O, "Khoi o ROWS-5 phai roi xuong day");
        for (int r = 0; r < ROWS - 1; ++r) {
            for (int c = 0; c < COLS; ++c) {
                CHECK_TRUE(board[r][c] == 0, "Cac hang tren phai duoc xoa sach");
            }
        }
    }
}

void testSRSWallKickTAndI() {
    // Wall Kick cho khoi T sat tuong trai:
    // T o rotation 1 (dung doc, cot 1 va 2 cua ma tran 3x3 chiem cot 0 va 1 cua board -> col = -1)
    {
        int board[ROWS][COLS]{};
        Tetromino t = createTetromino(TETRO_T, 5, 3);
        CHECK_TRUE(tryRotateSRS(board, t, true), "Xoay T 0->1 giua bang phai thanh cong");
        t.col = -1; // Sat mep trai
        CHECK_TRUE(!isCollision(board, t), "T rotation 1 tai col=-1 phai hop le");
        // Xoay nguoc ve 0 (1->0) hoac xoay tiep sang 2 (1->2) bi vuong tuong trai neu giu col=-1
        // Wall kick 1->2 phai day sang phai (col=0)
        CHECK_TRUE(tryRotateSRS(board, t, true), "T rotation 1->2 sat tuong trai phai Wall Kick duoc");
        CHECK_TRUE(t.rotation == 2 && t.col == 0, "T phai duoc day sang col=0 sau Wall Kick");
    }

    // Wall Kick cho khoi I sat tuong phai:
    {
        int board[ROWS][COLS]{};
        Tetromino iPiece = createTetromino(TETRO_I, 5, 3);
        CHECK_TRUE(tryRotateSRS(board, iPiece, true), "Xoay I 0->1 giua bang phai thanh cong");
        // O rotation 1, thanh I nam o cot 2 cua ma tran 4x4 -> sat tuong phai la col = 7 (chiem cot 9)
        iPiece.col = 7;
        CHECK_TRUE(!isCollision(board, iPiece), "I rotation 1 tai col=7 phai hop le");
        // Xoay tiep 1->2 (nam ngang) tai col=7 se vuong tuong phai, Wall Kick I (1->2) phai dich trai ve col=6
        CHECK_TRUE(tryRotateSRS(board, iPiece, true), "I rotation 1->2 sat tuong phai phai Wall Kick duoc");
        CHECK_TRUE(iPiece.rotation == 2 && iPiece.col == 6,
                   "Khoi I phai duoc dich ve col=6 sau Wall Kick sat tuong phai");
    }
}

void testSevenBagRandom() {
    SevenBag bag(12345u);
    for (int round = 0; round < 5; ++round) {
        std::set<int> seen;
        for (int i = 0; i < 7; ++i) {
            const TetrominoType t = bag.next();
            CHECK_TRUE(t >= TETRO_I && t <= TETRO_Z, "Loai khoi phai nam trong I..Z");
            seen.insert(static_cast<int>(t));
        }
        CHECK_TRUE(seen.size() == 7, "Moi tui 7-Bag phai chua du 7 khoi khac nhau");
    }
}

void testScoringAndGhostPiece() {
    CHECK_TRUE(calculatePoints(1, 2) == 200, "1 hang level 2 = 200");
    CHECK_TRUE(calculatePoints(4, 3) == 2400, "4 hang level 3 = 2400");
    CHECK_TRUE(calculateDropPoints(5, true) == 10, "Hard drop 5 o = 10");

    int board[ROWS][COLS]{};
    board[ROWS - 1][4] = TETRO_J;
    Tetromino o = createTetromino(TETRO_O, 0, 3); // Chiem cot 4,5
    Tetromino ghost = getGhostPiece(board, o);
    // O chiem hang 0,1 trong shape -> cham board[19][4] nen ghost.row phai dung o 17 (chiem hang 17,18)
    CHECK_TRUE(ghost.row == ROWS - 3, "Ghost Piece phai dung ngay tren khoi da khoa");
}

} // namespace

int main() {
    testCollisionBoundaries();
    testClearFullLinesSingleDoubleTetris();
    testSRSWallKickTAndI();
    testSevenBagRandom();
    testScoringAndGhostPiece();

    std::cout << "Ket qua Unit Test: " << gTestsPassed << "/" << gTestsRun << " assertions PASS.\n";
    return (gTestsPassed == gTestsRun) ? 0 : 1;
}
