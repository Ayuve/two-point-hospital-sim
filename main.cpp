#include "core/hospital.h"
#include "core/mll.h"
#include "core/queue.h"
#include "ui/dashboard_ui.h"

#include <iostream>
#include <string>

int main() {
    initConsoleUI();

    Queue antreanPasien;
    ListRoom daftarRoom;
    HospitalStats stats;

    initHospital(antreanPasien, daftarRoom, stats, true);

    std::string lastMessage = "Simulasi TPH-Sim siap dijalankan dengan data awal Two Point Hospital.";
    bool lastSuccess = true;

    int pilihan = -1;
    do {
        renderDashboard(antreanPasien, daftarRoom, stats, lastMessage, lastSuccess);
        renderMenu();
        pilihan = readInt("\nPilihan: ");

        switch (pilihan) {
            case 1:
                handleMenuDaftarkanPasien(antreanPasien, daftarRoom, stats, lastMessage, lastSuccess);
                break;
            case 2:
                handleMenuLihatAntrean(antreanPasien);
                lastMessage = "Menampilkan daftar antrean pasien.";
                lastSuccess = true;
                break;
            case 3:
                handleMenuPanggilPasien(antreanPasien, daftarRoom, lastMessage, lastSuccess);
                break;
            case 4:
                handleMenuLihatRoom(daftarRoom);
                lastMessage = "Menampilkan detail seluruh room dan pasien.";
                lastSuccess = true;
                break;
            case 5:
                handleMenuCariPasien(antreanPasien, daftarRoom);
                lastMessage = "Pencarian pasien selesai.";
                lastSuccess = true;
                break;
            case 6:
                handleMenuPindahPasien(daftarRoom, lastMessage, lastSuccess);
                break;
            case 7:
                handleMenuHapusAntrean(antreanPasien, stats, lastMessage, lastSuccess);
                break;
            case 8:
                handleMenuSelesaikanTreatment(daftarRoom, stats, lastMessage, lastSuccess);
                break;
            case 9:
                handleMenuKelolaRoom(daftarRoom, lastMessage, lastSuccess);
                break;
            case 10:
                handleMenuStatistik(antreanPasien, daftarRoom, stats);
                lastMessage = "Menampilkan statistik operasional rumah sakit.";
                lastSuccess = true;
                break;
            case 0:
                std::cout << "\nTerima kasih telah menggunakan TPH-Sim!\n";
                break;
            default:
                lastMessage = "Pilihan menu tidak tersedia. Pilih angka 0 sampai 10.";
                lastSuccess = false;
                break;
        }
    } while (pilihan != 0);

    // Bebaskan seluruh memori dinamis sebelum keluar
    destroyQueue(antreanPasien);
    destroyListRoom(daftarRoom);

    return 0;
}
