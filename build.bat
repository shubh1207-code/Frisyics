@echo off
:: Build Frisyics - icon resource + terminal + GUI versions
setlocal

echo ====================================
echo   Building Frisyics (physics app)
echo ====================================
echo.

echo [1/3] Compiling app icon resource: Frisyics.rc
windres Frisyics.rc -O coff -o Frisyics_res.o
if errorlevel 1 (
    echo.
    echo Build FAILED: app icon resource - is windres installed?
    pause
    exit /b 1
)
echo   OK: Frisyics_res.o

echo.
echo [2/3] Building terminal version: Frisyics_terminal.c
gcc -std=c99 -Wall -O2 Frisyics_terminal.c Frisyics_res.o -lm -o Frisyics_terminal.exe
if errorlevel 1 (
    echo.
    echo Build FAILED: Frisyics_terminal.exe
    pause
    exit /b 1
)
echo   OK: Frisyics_terminal.exe

echo.
echo [3/3] Building GUI version: Frisyics_gui.c
gcc -std=c99 -Wall -O2 -mwindows Frisyics_gui.c Frisyics_res.o -lm -lgdi32 -luser32 -lcomdlg32 -lcomctl32 -lole32 -o Frisyics_gui.exe
if errorlevel 1 (
    echo.
    echo Build FAILED: Frisyics_gui.exe
    pause
    exit /b 1
)
echo   OK: Frisyics_gui.exe

if exist Frisyics_res.o del Frisyics_res.o >nul 2>nul

if not exist exports mkdir exports

echo.
echo ====================================
echo   Build complete!
echo   Run:  Frisyics_terminal.exe   (console)
echo   Run:  Frisyics_gui.exe        (window)
echo ====================================
pause
