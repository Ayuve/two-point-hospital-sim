#ifndef DASHBOARD_UI_H
#define DASHBOARD_UI_H

#include "../core/types.h"
#include <string>

// Setup terminal (UTF-8 & warna ANSI di Windows)
void initConsoleUI();
void clearScreen();

// Render dashboard utama & sub-halaman
void renderDashboard(const Queue& Q, const ListRoom& L, const HospitalStats& stats,
                     const std::string& lastMessage, bool lastSuccess);
void renderMenu();

// Handler interaksi menu
void handleMenuDaftarkanPasien(Queue& Q, const ListRoom& L, HospitalStats& stats,
                               std::string& msg, bool& ok);
void handleMenuLihatAntrean(const Queue& Q);
void handleMenuPanggilPasien(Queue& Q, ListRoom& L, std::string& msg, bool& ok);
void handleMenuLihatRoom(const ListRoom& L);
void handleMenuCariPasien(const Queue& Q, const ListRoom& L);
void handleMenuPindahPasien(ListRoom& L, std::string& msg, bool& ok);
void handleMenuHapusAntrean(Queue& Q, HospitalStats& stats, std::string& msg, bool& ok);
void handleMenuSelesaikanTreatment(ListRoom& L, HospitalStats& stats, std::string& msg, bool& ok);
void handleMenuKelolaRoom(ListRoom& L, std::string& msg, bool& ok);
void handleMenuStatistik(const Queue& Q, const ListRoom& L, const HospitalStats& stats);

// Utilitas input aman
int readInt(const std::string& prompt);
std::string readLine(const std::string& prompt);
void pauseScreen();

#endif // DASHBOARD_UI_H
