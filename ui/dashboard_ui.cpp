#include "dashboard_ui.h"
#include "../core/hospital.h"
#include "../core/mll.h"
#include "../core/queue.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

namespace {
bool gUseColor = false;

const char* cReset()  { return gUseColor ? "\033[0m" : ""; }
const char* cBold()   { return gUseColor ? "\033[1m" : ""; }
const char* cDim()    { return gUseColor ? "\033[2m" : ""; }
const char* cRed()    { return gUseColor ? "\033[91m" : ""; }
const char* cGreen()  { return gUseColor ? "\033[92m" : ""; }
const char* cYellow() { return gUseColor ? "\033[93m" : ""; }
const char* cBlue()   { return gUseColor ? "\033[94m" : ""; }
const char* cCyan()   { return gUseColor ? "\033[96m" : ""; }
const char* cWhite()  { return gUseColor ? "\033[97m" : ""; }

std::string makeBar(int current, int maxVal, int width = 12) {
    if (maxVal <= 0) {
        return "[------------]";
    }
    int filled = (current * width) / maxVal;
    if (filled > width) filled = width;
    if (filled < 0) filled = 0;

    std::string bar = "[";
    for (int i = 0; i < width; ++i) {
        bar += (i < filled) ? "#" : ".";
    }
    bar += "]";
    return bar;
}

std::string trimCopy(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}
} // namespace

void initConsoleUI() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            if (SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                gUseColor = true;
            }
        }
    }
#else
    gUseColor = true;
#endif
}

void clearScreen() {
    if (gUseColor) {
        std::cout << "\033[2J\033[H";
    } else {
#ifdef _WIN32
        std::system("cls");
#else
        std::system("clear");
#endif
    }
}

int readInt(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << cYellow() << "  [!] Input harus berupa angka. Coba lagi.\n" << cReset();
    }
}

std::string readLine(const std::string& prompt) {
    std::string line;
    std::cout << prompt;
    std::getline(std::cin, line);
    return trimCopy(line);
}

void pauseScreen() {
    std::cout << "\n" << cDim() << "Tekan ENTER untuk kembali ke dashboard..." << cReset();
    std::string dummy;
    std::getline(std::cin, dummy);
}

void renderDashboard(const Queue& Q, const ListRoom& L, const HospitalStats& stats,
                     const std::string& lastMessage, bool lastSuccess) {
    clearScreen();

    int ditangani = hitungPasienDitangani(L);
    int totalKapasitas = hitungTotalKapasitasRoom(L);
    double utilisasi = (totalKapasitas > 0) ? (100.0 * ditangani / totalKapasitas) : 0.0;

    // Header
    std::cout << cCyan() << cBold()
              << "+==============================================================================+\n"
              << "|              TPH-SIM :: TWO POINT HOSPITAL MANAGEMENT SIMULATOR              |\n"
              << "|            Struktur Data: Priority Queue (FIFO) & Multi Linked List          |\n"
              << "+==============================================================================+\n"
              << cReset();

    // KPI Bar
    std::cout << "  " << cWhite() << "Antrean: " << cCyan() << Q.jumlahAntrean << "/" << Q.maxKapasitas << cReset()
              << "  |  " << cWhite() << "Ditangani: " << cGreen() << ditangani << "/" << totalKapasitas << cReset()
              << "  |  " << cWhite() << "Selesai: " << cYellow() << stats.totalSelesai << cReset()
              << "  |  " << cWhite() << "Utilisasi: " << cBold() << std::fixed << std::setprecision(1) << utilisasi << "%" << cReset() << "\n";

    std::cout << cCyan()
              << "+------------------------------------------------------------------------------+\n"
              << cReset();

    // Panel 1: Reception Queue
    std::cout << cBold() << " [1] RECEPTION QUEUE " << cReset()
              << makeBar(Q.jumlahAntrean, Q.maxKapasitas, 14) << " (" << Q.jumlahAntrean << "/" << Q.maxKapasitas << ")\n";
    if (isEmpty(Q)) {
        std::cout << cDim() << "     (Antrean kosong - belum ada pasien menunggu)\n" << cReset();
    } else {
        adrPasien curr = Q.head;
        int pos = 1;
        while (curr != nullptr) {
            bool isUrgent = (curr->info.urgensi == 2);
            std::cout << "     " << pos << ". ";
            if (isUrgent) {
                std::cout << cRed() << "[DARURAT]" << cReset() << " ";
            } else {
                std::cout << cBlue() << "[BIASA]  " << cReset() << " ";
            }
            std::cout << "[" << curr->info.idPasien << "] " << curr->info.namaPasien
                      << " - " << curr->info.penyakit;
            if (pos == 1) {
                std::cout << cGreen() << "  <-- Siap dipanggil" << cReset();
            }
            std::cout << "\n";
            curr = curr->next;
            pos++;
        }
    }

    std::cout << cCyan()
              << "+------------------------------------------------------------------------------+\n"
              << cReset();

    // Panel 2: Room Treatment (Multi Linked List)
    std::cout << cBold() << " [2] TREATMENT ROOMS (Multi Linked List: Parent Room -> Child Pasien)\n" << cReset();
    if (L.first == nullptr) {
        std::cout << cDim() << "     (Belum ada room terdaftar)\n" << cReset();
    } else {
        adrRoom r = L.first;
        while (r != nullptr) {
            bool full = (r->info.jumlahPasien >= r->info.kapasitas);
            std::cout << "     " << cYellow() << "[Room " << r->info.idRoom << "] " << cBold()
                      << std::left << std::setw(15) << r->info.namaRoom << cReset()
                      << " | Spesialis: " << std::left << std::setw(18) << r->info.jenisPenyakit
                      << " | " << (full ? cRed() : cGreen())
                      << makeBar(r->info.jumlahPasien, r->info.kapasitas, 8) << " "
                      << r->info.jumlahPasien << "/" << r->info.kapasitas << cReset() << "\n";

            adrPasien p = r->firstPasien;
            if (p == nullptr) {
                std::cout << cDim() << "        +-- (Kosong)\n" << cReset();
            } else {
                while (p != nullptr) {
                    std::cout << "        +-- [" << p->info.idPasien << "] " << p->info.namaPasien
                              << " (" << p->info.penyakit << ", "
                              << (p->info.urgensi == 2 ? "Darurat" : "Biasa") << ")\n";
                    p = p->next;
                }
            }
            r = r->nextRoom;
        }
    }

    std::cout << cCyan()
              << "+------------------------------------------------------------------------------+\n"
              << cReset();

    // Activity Log
    if (!lastMessage.empty()) {
        std::cout << " " << (lastSuccess ? cGreen() : cRed())
                  << (lastSuccess ? "[OK] " : "[!] ") << lastMessage << cReset() << "\n";
        std::cout << cCyan()
                  << "+------------------------------------------------------------------------------+\n"
                  << cReset();
    }
}

void renderMenu() {
    std::cout << cBold() << " MENU AKSI:\n" << cReset()
              << "  1. Daftarkan Pasien          6. Pindah Pasien Antar Room\n"
              << "  2. Lihat Detail Antrean      7. Hapus Pasien dari Antrean\n"
              << "  3. Panggil Pasien ke Room    8. Selesaikan Treatment\n"
              << "  4. Lihat Pasien per Room     9. Kelola Room (Tambah / Hapus)\n"
              << "  5. Cari Pasien              10. Statistik Operasional (Sains Data)\n"
              << "  0. Keluar\n";
}

void handleMenuDaftarkanPasien(Queue& Q, const ListRoom& L, HospitalStats& stats,
                               std::string& msg, bool& ok) {
    std::cout << "\n--- Daftarkan Pasien Baru ---\n";
    std::cout << cDim() << "Contoh penyakit tersedia di room: Umum, Jantung, Light-headedness, Jest Infection, Mock Star\n" << cReset();
    Pasien P;
    P.idPasien = readInt("ID Pasien (angka unik): ");
    P.namaPasien = readLine("Nama Pasien           : ");
    P.penyakit = readLine("Penyakit              : ");
    P.urgensi = readInt("Urgensi (1=Biasa, 2=Darurat): ");
    P.statusPasien = "menunggu";

    ok = daftarkanPasien(Q, L, P, stats, msg);
}

void handleMenuLihatAntrean(const Queue& Q) {
    std::cout << "\n";
    tampilAntrean(Q);
    pauseScreen();
}

void handleMenuPanggilPasien(Queue& Q, ListRoom& L, std::string& msg, bool& ok) {
    if (isEmpty(Q)) {
        ok = false;
        msg = "Antrean kosong, tidak ada pasien yang bisa dipanggil.";
        return;
    }

    Pasien front;
    peek(Q, front);

    std::cout << "\n--- Panggil Pasien Terdepan ---\n";
    std::cout << "Pasien terdepan: [" << front.idPasien << "] " << front.namaPasien
              << " | Penyakit: " << front.penyakit
              << " | Urgensi: " << (front.urgensi == 2 ? "Darurat" : "Biasa") << "\n";
    std::cout << "Metode penempatan:\n"
              << "  1. Pilih ID Room secara manual\n"
              << "  2. Auto-Assign (cari room yang sesuai otomatis)\n";
    int mode = readInt("Pilih metode (1/2): ");

    if (mode == 2) {
        ok = autoAssignPasienKeRoom(Q, L, msg);
    } else if (mode == 1) {
        int idRoom = readInt("Masukkan ID Room tujuan: ");
        ok = assignPasienKeRoom(Q, L, idRoom, msg);
    } else {
        ok = false;
        msg = "Metode penempatan tidak valid.";
    }
}

void handleMenuLihatRoom(const ListRoom& L) {
    std::cout << "\n=== Detail Seluruh Room & Pasien ===\n";
    tampilRoom(L);
    pauseScreen();
}

void handleMenuCariPasien(const Queue& Q, const ListRoom& L) {
    std::cout << "\n--- Cari Pasien ---\n"
              << "  1. Cari berdasarkan ID Pasien\n"
              << "  2. Cari berdasarkan Nama Pasien\n";
    int mode = readInt("Pilihan: ");

    adrPasien foundQueue = nullptr;
    adrPasien foundRoom = nullptr;
    adrRoom roomLoc = nullptr;

    if (mode == 1) {
        int id = readInt("Masukkan ID Pasien: ");
        foundQueue = cariPasienAntrean(Q, id);
        foundRoom = cariPasienRoom(L, id, roomLoc);
    } else if (mode == 2) {
        std::string nama = readLine("Masukkan Nama Pasien: ");
        foundQueue = cariPasienAntreanByNama(Q, nama);
        foundRoom = cariPasienRoomByNama(L, nama, roomLoc);
    } else {
        std::cout << "Pilihan pencarian tidak valid.\n";
        pauseScreen();
        return;
    }

    if (foundQueue != nullptr) {
        std::cout << cCyan() << "\n[Ditemukan di Antrean Reception]\n" << cReset()
                  << "  ID       : " << foundQueue->info.idPasien << "\n"
                  << "  Nama     : " << foundQueue->info.namaPasien << "\n"
                  << "  Penyakit : " << foundQueue->info.penyakit << "\n"
                  << "  Urgensi  : " << (foundQueue->info.urgensi == 2 ? "Darurat" : "Biasa") << "\n"
                  << "  Status   : " << foundQueue->info.statusPasien << "\n";
    } else if (foundRoom != nullptr && roomLoc != nullptr) {
        std::cout << cGreen() << "\n[Ditemukan sedang ditangani di Room]\n" << cReset()
                  << "  Room     : [" << roomLoc->info.idRoom << "] " << roomLoc->info.namaRoom << "\n"
                  << "  ID       : " << foundRoom->info.idPasien << "\n"
                  << "  Nama     : " << foundRoom->info.namaPasien << "\n"
                  << "  Penyakit : " << foundRoom->info.penyakit << "\n"
                  << "  Urgensi  : " << (foundRoom->info.urgensi == 2 ? "Darurat" : "Biasa") << "\n"
                  << "  Status   : " << foundRoom->info.statusPasien << "\n";
    } else {
        std::cout << cYellow() << "\nPasien tidak ditemukan di antrean maupun di dalam room.\n" << cReset();
    }

    pauseScreen();
}

void handleMenuPindahPasien(ListRoom& L, std::string& msg, bool& ok) {
    std::cout << "\n--- Pindah Pasien Antar Room ---\n";
    int idPasien = readInt("ID Pasien yang dipindahkan : ");
    int idAsal = readInt("ID Room asal               : ");
    int idTujuan = readInt("ID Room tujuan             : ");

    ok = pindahPasien(L, idPasien, idAsal, idTujuan, msg);
}

void handleMenuHapusAntrean(Queue& Q, HospitalStats& stats, std::string& msg, bool& ok) {
    if (isEmpty(Q)) {
        ok = false;
        msg = "Antrean kosong, tidak ada pasien yang dapat dihapus.";
        return;
    }
    std::cout << "\n--- Hapus Pasien dari Antrean ---\n";
    int idPasien = readInt("Masukkan ID Pasien yang batal antre: ");
    ok = batalkanAntrean(Q, idPasien, stats, msg);
}

void handleMenuSelesaikanTreatment(ListRoom& L, HospitalStats& stats, std::string& msg, bool& ok) {
    std::cout << "\n--- Selesaikan Treatment Pasien ---\n";
    int idRoom = readInt("ID Room   : ");
    int idPasien = readInt("ID Pasien : ");
    ok = selesaikanTreatment(L, idRoom, idPasien, stats, msg);
}

void handleMenuKelolaRoom(ListRoom& L, std::string& msg, bool& ok) {
    std::cout << "\n--- Kelola Room ---\n"
              << "  1. Tambah Room Baru\n"
              << "  2. Hapus Room (hanya jika kosong)\n";
    int pilih = readInt("Pilihan: ");

    if (pilih == 1) {
        Room R;
        R.idRoom = readInt("ID Room baru         : ");
        R.namaRoom = readLine("Nama Room            : ");
        R.jenisPenyakit = readLine("Penyakit ditangani   : ");
        R.kapasitas = readInt("Kapasitas maksimal   : ");
        R.jumlahPasien = 0;

        if (tambahRoom(L, R)) {
            ok = true;
            msg = "Room " + R.namaRoom + " berhasil ditambahkan.";
        } else {
            ok = false;
            msg = "Gagal menambah room (ID duplikat atau kapasitas <= 0).";
        }
    } else if (pilih == 2) {
        int idRoom = readInt("ID Room yang akan dihapus: ");
        ok = hapusRoom(L, idRoom, msg);
    } else {
        ok = false;
        msg = "Pilihan pengelolaan room tidak valid.";
    }
}

void handleMenuStatistik(const Queue& Q, const ListRoom& L, const HospitalStats& stats) {
    clearScreen();
    int ditangani = hitungPasienDitangani(L);
    int totalKapasitas = hitungTotalKapasitasRoom(L);
    int jumlahRoom = hitungJumlahRoom(L);
    double utilisasiTotal = (totalKapasitas > 0) ? (100.0 * ditangani / totalKapasitas) : 0.0;
    double bebanAntrean = (Q.maxKapasitas > 0) ? (100.0 * Q.jumlahAntrean / Q.maxKapasitas) : 0.0;

    // Hitung distribusi penyakit pasien aktif (antrean + room)
    std::map<std::string, int> distPenyakit;
    for (adrPasien p = Q.head; p != nullptr; p = p->next) {
        distPenyakit[p->info.penyakit]++;
    }
    for (adrRoom r = L.first; r != nullptr; r = r->nextRoom) {
        for (adrPasien p = r->firstPasien; p != nullptr; p = p->next) {
            distPenyakit[p->info.penyakit]++;
        }
    }

    std::cout << cCyan() << cBold()
              << "+==============================================================================+\n"
              << "|                  ANALITIK & STATISTIK OPERASIONAL RUMAH SAKIT                |\n"
              << "+==============================================================================+\n"
              << cReset();

    std::cout << "  Total Pasien Terdaftar   : " << stats.totalTerdaftar
              << " (Darurat: " << stats.totalDarurat << ")\n"
              << "  Sedang Menunggu (Queue)  : " << Q.jumlahAntrean << "/" << Q.maxKapasitas
              << " (" << std::fixed << std::setprecision(1) << bebanAntrean << "%)\n"
              << "  Sedang Ditangani (MLL)   : " << ditangani << "/" << totalKapasitas
              << " across " << jumlahRoom << " rooms\n"
              << "  Treatment Selesai        : " << stats.totalSelesai << "\n"
              << "  Batal Antre              : " << stats.totalBatal << "\n"
              << "  Utilisasi Rumah Sakit    : " << std::fixed << std::setprecision(1) << utilisasiTotal << "%\n\n";

    std::cout << cBold() << "  Utilisasi per Room:\n" << cReset();
    for (adrRoom r = L.first; r != nullptr; r = r->nextRoom) {
        double utilRoom = (r->info.kapasitas > 0) ? (100.0 * r->info.jumlahPasien / r->info.kapasitas) : 0.0;
        std::cout << "   - " << std::left << std::setw(16) << r->info.namaRoom
                  << " " << makeBar(r->info.jumlahPasien, r->info.kapasitas, 10)
                  << " " << std::right << std::setw(5) << std::fixed << std::setprecision(1) << utilRoom << "%\n";
    }

    std::cout << "\n" << cBold() << "  Distribusi Penyakit Pasien Aktif:\n" << cReset();
    if (distPenyakit.empty()) {
        std::cout << "   (Belum ada pasien aktif)\n";
    } else {
        for (std::map<std::string, int>::const_iterator it = distPenyakit.begin(); it != distPenyakit.end(); ++it) {
            std::cout << "   - " << std::left << std::setw(20) << it->first << ": " << it->second << " pasien\n";
        }
    }

    pauseScreen();
}
