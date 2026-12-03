#include "hospital.h"
#include "queue.h"
#include "mll.h"
#include <sstream>

namespace {
std::string toStr(int val) {
    std::ostringstream oss;
    oss << val;
    return oss.str();
}
} // namespace

void initHospital(Queue& Q, ListRoom& L, HospitalStats& stats, bool withSeedData) {
    createQueue(Q, 15);
    createList(L);
    stats.totalTerdaftar = 0;
    stats.totalDarurat = 0;
    stats.totalSelesai = 0;
    stats.totalBatal = 0;

    if (!withSeedData) {
        return;
    }

    // Seed Room Khas Two Point Hospital + Contoh Kasus di Proposal
    Room r1 = {1, "Cardiology", "Jantung", 1, 0};
    Room r2 = {2, "GP's Office", "Umum", 2, 0};
    Room r3 = {3, "De-Lux Clinic", "Light-headedness", 1, 0};
    Room r4 = {4, "Clown Clinic", "Jest Infection", 2, 0};
    Room r5 = {5, "Psychiatry", "Mock Star", 2, 0};

    tambahRoom(L, r1);
    tambahRoom(L, r2);
    tambahRoom(L, r3);
    tambahRoom(L, r4);
    tambahRoom(L, r5);

    // Seed beberapa pasien awal agar tampilan dashboard langsung hidup saat pertama dijalankan
    std::string msg;
    daftarkanPasien(Q, L, {101, "Budi", "Umum", 1, "menunggu"}, stats, msg);
    daftarkanPasien(Q, L, {102, "Sari", "Light-headedness", 1, "menunggu"}, stats, msg);
    daftarkanPasien(Q, L, {103, "Andi", "Jantung", 2, "menunggu"}, stats, msg);
}

bool daftarkanPasien(Queue& Q, const ListRoom& L, Pasien P, HospitalStats& stats, std::string& pesan) {
    if (P.idPasien <= 0) {
        pesan = "ID Pasien harus berupa bilangan positif.";
        return false;
    }
    if (P.namaPasien.empty() || P.penyakit.empty()) {
        pesan = "Nama pasien dan penyakit tidak boleh kosong.";
        return false;
    }
    if (P.urgensi != 1 && P.urgensi != 2) {
        pesan = "Urgensi tidak valid (gunakan 1 = Biasa, 2 = Darurat).";
        return false;
    }

    // Pastikan ID belum dipakai di antrean atau di room
    adrRoom dummyRoom = nullptr;
    if (cariPasienAntrean(Q, P.idPasien) != nullptr ||
        cariPasienRoom(L, P.idPasien, dummyRoom) != nullptr) {
        pesan = "ID Pasien [" + toStr(P.idPasien) + "] sudah terdaftar di sistem.";
        return false;
    }

    if (isFull(Q)) {
        pesan = "Antrean reception penuh (" + toStr(Q.jumlahAntrean) + "/" +
                toStr(Q.maxKapasitas) + "). Pasien belum dapat didaftarkan.";
        return false;
    }

    P.statusPasien = "menunggu";
    bool ok = false;
    if (P.urgensi == 2) {
        ok = sisipPrioritas(Q, P);
        if (ok) {
            stats.totalDarurat++;
            pesan = "Pasien DARURAT [" + toStr(P.idPasien) + "] " + P.namaPasien +
                    " berhasil disisipkan di antrean prioritas.";
        }
    } else {
        ok = enqueue(Q, P);
        if (ok) {
            pesan = "Pasien biasa [" + toStr(P.idPasien) + "] " + P.namaPasien +
                    " berhasil masuk ke antrean.";
        }
    }

    if (ok) {
        stats.totalTerdaftar++;
    }
    return ok;
}

bool panggilPasien(Queue& Q, Pasien& P) {
    if (!dequeue(Q, P)) {
        return false;
    }
    P.statusPasien = "ditangani";
    return true;
}

bool batalkanAntrean(Queue& Q, int idPasien, HospitalStats& stats, std::string& pesan) {
    Pasien removed;
    if (!hapusPasienAntrean(Q, idPasien, removed)) {
        pesan = "Pasien dengan ID " + toStr(idPasien) + " tidak ditemukan di antrean.";
        return false;
    }
    stats.totalBatal++;
    pesan = "Pasien [" + toStr(removed.idPasien) + "] " + removed.namaPasien +
            " keluar/membatalkan antrean.";
    return true;
}

adrRoom cariRoomSesuai(const ListRoom& L, const std::string& penyakit) {
    adrRoom r = L.first;
    while (r != nullptr) {
        if (equalsIgnoreCase(r->info.jenisPenyakit, penyakit) && cekKapasitas(r)) {
            return r;
        }
        r = r->nextRoom;
    }
    return nullptr;
}

bool assignPasienKeRoom(Queue& Q, ListRoom& L, int idRoom, std::string& pesan) {
    if (isEmpty(Q)) {
        pesan = "Antrean kosong, tidak ada pasien yang bisa dipanggil.";
        return false;
    }

    adrRoom R = cariRoom(L, idRoom);
    if (R == nullptr) {
        pesan = "Room dengan ID " + toStr(idRoom) + " tidak ditemukan.";
        return false;
    }

    Pasien P;
    peek(Q, P);

    if (!equalsIgnoreCase(R->info.jenisPenyakit, P.penyakit)) {
        pesan = "Room " + R->info.namaRoom + " (" + R->info.jenisPenyakit +
                ") tidak sesuai dengan penyakit pasien terdepan (" + P.penyakit + ").";
        return false;
    }

    if (!cekKapasitas(R)) {
        pesan = "Room " + R->info.namaRoom + " penuh (" +
                toStr(R->info.jumlahPasien) + "/" + toStr(R->info.kapasitas) +
                "), pasien tetap di antrean.";
        return false;
    }

    panggilPasien(Q, P);
    insertPasien(R, P);
    pesan = "Pasien " + P.namaPasien + " dipanggil ke Room " + toStr(R->info.idRoom) +
            " (" + R->info.namaRoom + "). Kapasitas: " +
            toStr(R->info.jumlahPasien) + "/" + toStr(R->info.kapasitas) + ".";
    return true;
}

bool autoAssignPasienKeRoom(Queue& Q, ListRoom& L, std::string& pesan) {
    if (isEmpty(Q)) {
        pesan = "Antrean kosong, tidak ada pasien untuk dipanggil.";
        return false;
    }

    Pasien front;
    peek(Q, front);

    adrRoom R = cariRoomSesuai(L, front.penyakit);
    if (R == nullptr) {
        pesan = "Tidak ada room tersedia/kosong untuk penyakit \"" + front.penyakit +
                "\". Pasien " + front.namaPasien + " tetap menunggu di antrean.";
        return false;
    }

    return assignPasienKeRoom(Q, L, R->info.idRoom, pesan);
}

bool selesaikanTreatment(ListRoom& L, int idRoom, int idPasien, HospitalStats& stats, std::string& pesan) {
    adrRoom R = cariRoom(L, idRoom);
    if (R == nullptr) {
        pesan = "Room dengan ID " + toStr(idRoom) + " tidak ditemukan.";
        return false;
    }

    Pasien selesai;
    if (!deletePasien(R, idPasien, selesai)) {
        pesan = "Pasien dengan ID " + toStr(idPasien) + " tidak ditemukan di Room " + R->info.namaRoom + ".";
        return false;
    }

    selesai.statusPasien = "selesai";
    stats.totalSelesai++;
    pesan = "Treatment pasien " + selesai.namaPasien + " (" + selesai.penyakit +
            ") selesai! Kapasitas " + R->info.namaRoom + ": " +
            toStr(R->info.jumlahPasien) + "/" + toStr(R->info.kapasitas) + ".";
    return true;
}

int hitungPasienDitangani(const ListRoom& L) {
    int total = 0;
    adrRoom r = L.first;
    while (r != nullptr) {
        total += r->info.jumlahPasien;
        r = r->nextRoom;
    }
    return total;
}

int hitungTotalKapasitasRoom(const ListRoom& L) {
    int total = 0;
    adrRoom r = L.first;
    while (r != nullptr) {
        total += r->info.kapasitas;
        r = r->nextRoom;
    }
    return total;
}

int hitungJumlahRoom(const ListRoom& L) {
    int count = 0;
    adrRoom r = L.first;
    while (r != nullptr) {
        count++;
        r = r->nextRoom;
    }
    return count;
}
