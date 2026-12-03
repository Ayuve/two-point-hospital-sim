@echo off
echo ============================================
echo   Compiling TPH-Sim Desktop GUI (Win32)
echo ============================================

g++ -std=c++11 -Wall -Wextra -Icore -Iui gui_main.cpp core\queue.cpp core\mll.cpp core\hospital.cpp ui\gui_win32.cpp -o tph_sim_gui.exe -lgdi32 -luser32 -mwindows

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Kompilasi GUI gagal. Pastikan g++ (MinGW) sudah terpasang di PATH.
    pause
    exit /b 1
)

echo [OK] Kompilasi GUI berhasil! Membuka tph_sim_gui.exe...
start "" tph_sim_gui.exe
