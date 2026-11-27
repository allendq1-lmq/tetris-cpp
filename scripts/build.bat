@echo off
setlocal
cd /d "%~dp0\.."

if not exist build mkdir build

where g++ >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [BUILD] Su dung MinGW g++...
    set RES_OBJ=
    where windres >nul 2>nul
    if %ERRORLEVEL%==0 (
        windres assets\tetris.rc -O coff -o build\tetris_res.o
        if %ERRORLEVEL%==0 set RES_OBJ=build\tetris_res.o
    )
    g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isrc src\main.cpp src\game_state.cpp src\game_logic.cpp src\tetromino.cpp src\renderer.cpp src\input_audio.cpp %RES_OBJ% -o build\tetris.exe
    if %ERRORLEVEL% neq 0 exit /b %ERRORLEVEL%
    g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isrc tests\test_tetris.cpp src\game_logic.cpp src\tetromino.cpp -o build\test_tetris.exe
    if %ERRORLEVEL% neq 0 exit /b %ERRORLEVEL%
    echo [TEST] Chay unit test...
    build\test_tetris.exe
    exit /b %ERRORLEVEL%
)

where clang++ >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [BUILD] Su dung clang++...
    set RES_OBJ=
    where windres >nul 2>nul
    if %ERRORLEVEL%==0 (
        windres assets\tetris.rc -O coff -o build\tetris_res.o
        if %ERRORLEVEL%==0 set RES_OBJ=build\tetris_res.o
    )
    clang++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isrc src\main.cpp src\game_state.cpp src\game_logic.cpp src\tetromino.cpp src\renderer.cpp src\input_audio.cpp %RES_OBJ% -o build\tetris.exe
    if %ERRORLEVEL% neq 0 exit /b %ERRORLEVEL%
    clang++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isrc tests\test_tetris.cpp src\game_logic.cpp src\tetromino.cpp -o build\test_tetris.exe
    if %ERRORLEVEL% neq 0 exit /b %ERRORLEVEL%
    echo [TEST] Chay unit test...
    build\test_tetris.exe
    exit /b %ERRORLEVEL%
)

where cl >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [BUILD] Su dung MSVC cl.exe...
    set RES_OBJ=
    where rc >nul 2>nul
    if %ERRORLEVEL%==0 (
        rc /nologo /fo build\tetris.res assets\tetris.rc
        if %ERRORLEVEL%==0 set RES_OBJ=build\tetris.res
    )
    cl /std:c++17 /W4 /EHsc /O2 /Isrc src\main.cpp src\game_state.cpp src\game_logic.cpp src\tetromino.cpp src\renderer.cpp src\input_audio.cpp %RES_OBJ% /Fe:build\tetris.exe /Fo:build\
    if %ERRORLEVEL% neq 0 exit /b %ERRORLEVEL%
    cl /std:c++17 /W4 /EHsc /O2 /Isrc tests\test_tetris.cpp src\game_logic.cpp src\tetromino.cpp /Fe:build\test_tetris.exe /Fo:build\
    if %ERRORLEVEL% neq 0 exit /b %ERRORLEVEL%
    echo [TEST] Chay unit test...
    build\test_tetris.exe
    exit /b %ERRORLEVEL%
)

echo [ERROR] Khong tim thay trinh bien dich C++ (g++, clang++, hoac cl.exe) trong PATH.
echo Vui long cai MinGW-w64 (vi du: winget install BrechtSanders.WinLibs.POSIX.UCRT) hoac mo Developer Command Prompt for VS.
exit /b 1
