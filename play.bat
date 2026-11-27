@echo off
setlocal
cd /d "%~dp0"

if not exist "build\tetris.exe" (
    echo [SETUP] Dang bien dich Tetris...
    call scripts\build.bat
    if %ERRORLEVEL% neq 0 (
        echo [LOI] Khong the bien dich game. Vui long kiem tra lai trinh bien dich C++.
        pause
        exit /b %ERRORLEVEL%
    )
)

echo [SHORTCUT] Dang tao icon Tetris ngoai Desktop...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ws = New-Object -ComObject WScript.Shell; $desktop = [Environment]::GetFolderPath('Desktop'); $lnk = $ws.CreateShortcut((Join-Path $desktop 'Tetris.lnk')); $lnk.TargetPath = (Resolve-Path 'build\tetris.exe').Path; $lnk.WorkingDirectory = (Get-Location).Path; $lnk.IconLocation = (Resolve-Path 'assets\tetris.ico').Path; $lnk.Description = 'Tetris'; $lnk.Save()"

echo [START] Dang mo Tetris...
start "" "build\tetris.exe"
