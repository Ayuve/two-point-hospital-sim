#include "gui_win32.h"
#include "../core/hospital.h"
#include "../core/mll.h"
#include "../core/queue.h"

#include <cstdio>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Dimensi jendela utama
const int WIN_W = 1140;
const int WIN_H = 740;

// ID Kontrol Win32
enum ControlID {
    ID_TAB_PASIEN = 1001,
    ID_TAB_ROOM   = 1002,
    ID_TAB_STATS  = 1003,

    // Tab Pasien (Daftar & Penanganan)
    ID_EDIT_P_ID      = 1101,
    ID_EDIT_P_NAMA    = 1102,
    ID_COMBO_P_SAKIT  = 1103,
    ID_COMBO_P_URG    = 1104,
    ID_BTN_DAFTAR     = 1105,

    ID_EDIT_ACT_ROOM  = 1110,
    ID_EDIT_ACT_PID   = 1111,
    ID_EDIT_ACT_TUJ   = 1112,
    ID_BTN_AUTO_ASGN  = 1113,
    ID_BTN_MANUAL_ASG = 1114,
    ID_BTN_SELESAI    = 1115,
    ID_BTN_PINDAH     = 1116,
    ID_BTN_BATAL_Q    = 1117,

    // Tab Room (Kelola Room)
    ID_EDIT_R_ID      = 1201,
    ID_EDIT_R_NAMA    = 1202,
    ID_EDIT_R_SAKIT   = 1203,
    ID_EDIT_R_KAP     = 1204,
    ID_BTN_ADD_ROOM   = 1205,
    ID_EDIT_R_DEL_ID  = 1206,
    ID_BTN_DEL_ROOM   = 1207,

    // Tab Cari & Statistik
    ID_EDIT_CARI      = 1301,
    ID_BTN_CARI_ID    = 1302,
    ID_BTN_CARI_NAMA  = 1303,
    ID_EDIT_HASIL     = 1304
};

struct HitRoom {
    RECT rc;
    int idRoom;
};

struct HitPatient {
    RECT rc;
    int idPasien;
    int idRoom; // -1 jika di antrean
};

struct AppState {
    Queue antrean;
    ListRoom rooms;
    HospitalStats stats;

    std::string lastMessage;
    bool lastSuccess;
    int activeTab; // 0 = Pasien, 1 = Kelola Room, 2 = Cari & Stats
    int selectedRoomId;
    int selectedPatientId;

    HFONT fontTitle;
    HFONT fontBold;
    HFONT fontNormal;
    HFONT fontSmall;
    HBRUSH brushWhite;
    HBRUSH brushBg;

    std::vector<HitRoom> hitRooms;
    std::vector<HitPatient> hitPatients;

    // Grup handle kontrol per tab untuk show/hide
    std::vector<HWND> tabPasienCtrls;
    std::vector<HWND> tabRoomCtrls;
    std::vector<HWND> tabStatsCtrls;

    // Handle kontrol penting
    HWND hEditPId, hEditPNama, hComboPSakit, hComboPUrg;
    HWND hEditActRoom, hEditActPid, hEditActTuj;
    HWND hEditRId, hEditRNama, hEditRSakit, hEditRKap, hEditRDelId;
    HWND hEditCari, hEditHasil;
    HWND hBtnTabPasien, hBtnTabRoom, hBtnTabStats;
};

AppState gApp;

std::string intToStr(int v) {
    std::ostringstream oss;
    oss << v;
    return oss.str();
}

std::string getCtrlText(HWND h) {
    char buf[512];
    GetWindowTextA(h, buf, sizeof(buf));
    std::string s(buf);
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

bool parseCtrlInt(HWND h, int& outVal) {
    std::string s = getCtrlText(h);
    if (s.empty()) return false;
    char* endPtr = nullptr;
    long val = std::strtol(s.c_str(), &endPtr, 10);
    if (endPtr == s.c_str() || *endPtr != '\0') return false;
    outVal = static_cast<int>(val);
    return true;
}

void drawFilledRoundRect(HDC hdc, RECT rc, int radius, COLORREF fill, COLORREF border) {
    HBRUSH hBr = CreateSolidBrush(fill);
    HPEN hPen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBr = SelectObject(hdc, hBr);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(hBr);
    DeleteObject(hPen);
}

void drawSolidRect(HDC hdc, RECT rc, COLORREF color) {
    HBRUSH hBr = CreateSolidBrush(color);
    FillRect(hdc, &rc, hBr);
    DeleteObject(hBr);
}

void drawTextBox(HDC hdc, const std::string& text, RECT rc, HFONT font, COLORREF color, UINT format) {
    HGDIOBJ oldFont = SelectObject(hdc, font);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    DrawTextA(hdc, text.c_str(), -1, &rc, format);
    SelectObject(hdc, oldFont);
}

void drawProgressBar(HDC hdc, RECT rc, int curr, int maxVal, COLORREF fillClr) {
    drawFilledRoundRect(hdc, rc, 6, RGB(226, 232, 240), RGB(203, 213, 225));
    if (maxVal > 0 && curr > 0) {
        double ratio = static_cast<double>(curr) / static_cast<double>(maxVal);
        if (ratio > 1.0) ratio = 1.0;
        RECT fillRc = rc;
        fillRc.left += 1;
        fillRc.top += 1;
        fillRc.bottom -= 1;
        fillRc.right = fillRc.left + static_cast<int>((rc.right - rc.left - 2) * ratio);
        if (fillRc.right > fillRc.left) {
            drawFilledRoundRect(hdc, fillRc, 5, fillClr, fillClr);
        }
    }
}

void refreshStatsText() {
    if (!gApp.hEditHasil) return;
    int ditangani = hitungPasienDitangani(gApp.rooms);
    int totalKap = hitungTotalKapasitasRoom(gApp.rooms);
    int jmlRoom = hitungJumlahRoom(gApp.rooms);
    double util = (totalKap > 0) ? (100.0 * ditangani / totalKap) : 0.0;

    std::map<std::string, int> dist;
    for (adrPasien p = gApp.antrean.head; p != nullptr; p = p->next) {
        dist[p->info.penyakit]++;
    }
    for (adrRoom r = gApp.rooms.first; r != nullptr; r = r->nextRoom) {
        for (adrPasien p = r->firstPasien; p != nullptr; p = p->next) {
            dist[p->info.penyakit]++;
        }
    }

    std::ostringstream oss;
    oss << "=== STATISTIK OPERASIONAL ===\r\n"
        << "Total Terdaftar : " << gApp.stats.totalTerdaftar
        << " (Darurat: " << gApp.stats.totalDarurat << ")\r\n"
        << "Antrean (Queue) : " << gApp.antrean.jumlahAntrean << "/" << gApp.antrean.maxKapasitas << "\r\n"
        << "Ditangani (MLL) : " << ditangani << "/" << totalKap << " (" << jmlRoom << " room)\r\n"
        << "Treatment Selesai: " << gApp.stats.totalSelesai << "\r\n"
        << "Batal Antre     : " << gApp.stats.totalBatal << "\r\n"
        << "Utilisasi RS    : " << std::fixed << std::setprecision(1) << util << "%\r\n\r\n"
        << "Distribusi Penyakit Aktif:\r\n";

    if (dist.empty()) {
        oss << "- (Belum ada pasien aktif)\r\n";
    } else {
        for (std::map<std::string, int>::const_iterator it = dist.begin(); it != dist.end(); ++it) {
            oss << "- " << it->first << ": " << it->second << " pasien\r\n";
        }
    }

    SetWindowTextA(gApp.hEditHasil, oss.str().c_str());
}

void switchTab(int tabIdx, HWND hwnd) {
    gApp.activeTab = tabIdx;

    for (size_t i = 0; i < gApp.tabPasienCtrls.size(); ++i) {
        ShowWindow(gApp.tabPasienCtrls[i], tabIdx == 0 ? SW_SHOW : SW_HIDE);
    }
    for (size_t i = 0; i < gApp.tabRoomCtrls.size(); ++i) {
        ShowWindow(gApp.tabRoomCtrls[i], tabIdx == 1 ? SW_SHOW : SW_HIDE);
    }
    for (size_t i = 0; i < gApp.tabStatsCtrls.size(); ++i) {
        ShowWindow(gApp.tabStatsCtrls[i], tabIdx == 2 ? SW_SHOW : SW_HIDE);
    }

    if (tabIdx == 2) {
        refreshStatsText();
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

void addLabel(HWND parent, const char* text, int x, int y, int w, int h,
              std::vector<HWND>& bucket, HFONT font) {
    HWND lbl = CreateWindowExA(0, "STATIC", text, WS_CHILD | WS_VISIBLE,
                               x, y, w, h, parent, nullptr, nullptr, nullptr);
    SendMessageA(lbl, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    bucket.push_back(lbl);
}

HWND addEdit(HWND parent, int id, const char* defText, int x, int y, int w, int h,
             std::vector<HWND>& bucket, DWORD extraStyle = 0) {
    HWND ed = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", defText,
                              WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | extraStyle,
                              x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                              nullptr, nullptr);
    SendMessageA(ed, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontNormal), TRUE);
    bucket.push_back(ed);
    return ed;
}

HWND addButton(HWND parent, int id, const char* text, int x, int y, int w, int h,
               std::vector<HWND>& bucket) {
    HWND btn = CreateWindowExA(0, "BUTTON", text,
                               WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                               x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                               nullptr, nullptr);
    SendMessageA(btn, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontBold), TRUE);
    bucket.push_back(btn);
    return btn;
}

void createControls(HWND hwnd) {
    const int px = 815;
    const int pw = 295;

    // Tombol Tab di Panel Kanan
    gApp.hBtnTabPasien = CreateWindowExA(0, "BUTTON", "Pasien", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         px, 76, 94, 30, hwnd, reinterpret_cast<HMENU>(ID_TAB_PASIEN), nullptr, nullptr);
    gApp.hBtnTabRoom = CreateWindowExA(0, "BUTTON", "Kelola Room", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       px + 100, 76, 96, 30, hwnd, reinterpret_cast<HMENU>(ID_TAB_ROOM), nullptr, nullptr);
    gApp.hBtnTabStats = CreateWindowExA(0, "BUTTON", "Cari & Stats", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        px + 202, 76, 93, 30, hwnd, reinterpret_cast<HMENU>(ID_TAB_STATS), nullptr, nullptr);
    SendMessageA(gApp.hBtnTabPasien, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontBold), TRUE);
    SendMessageA(gApp.hBtnTabRoom, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontBold), TRUE);
    SendMessageA(gApp.hBtnTabStats, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontBold), TRUE);

    // ================= TAB 0: PASIEN & PENANGANAN =================
    int y = 122;
    addLabel(hwnd, "DAFTAR PASIEN BARU (QUEUE)", px, y, pw, 18, gApp.tabPasienCtrls, gApp.fontBold);
    y += 22;
    addLabel(hwnd, "ID Pasien:", px, y + 3, 85, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hEditPId = addEdit(hwnd, ID_EDIT_P_ID, "104", px + 90, y, 200, 24, gApp.tabPasienCtrls);
    y += 30;
    addLabel(hwnd, "Nama:", px, y + 3, 85, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hEditPNama = addEdit(hwnd, ID_EDIT_P_NAMA, "", px + 90, y, 200, 24, gApp.tabPasienCtrls);
    y += 30;
    addLabel(hwnd, "Penyakit:", px, y + 3, 85, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hComboPSakit = CreateWindowExA(0, "COMBOBOX", "",
                                        WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL,
                                        px + 90, y, 200, 140, hwnd,
                                        reinterpret_cast<HMENU>(ID_COMBO_P_SAKIT), nullptr, nullptr);
    SendMessageA(gApp.hComboPSakit, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontNormal), TRUE);
    const char* diseases[] = {"Umum", "Jantung", "Light-headedness", "Jest Infection", "Mock Star"};
    for (int i = 0; i < 5; ++i) {
        SendMessageA(gApp.hComboPSakit, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(diseases[i]));
    }
    SendMessageA(gApp.hComboPSakit, CB_SETCURSEL, 0, 0);
    gApp.tabPasienCtrls.push_back(gApp.hComboPSakit);

    y += 30;
    addLabel(hwnd, "Urgensi:", px, y + 3, 85, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hComboPUrg = CreateWindowExA(0, "COMBOBOX", "",
                                      WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                                      px + 90, y, 200, 100, hwnd,
                                      reinterpret_cast<HMENU>(ID_COMBO_P_URG), nullptr, nullptr);
    SendMessageA(gApp.hComboPUrg, WM_SETFONT, reinterpret_cast<WPARAM>(gApp.fontNormal), TRUE);
    SendMessageA(gApp.hComboPUrg, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("1 - Biasa (FIFO)"));
    SendMessageA(gApp.hComboPUrg, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("2 - Darurat (Prioritas)"));
    SendMessageA(gApp.hComboPUrg, CB_SETCURSEL, 0, 0);
    gApp.tabPasienCtrls.push_back(gApp.hComboPUrg);

    y += 34;
    addButton(hwnd, ID_BTN_DAFTAR, "+ Daftarkan Pasien ke Antrean", px, y, pw - 5, 32, gApp.tabPasienCtrls);

    y += 48;
    addLabel(hwnd, "AKSI ROOM & TREATMENT (MLL)", px, y, pw, 18, gApp.tabPasienCtrls, gApp.fontBold);
    y += 20;
    addLabel(hwnd, "(Tips: Klik room/pasien di layar untuk isi otomatis)", px, y, pw, 16, gApp.tabPasienCtrls, gApp.fontSmall);
    y += 22;

    addLabel(hwnd, "ID Room:", px, y + 3, 95, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hEditActRoom = addEdit(hwnd, ID_EDIT_ACT_ROOM, "1", px + 100, y, 190, 24, gApp.tabPasienCtrls);
    y += 30;
    addLabel(hwnd, "ID Pasien:", px, y + 3, 95, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hEditActPid = addEdit(hwnd, ID_EDIT_ACT_PID, "103", px + 100, y, 190, 24, gApp.tabPasienCtrls);
    y += 30;
    addLabel(hwnd, "Room Tujuan:", px, y + 3, 95, 18, gApp.tabPasienCtrls, gApp.fontNormal);
    gApp.hEditActTuj = addEdit(hwnd, ID_EDIT_ACT_TUJ, "", px + 100, y, 190, 24, gApp.tabPasienCtrls);
    y += 34;

    addButton(hwnd, ID_BTN_AUTO_ASGN, "Auto-Assign Pasien Terdepan", px, y, pw - 5, 30, gApp.tabPasienCtrls);
    y += 36;
    addButton(hwnd, ID_BTN_MANUAL_ASG, "Panggil ke ID Room", px, y, 142, 30, gApp.tabPasienCtrls);
    addButton(hwnd, ID_BTN_SELESAI, "Selesai Treatment", px + 148, y, 142, 30, gApp.tabPasienCtrls);
    y += 36;
    addButton(hwnd, ID_BTN_PINDAH, "Pindah Antar Room", px, y, 142, 30, gApp.tabPasienCtrls);
    addButton(hwnd, ID_BTN_BATAL_Q, "Batal Antrean", px + 148, y, 142, 30, gApp.tabPasienCtrls);

    // ================= TAB 1: KELOLA ROOM =================
    y = 122;
    addLabel(hwnd, "TAMBAH ROOM BARU (PARENT)", px, y, pw, 18, gApp.tabRoomCtrls, gApp.fontBold);
    y += 24;
    addLabel(hwnd, "ID Room:", px, y + 3, 95, 18, gApp.tabRoomCtrls, gApp.fontNormal);
    gApp.hEditRId = addEdit(hwnd, ID_EDIT_R_ID, "6", px + 100, y, 190, 24, gApp.tabRoomCtrls);
    y += 32;
    addLabel(hwnd, "Nama Room:", px, y + 3, 95, 18, gApp.tabRoomCtrls, gApp.fontNormal);
    gApp.hEditRNama = addEdit(hwnd, ID_EDIT_R_NAMA, "Ward", px + 100, y, 190, 24, gApp.tabRoomCtrls);
    y += 32;
    addLabel(hwnd, "Penyakit:", px, y + 3, 95, 18, gApp.tabRoomCtrls, gApp.fontNormal);
    gApp.hEditRSakit = addEdit(hwnd, ID_EDIT_R_SAKIT, "Umum", px + 100, y, 190, 24, gApp.tabRoomCtrls);
    y += 32;
    addLabel(hwnd, "Kapasitas:", px, y + 3, 95, 18, gApp.tabRoomCtrls, gApp.fontNormal);
    gApp.hEditRKap = addEdit(hwnd, ID_EDIT_R_KAP, "3", px + 100, y, 190, 24, gApp.tabRoomCtrls);
    y += 36;
    addButton(hwnd, ID_BTN_ADD_ROOM, "+ Tambah Room Baru", px, y, pw - 5, 32, gApp.tabRoomCtrls);

    y += 54;
    addLabel(hwnd, "HAPUS ROOM (HARUS KOSONG)", px, y, pw, 18, gApp.tabRoomCtrls, gApp.fontBold);
    y += 24;
    addLabel(hwnd, "ID Room:", px, y + 3, 95, 18, gApp.tabRoomCtrls, gApp.fontNormal);
    gApp.hEditRDelId = addEdit(hwnd, ID_EDIT_R_DEL_ID, "", px + 100, y, 190, 24, gApp.tabRoomCtrls);
    y += 34;
    addButton(hwnd, ID_BTN_DEL_ROOM, "- Hapus Room", px, y, pw - 5, 32, gApp.tabRoomCtrls);

    // ================= TAB 2: CARI & STATISTIK =================
    y = 122;
    addLabel(hwnd, "CARI PASIEN (QUEUE & ROOM)", px, y, pw, 18, gApp.tabStatsCtrls, gApp.fontBold);
    y += 24;
    gApp.hEditCari = addEdit(hwnd, ID_EDIT_CARI, "", px, y, pw - 5, 26, gApp.tabStatsCtrls);
    y += 32;
    addButton(hwnd, ID_BTN_CARI_ID, "Cari by ID", px, y, 142, 30, gApp.tabStatsCtrls);
    addButton(hwnd, ID_BTN_CARI_NAMA, "Cari by Nama", px + 148, y, 142, 30, gApp.tabStatsCtrls);
    y += 44;
    addLabel(hwnd, "HASIL PENCARIAN & STATISTIK:", px, y, pw, 18, gApp.tabStatsCtrls, gApp.fontBold);
    y += 22;
    gApp.hEditHasil = addEdit(hwnd, ID_EDIT_HASIL, "", px, y, pw - 5, 390, gApp.tabStatsCtrls,
                              ES_MULTILINE | ES_READONLY | WS_VSCROLL);

    switchTab(0, hwnd);
}

void paintCanvas(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    RECT clientRc;
    GetClientRect(hwnd, &clientRc);
    int w = clientRc.right - clientRc.left;
    int h = clientRc.bottom - clientRc.top;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

    gApp.hitRooms.clear();
    gApp.hitPatients.clear();

    // Background utama
    drawSolidRect(memDC, clientRc, RGB(241, 245, 249));

    // ================= HEADER BAR =================
    RECT hdrRc = {0, 0, w, 62};
    drawSolidRect(memDC, hdrRc, RGB(15, 118, 110));

    RECT titleRc = {18, 8, 560, 34};
    drawTextBox(memDC, "TPH-SIM :: TWO POINT HOSPITAL SIMULATOR", titleRc, gApp.fontTitle,
                RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT subRc = {18, 34, 560, 54};
    drawTextBox(memDC, "Replikasi Patient Queue (Priority FIFO) & Room Treatment (Multi Linked List)",
                subRc, gApp.fontSmall, RGB(204, 251, 241), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Live KPI pills di kanan header
    int ditangani = hitungPasienDitangani(gApp.rooms);
    int totalKap = hitungTotalKapasitasRoom(gApp.rooms);
    double util = (totalKap > 0) ? (100.0 * ditangani / totalKap) : 0.0;
    std::ostringstream utilOss;
    utilOss << std::fixed << std::setprecision(0) << util << "%";

    struct KpiItem { std::string label; std::string val; };
    KpiItem kpis[4] = {
        {"ANTREAN", intToStr(gApp.antrean.jumlahAntrean) + "/" + intToStr(gApp.antrean.maxKapasitas)},
        {"DITANGANI", intToStr(ditangani) + "/" + intToStr(totalKap)},
        {"SELESAI", intToStr(gApp.stats.totalSelesai)},
        {"UTILISASI", utilOss.str()}
    };
    for (int i = 0; i < 4; ++i) {
        int kx = 610 + i * 126;
        RECT kpiRc = {kx, 10, kx + 118, 52};
        drawFilledRoundRect(memDC, kpiRc, 8, RGB(17, 94, 89), RGB(45, 212, 191));
        RECT kl = {kx + 6, 13, kx + 112, 29};
        RECT kv = {kx + 6, 29, kx + 112, 49};
        drawTextBox(memDC, kpis[i].label, kl, gApp.fontSmall, RGB(153, 246, 228), DT_CENTER | DT_SINGLELINE);
        drawTextBox(memDC, kpis[i].val, kv, gApp.fontBold, RGB(255, 255, 255), DT_CENTER | DT_SINGLELINE);
    }

    // ================= PANEL KIRI: RECEPTION QUEUE =================
    RECT qPanel = {14, 72, 326, 650};
    drawFilledRoundRect(memDC, qPanel, 10, RGB(255, 255, 255), RGB(203, 213, 225));

    RECT qTitle = {26, 82, 314, 104};
    drawTextBox(memDC, "RECEPTION QUEUE (Linked List)", qTitle, gApp.fontBold,
                RGB(15, 23, 42), DT_LEFT | DT_SINGLELINE);

    RECT qBar = {26, 106, 314, 118};
    COLORREF qBarClr = (gApp.antrean.jumlahAntrean >= gApp.antrean.maxKapasitas)
                           ? RGB(220, 38, 38)
                           : RGB(14, 165, 233);
    drawProgressBar(memDC, qBar, gApp.antrean.jumlahAntrean, gApp.antrean.maxKapasitas, qBarClr);

    if (isEmpty(gApp.antrean)) {
        RECT emptyRc = {26, 150, 314, 210};
        drawTextBox(memDC, "Antrean kosong.\nGunakan form di kanan untuk mendaftarkan pasien baru.",
                    emptyRc, gApp.fontNormal, RGB(100, 116, 139), DT_CENTER | DT_WORDBREAK);
    } else {
        adrPasien curr = gApp.antrean.head;
        int idx = 0;
        int cy = 132;
        const int maxVisible = 7;
        while (curr != nullptr && idx < maxVisible) {
            bool urgent = (curr->info.urgensi == 2);
            bool selected = (curr->info.idPasien == gApp.selectedPatientId);

            RECT card = {26, cy, 314, cy + 58};
            COLORREF cardBg = selected ? RGB(240, 253, 250) : RGB(248, 250, 252);
            COLORREF cardBrd = selected ? RGB(15, 118, 110) : (urgent ? RGB(252, 165, 165) : RGB(203, 213, 225));
            drawFilledRoundRect(memDC, card, 8, cardBg, cardBrd);

            HitPatient hp = {card, curr->info.idPasien, -1};
            gApp.hitPatients.push_back(hp);

            // Badge Urgensi
            RECT badge = {34, cy + 8, 98, cy + 26};
            drawFilledRoundRect(memDC, badge, 6,
                                urgent ? RGB(220, 38, 38) : RGB(37, 99, 235),
                                urgent ? RGB(220, 38, 38) : RGB(37, 99, 235));
            drawTextBox(memDC, urgent ? "DARURAT" : "BIASA", badge, gApp.fontSmall,
                        RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // Nama & ID
            RECT nameRc = {106, cy + 7, 306, cy + 27};
            std::string title = "[" + intToStr(curr->info.idPasien) + "] " + curr->info.namaPasien;
            drawTextBox(memDC, title, nameRc, gApp.fontBold, RGB(15, 23, 42),
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            // Penyakit + Status Head
            RECT infoRc = {34, cy + 31, 306, cy + 51};
            std::string sub = "Penyakit: " + curr->info.penyakit + (idx == 0 ? "  [HEAD]" : "");
            drawTextBox(memDC, sub, infoRc, gApp.fontSmall,
                        idx == 0 ? RGB(15, 118, 110) : RGB(71, 85, 105),
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            if (curr->next != nullptr && idx + 1 < maxVisible) {
                RECT arrRc = {150, cy + 57, 190, cy + 71};
                drawTextBox(memDC, "v", arrRc, gApp.fontSmall, RGB(148, 163, 184), DT_CENTER | DT_SINGLELINE);
            }

            cy += 72;
            curr = curr->next;
            idx++;
        }
        if (curr != nullptr) {
            RECT moreRc = {26, cy, 314, cy + 22};
            drawTextBox(memDC, "+ " + intToStr(gApp.antrean.jumlahAntrean - maxVisible) + " pasien lagi di antrean...",
                        moreRc, gApp.fontSmall, RGB(100, 116, 139), DT_CENTER | DT_SINGLELINE);
        }
    }

    // ================= PANEL TENGAH: TREATMENT ROOMS (MLL) =================
    RECT mPanel = {338, 72, 792, 650};
    drawFilledRoundRect(memDC, mPanel, 10, RGB(255, 255, 255), RGB(203, 213, 225));

    RECT mTitle = {352, 82, 780, 104};
    drawTextBox(memDC, "TREATMENT ROOMS (Multi Linked List: Parent -> Child)", mTitle,
                gApp.fontBold, RGB(15, 23, 42), DT_LEFT | DT_SINGLELINE);

    if (gApp.rooms.first == nullptr) {
        RECT emptyRoomRc = {352, 160, 780, 220};
        drawTextBox(memDC, "Belum ada room. Tambahkan room lewat tab 'Kelola Room'.",
                    emptyRoomRc, gApp.fontNormal, RGB(100, 116, 139), DT_CENTER | DT_WORDBREAK);
    } else {
        adrRoom r = gApp.rooms.first;
        int rIdx = 0;
        const int cardW = 208;
        const int cardH = 164;
        while (r != nullptr && rIdx < 6) {
            int col = rIdx % 2;
            int row = rIdx / 2;
            int rx = 352 + col * (cardW + 12);
            int ry = 114 + row * (cardH + 12);

            bool full = (r->info.jumlahPasien >= r->info.kapasitas);
            bool rSelected = (r->info.idRoom == gApp.selectedRoomId);

            RECT rCard = {rx, ry, rx + cardW, ry + cardH};
            drawFilledRoundRect(memDC, rCard, 10,
                                rSelected ? RGB(240, 249, 255) : RGB(248, 250, 252),
                                rSelected ? RGB(2, 132, 199) : RGB(203, 213, 225));

            HitRoom hr = {rCard, r->info.idRoom};
            gApp.hitRooms.push_back(hr);

            // Top strip room
            RECT strip = {rx, ry, rx + cardW, ry + 28};
            COLORREF stripClr = full ? RGB(217, 119, 6) : RGB(2, 132, 199);
            drawFilledRoundRect(memDC, strip, 8, stripClr, stripClr);
            RECT stripText = {rx + 8, ry + 4, rx + cardW - 8, ry + 24};
            drawTextBox(memDC, "[" + intToStr(r->info.idRoom) + "] " + r->info.namaRoom,
                        stripText, gApp.fontBold, RGB(255, 255, 255),
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            // Spesialis & kapasitas
            RECT specRc = {rx + 10, ry + 34, rx + cardW - 10, ry + 52};
            drawTextBox(memDC, "Penyakit: " + r->info.jenisPenyakit, specRc, gApp.fontSmall,
                        RGB(51, 65, 85), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

            RECT rBar = {rx + 10, ry + 55, rx + cardW - 55, ry + 66};
            drawProgressBar(memDC, rBar, r->info.jumlahPasien, r->info.kapasitas,
                            full ? RGB(217, 119, 6) : RGB(16, 185, 129));

            RECT capText = {rx + cardW - 50, ry + 52, rx + cardW - 8, ry + 68};
            drawTextBox(memDC, intToStr(r->info.jumlahPasien) + "/" + intToStr(r->info.kapasitas),
                        capText, gApp.fontSmall, RGB(15, 23, 42), DT_RIGHT | DT_SINGLELINE);

            // Child Pasien di dalam Room
            adrPasien child = r->firstPasien;
            int py = ry + 76;
            if (child == nullptr) {
                RECT emptyChild = {rx + 10, py + 12, rx + cardW - 10, py + 48};
                drawTextBox(memDC, "(Room Kosong)", emptyChild, gApp.fontSmall,
                            RGB(148, 163, 184), DT_CENTER | DT_SINGLELINE);
            } else {
                int cCount = 0;
                while (child != nullptr && cCount < 3) {
                    bool urgent = (child->info.urgensi == 2);
                    bool pSelected = (child->info.idPasien == gApp.selectedPatientId);

                    RECT cBox = {rx + 10, py, rx + cardW - 10, py + 24};
                    drawFilledRoundRect(memDC, cBox, 6,
                                        pSelected ? RGB(220, 252, 231) : RGB(255, 255, 255),
                                        urgent ? RGB(248, 113, 113) : RGB(147, 197, 253));

                    HitPatient hp = {cBox, child->info.idPasien, r->info.idRoom};
                    gApp.hitPatients.push_back(hp);

                    RECT cText = {rx + 16, py + 3, rx + cardW - 16, py + 21};
                    std::string pLabel = "[" + intToStr(child->info.idPasien) + "] " + child->info.namaPasien;
                    drawTextBox(memDC, pLabel, cText, gApp.fontSmall,
                                urgent ? RGB(185, 28, 28) : RGB(30, 58, 138),
                                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                    py += 28;
                    child = child->next;
                    cCount++;
                }
                if (child != nullptr) {
                    RECT moreC = {rx + 10, py, rx + cardW - 10, py + 16};
                    drawTextBox(memDC, "+ pasien lainnya...", moreC, gApp.fontSmall,
                                RGB(100, 116, 139), DT_CENTER | DT_SINGLELINE);
                }
            }

            r = r->nextRoom;
            rIdx++;
        }
    }

    // ================= PANEL KANAN: LATAR BELAKANG KONTROL =================
    RECT cPanel = {804, 72, w - 14, 650};
    drawFilledRoundRect(memDC, cPanel, 10, RGB(255, 255, 255), RGB(203, 213, 225));

    // Garis pemisah di bawah tab
    RECT tabLine = {814, 112, w - 24, 114};
    drawSolidRect(memDC, tabLine, RGB(226, 232, 240));

    // ================= STATUS BAR BAWAH =================
    RECT stRc = {14, 660, w - 14, 694};
    COLORREF stBg = gApp.lastSuccess ? RGB(236, 253, 245) : RGB(254, 242, 242);
    COLORREF stBrd = gApp.lastSuccess ? RGB(16, 185, 129) : RGB(239, 68, 68);
    COLORREF stTxt = gApp.lastSuccess ? RGB(6, 95, 70) : RGB(153, 27, 27);
    drawFilledRoundRect(memDC, stRc, 8, stBg, stBrd);

    RECT stInner = {26, 666, w - 26, 688};
    std::string prefix = gApp.lastSuccess ? "[OK] " : "[!] ";
    drawTextBox(memDC, prefix + gApp.lastMessage, stInner, gApp.fontBold, stTxt,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // Salin ke layar
    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);

    EndPaint(hwnd, &ps);
}

void handleCommand(HWND hwnd, int id) {
    bool ok = false;
    std::string msg;

    switch (id) {
        case ID_TAB_PASIEN:
            switchTab(0, hwnd);
            return;
        case ID_TAB_ROOM:
            switchTab(1, hwnd);
            return;
        case ID_TAB_STATS:
            switchTab(2, hwnd);
            return;

        case ID_BTN_DAFTAR: {
            int pid = 0;
            if (!parseCtrlInt(gApp.hEditPId, pid)) {
                msg = "ID Pasien harus berupa angka.";
                break;
            }
            Pasien P;
            P.idPasien = pid;
            P.namaPasien = getCtrlText(gApp.hEditPNama);
            P.penyakit = getCtrlText(gApp.hComboPSakit);
            int urgSel = static_cast<int>(SendMessageA(gApp.hComboPUrg, CB_GETCURSEL, 0, 0));
            P.urgensi = (urgSel == 1) ? 2 : 1;
            P.statusPasien = "menunggu";

            ok = daftarkanPasien(gApp.antrean, gApp.rooms, P, gApp.stats, msg);
            if (ok) {
                SetWindowTextA(gApp.hEditPId, intToStr(pid + 1).c_str());
                SetWindowTextA(gApp.hEditPNama, "");
            }
            break;
        }

        case ID_BTN_AUTO_ASGN:
            ok = autoAssignPasienKeRoom(gApp.antrean, gApp.rooms, msg);
            break;

        case ID_BTN_MANUAL_ASG: {
            int idRoom = 0;
            if (!parseCtrlInt(gApp.hEditActRoom, idRoom)) {
                msg = "Masukkan ID Room yang valid (angka).";
                break;
            }
            ok = assignPasienKeRoom(gApp.antrean, gApp.rooms, idRoom, msg);
            break;
        }

        case ID_BTN_SELESAI: {
            int idRoom = 0, idPid = 0;
            if (!parseCtrlInt(gApp.hEditActRoom, idRoom) || !parseCtrlInt(gApp.hEditActPid, idPid)) {
                msg = "Isi ID Room dan ID Pasien yang valid (angka).";
                break;
            }
            ok = selesaikanTreatment(gApp.rooms, idRoom, idPid, gApp.stats, msg);
            break;
        }

        case ID_BTN_PINDAH: {
            int idRoom = 0, idPid = 0, idTuj = 0;
            if (!parseCtrlInt(gApp.hEditActRoom, idRoom) ||
                !parseCtrlInt(gApp.hEditActPid, idPid) ||
                !parseCtrlInt(gApp.hEditActTuj, idTuj)) {
                msg = "Isi ID Room asal, ID Pasien, dan Room Tujuan dengan angka valid.";
                break;
            }
            ok = pindahPasien(gApp.rooms, idPid, idRoom, idTuj, msg);
            break;
        }

        case ID_BTN_BATAL_Q: {
            int idPid = 0;
            if (!parseCtrlInt(gApp.hEditActPid, idPid)) {
                msg = "Isi ID Pasien yang akan dihapus dari antrean.";
                break;
            }
            ok = batalkanAntrean(gApp.antrean, idPid, gApp.stats, msg);
            break;
        }

        case ID_BTN_ADD_ROOM: {
            int rId = 0, rKap = 0;
            if (!parseCtrlInt(gApp.hEditRId, rId) || !parseCtrlInt(gApp.hEditRKap, rKap)) {
                msg = "ID Room dan Kapasitas harus berupa angka.";
                break;
            }
            Room R;
            R.idRoom = rId;
            R.namaRoom = getCtrlText(gApp.hEditRNama);
            R.jenisPenyakit = getCtrlText(gApp.hEditRSakit);
            R.kapasitas = rKap;
            R.jumlahPasien = 0;

            if (R.namaRoom.empty() || R.jenisPenyakit.empty()) {
                msg = "Nama Room dan jenis penyakit tidak boleh kosong.";
                break;
            }
            ok = tambahRoom(gApp.rooms, R);
            if (ok) {
                msg = "Room " + R.namaRoom + " berhasil ditambahkan.";
                SetWindowTextA(gApp.hEditRId, intToStr(rId + 1).c_str());
            } else {
                msg = "Gagal menambah room (ID duplikat atau kapasitas <= 0).";
            }
            break;
        }

        case ID_BTN_DEL_ROOM: {
            int rId = 0;
            if (!parseCtrlInt(gApp.hEditRDelId, rId)) {
                msg = "Masukkan ID Room yang ingin dihapus.";
                break;
            }
            ok = hapusRoom(gApp.rooms, rId, msg);
            break;
        }

        case ID_BTN_CARI_ID: {
            int id = 0;
            if (!parseCtrlInt(gApp.hEditCari, id)) {
                msg = "Masukkan ID Pasien berupa angka untuk mencari.";
                break;
            }
            adrPasien qP = cariPasienAntrean(gApp.antrean, id);
            adrRoom rLoc = nullptr;
            adrPasien rP = cariPasienRoom(gApp.rooms, id, rLoc);

            std::ostringstream oss;
            if (qP != nullptr) {
                ok = true;
                msg = "Pasien ditemukan di Antrean Reception.";
                oss << "=== HASIL PENCARIAN (ANTREAN) ===\r\n"
                    << "ID       : " << qP->info.idPasien << "\r\n"
                    << "Nama     : " << qP->info.namaPasien << "\r\n"
                    << "Penyakit : " << qP->info.penyakit << "\r\n"
                    << "Urgensi  : " << (qP->info.urgensi == 2 ? "Darurat" : "Biasa") << "\r\n"
                    << "Status   : " << qP->info.statusPasien << "\r\n";
            } else if (rP != nullptr && rLoc != nullptr) {
                ok = true;
                msg = "Pasien ditemukan sedang ditangani di Room.";
                oss << "=== HASIL PENCARIAN (ROOM) ===\r\n"
                    << "Room     : [" << rLoc->info.idRoom << "] " << rLoc->info.namaRoom << "\r\n"
                    << "ID       : " << rP->info.idPasien << "\r\n"
                    << "Nama     : " << rP->info.namaPasien << "\r\n"
                    << "Penyakit : " << rP->info.penyakit << "\r\n"
                    << "Urgensi  : " << (rP->info.urgensi == 2 ? "Darurat" : "Biasa") << "\r\n"
                    << "Status   : " << rP->info.statusPasien << "\r\n";
            } else {
                ok = false;
                msg = "Pasien dengan ID " + intToStr(id) + " tidak ditemukan.";
                oss << "Pasien tidak ditemukan di antrean maupun di dalam room.\r\n";
            }
            SetWindowTextA(gApp.hEditHasil, oss.str().c_str());
            break;
        }

        case ID_BTN_CARI_NAMA: {
            std::string nama = getCtrlText(gApp.hEditCari);
            if (nama.empty()) {
                msg = "Masukkan nama pasien yang ingin dicari.";
                break;
            }
            adrPasien qP = cariPasienAntreanByNama(gApp.antrean, nama);
            adrRoom rLoc = nullptr;
            adrPasien rP = cariPasienRoomByNama(gApp.rooms, nama, rLoc);

            std::ostringstream oss;
            if (qP != nullptr) {
                ok = true;
                msg = "Pasien ditemukan di Antrean Reception.";
                oss << "=== HASIL PENCARIAN (ANTREAN) ===\r\n"
                    << "ID       : " << qP->info.idPasien << "\r\n"
                    << "Nama     : " << qP->info.namaPasien << "\r\n"
                    << "Penyakit : " << qP->info.penyakit << "\r\n"
                    << "Urgensi  : " << (qP->info.urgensi == 2 ? "Darurat" : "Biasa") << "\r\n"
                    << "Status   : " << qP->info.statusPasien << "\r\n";
            } else if (rP != nullptr && rLoc != nullptr) {
                ok = true;
                msg = "Pasien ditemukan sedang ditangani di Room.";
                oss << "=== HASIL PENCARIAN (ROOM) ===\r\n"
                    << "Room     : [" << rLoc->info.idRoom << "] " << rLoc->info.namaRoom << "\r\n"
                    << "ID       : " << rP->info.idPasien << "\r\n"
                    << "Nama     : " << rP->info.namaPasien << "\r\n"
                    << "Penyakit : " << rP->info.penyakit << "\r\n"
                    << "Urgensi  : " << (rP->info.urgensi == 2 ? "Darurat" : "Biasa") << "\r\n"
                    << "Status   : " << rP->info.statusPasien << "\r\n";
            } else {
                ok = false;
                msg = "Pasien \"" + nama + "\" tidak ditemukan.";
                oss << "Pasien tidak ditemukan di antrean maupun di dalam room.\r\n";
            }
            SetWindowTextA(gApp.hEditHasil, oss.str().c_str());
            break;
        }

        default:
            return;
    }

    gApp.lastSuccess = ok;
    gApp.lastMessage = msg;
    if (gApp.activeTab == 2 && id != ID_BTN_CARI_ID && id != ID_BTN_CARI_NAMA) {
        refreshStatsText();
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

void handleCanvasClick(HWND hwnd, int x, int y) {
    POINT pt = {x, y};

    // Cek klik pasien terlebih dahulu (chip pasien berada di dalam room atau antrean)
    for (size_t i = 0; i < gApp.hitPatients.size(); ++i) {
        if (PtInRect(&gApp.hitPatients[i].rc, pt)) {
            gApp.selectedPatientId = gApp.hitPatients[i].idPasien;
            SetWindowTextA(gApp.hEditActPid, intToStr(gApp.selectedPatientId).c_str());
            if (gApp.hitPatients[i].idRoom != -1) {
                gApp.selectedRoomId = gApp.hitPatients[i].idRoom;
                SetWindowTextA(gApp.hEditActRoom, intToStr(gApp.selectedRoomId).c_str());
            }
            gApp.lastSuccess = true;
            gApp.lastMessage = "Pasien ID " + intToStr(gApp.selectedPatientId) + " dipilih ke form aksi.";
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
    }

    // Cek klik kartu room
    for (size_t i = 0; i < gApp.hitRooms.size(); ++i) {
        if (PtInRect(&gApp.hitRooms[i].rc, pt)) {
            gApp.selectedRoomId = gApp.hitRooms[i].idRoom;
            SetWindowTextA(gApp.hEditActRoom, intToStr(gApp.selectedRoomId).c_str());
            SetWindowTextA(gApp.hEditRDelId, intToStr(gApp.selectedRoomId).c_str());
            gApp.lastSuccess = true;
            gApp.lastMessage = "Room ID " + intToStr(gApp.selectedRoomId) + " dipilih ke form aksi.";
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            gApp.fontTitle = CreateFontA(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            gApp.fontBold = CreateFontA(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            gApp.fontNormal = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            gApp.fontSmall = CreateFontA(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            gApp.brushWhite = CreateSolidBrush(RGB(255, 255, 255));
            gApp.brushBg = CreateSolidBrush(RGB(241, 245, 249));
            createControls(hwnd);
            return 0;

        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = reinterpret_cast<HDC>(wParam);
            SetBkColor(hdcStatic, RGB(255, 255, 255));
            SetTextColor(hdcStatic, RGB(30, 41, 59));
            return reinterpret_cast<LRESULT>(gApp.brushWhite);
        }

        case WM_COMMAND:
            if (HIWORD(wParam) == BN_CLICKED) {
                handleCommand(hwnd, LOWORD(wParam));
            }
            return 0;

        case WM_LBUTTONDOWN:
            handleCanvasClick(hwnd, LOWORD(lParam), HIWORD(lParam));
            return 0;

        case WM_ERASEBKGND:
            return 1; // Ditangani oleh double-buffering di WM_PAINT

        case WM_PAINT:
            paintCanvas(hwnd);
            return 0;

        case WM_DESTROY:
            DeleteObject(gApp.fontTitle);
            DeleteObject(gApp.fontBold);
            DeleteObject(gApp.fontNormal);
            DeleteObject(gApp.fontSmall);
            DeleteObject(gApp.brushWhite);
            DeleteObject(gApp.brushBg);
            destroyQueue(gApp.antrean);
            destroyListRoom(gApp.rooms);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int runHospitalGUI(HINSTANCE hInstance, int nCmdShow) {
    initHospital(gApp.antrean, gApp.rooms, gApp.stats, true);
    gApp.lastMessage = "TPH-Sim GUI siap! Klik kartu Room/Pasien atau gunakan form aksi di kanan.";
    gApp.lastSuccess = true;
    gApp.activeTab = 0;
    gApp.selectedRoomId = 1;
    gApp.selectedPatientId = 103;

    const char* clsName = "TPHSimWindowClass";
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = clsName;

    if (!RegisterClassExA(&wc)) {
        return 1;
    }

    RECT wr = {0, 0, WIN_W, WIN_H};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    AdjustWindowRect(&wr, style, FALSE);

    HWND hwnd = CreateWindowExA(
        0, clsName, "TPH-Sim :: Two Point Hospital Simulator (Queue & Multi Linked List)",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
