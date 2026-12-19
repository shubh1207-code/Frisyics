@echo off
:: Build Physics Playground (MinGW GCC)
setlocal
set SRC=physics_app.c
set OUT=physics_app.exe
if not exist %SRC% (
    echo ERROR: %SRC% not found
    pause
    exit /b 1
)
echo Compiling %SRC% ...
gcc -std=c99 -Wall -O2 %SRC% -lm -o %OUT
if errorlevel 1 (
    echo.
    echo Build FAILED
    pause
    exit /b 1
)
echo.
echo Build OK -> %OUT
echo Run it with: %OUT%
pause
