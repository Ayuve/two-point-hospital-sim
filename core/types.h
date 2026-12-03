#ifndef TYPES_H
#define TYPES_H

#include <string>

// ============================================================
// Tipe Data Bentukan (Sesuai Rancangan Bab 3.3)
// ============================================================

struct Pasien {
    int idPasien;
    std::string namaPasien;
    std::string penyakit;
    int urgensi;              // 1 = biasa, 2 = darurat
    std::string statusPasien; // "menunggu", "ditangani", "selesai"
};

struct Room {
    int idRoom;
    std::string namaRoom;
    std::string jenisPenyakit;
    int kapasitas;
    int jumlahPasien;
};

// ============================================================
// Node & Pointer untuk Queue dan Multi Linked List
// ============================================================

struct ElmPasien;
typedef ElmPasien* adrPasien;

struct ElmPasien {
    Pasien info;
    adrPasien next;
};

struct Queue {
    adrPasien head;
    adrPasien tail;
    int jumlahAntrean;
    int maxKapasitas; // Nilai tambah: batas kapasitas antrean reception
};

struct ElmRoom;
typedef ElmRoom* adrRoom;

struct ElmRoom {
    Room info;
    adrRoom nextRoom;
    adrPasien firstPasien; // Penghubung parent (Room) ke child (Pasien)
};

struct ListRoom {
    adrRoom first;
};

// ============================================================
// Statistik Operasional (Sentuhan Analitik Sains Data)
// ============================================================

struct HospitalStats {
    int totalTerdaftar;
    int totalDarurat;
    int totalSelesai;
    int totalBatal;
};

#endif // TYPES_H
