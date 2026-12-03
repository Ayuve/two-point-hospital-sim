@echo off
echo ============================================
echo   Compiling TPH-Sim (Two Point Hospital)
echo ============================================

g++ -std=c++11 -Wall -Wextra -Icore -Iui main.cpp core\queue.cpp core\mll.cpp core\hospital.cpp ui\dashboard_ui.cpp -o tph_sim.exe

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Kompilasi gagal. Pastikan g++ (MinGW) sudah terpasang di PATH.
    pause
    exit /b 1
)

echo [OK] Kompilasi berhasil! Menjalankan tph_sim.exe...
echo.
tph_sim.exe
