#include "ui/gui_win32.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/, int nCmdShow) {
    return runHospitalGUI(hInstance, nCmdShow);
}
