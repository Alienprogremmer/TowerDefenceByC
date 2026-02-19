@echo off
REM Build script for Slime TD using raylib + w64devkit

REM Prioritise w64devkit toolchain over any other MinGW in PATH
set PATH=C:\raylib\w64devkit\bin;%PATH%
set RAYLIB_INCLUDE=C:\raylib\raylib\src
set RAYLIB_LIB=C:\raylib\raylib\src

echo Compiling main.c ...
gcc main.c -o game.exe -I"%RAYLIB_INCLUDE%" -L"%RAYLIB_LIB%" -lraylib -lopengl32 -lgdi32 -lwinmm -lm -lpthread

if %ERRORLEVEL% EQU 0 (
    echo Build successful! Run game.exe to play.
) else (
    echo Build FAILED.
)
pause
