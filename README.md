# Tetris

Game **Tetris** viết bằng C++ trên Windows Console, hỗ trợ chuẩn xoay SRS, Wall Kick, 7-Bag Random, Ghost Piece, Hold Piece, âm thanh và giao diện song ngữ (**Tiếng Việt** / **English**).

## Cách cài đặt & mở game để chơi

### Bước 1: Tải mã nguồn về máy
- Bấm nút **Code → Download ZIP** trên GitHub rồi giải nén vào một thư mục (hoặc chạy `git clone`).
- Yêu cầu máy đã cài trình biên dịch C++17 (ví dụ MinGW-w64: mở PowerShell và chạy `winget install BrechtSanders.WinLibs.POSIX.UCRT`, sau đó mở lại terminal).

### Bước 2: Chạy game & tự động tạo icon ngoài Desktop
- Mở thư mục vừa giải nén và **nháy đúp chuột vào file `play.bat`** (hoặc chạy `.\play.bat` trong terminal).
- File `play.bat` sẽ tự động:
  1. Biên dịch `build\tetris.exe` (nếu chưa có) kèm logo **Tetris**.
  2. **Tạo sẵn icon `Tetris` ngoài Desktop** để những lần sau bạn chỉ cần bấm trực tiếp vào icon ngoài Desktop để chơi.
  3. Mở cửa sổ game **Tetris**.

### Bước 3: Chọn ngôn ngữ & chơi
- Khi vào game, chọn **Tiếng Việt** hoặc **English** bằng phím mũi tên `↑` / `↓` và nhấn `Enter` (có thể đổi lại ngôn ngữ bất cứ lúc nào ở Menu chính).

## Phím điều khiển
- `A` / `D` hoặc `←` / `→`: Di chuyển trái / phải
- `W` / `↑` hoặc `X`: Xoay khối cùng chiều kim đồng hồ
- `Z`: Xoay khối ngược chiều kim đồng hồ
- `S` / `↓`: Rơi nhẹ (Soft Drop)
- `Space`: Rơi nhanh (Hard Drop)
- `C` hoặc `Shift`: Giữ khối (Hold)
- `M`: Bật / tắt âm thanh
- `P` hoặc `Esc`: Tạm dừng

## Biên dịch & chạy Unit Test thủ công
```bat
build.bat
```

## Cấu trúc dự án
- `main.cpp` — Điểm vào chương trình & vòng lặp chính
- `game_state.h` / `game_state.cpp` — Quản lý trạng thái game (`LANGUAGE`, `MENU`, `PLAYING`, `PAUSED`, `GAMEOVER`)
- `tetromino.h` / `tetromino.cpp` — 7 khối chuẩn, xoay 90° SRS, Wall Kick, 7-Bag Random
- `game_logic.h` / `game_logic.cpp` — Kiểm tra va chạm, khóa khối, xóa hàng, tính điểm
- `renderer.h` / `renderer.cpp` — Giao diện Console 3 cột, song ngữ Việt/Anh, khử giật màn hình
- `input_audio.h` / `input_audio.cpp` — Điều khiển phím, lưu/đọc High Score, âm thanh `Beep()`
- `assets/` — Icon logo Tetris (`tetris.ico`, `tetris.rc`)
- `play.bat` — Tự động build, tạo icon Desktop và mở game
- `tests/` — Unit test cho logic va chạm, xóa hàng và xoay SRS
