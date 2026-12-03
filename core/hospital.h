#ifndef HOSPITAL_H
#define HOSPITAL_H

#include "types.h"
#include <string>

// Inisialisasi simulasi & seed data Two Point Hospital
void initHospital(Queue& Q, ListRoom& L, HospitalStats& stats, bool withSeedData = true);

// Subprogram Tambahan Patient Queue (Tabel 3.4)
bool daftarkanPasien(Queue& Q, const ListRoom& L, Pasien P, HospitalStats& stats, std::string& pesan);
bool panggilPasien(Queue& Q, Pasien& P);
bool batalkanAntrean(Queue& Q, int idPasien, HospitalStats& stats, std::string& pesan);

// Subprogram Tambahan Room Treatment (Tabel 3.5)
adrRoom cariRoomSesuai(const ListRoom& L, const std::string& penyakit);
bool assignPasienKeRoom(Queue& Q, ListRoom& L, int idRoom, std::string& pesan);
bool autoAssignPasienKeRoom(Queue& Q, ListRoom& L, std::string& pesan);
bool selesaikanTreatment(ListRoom& L, int idRoom, int idPasien, HospitalStats& stats, std::string& pesan);

// Utilitas & Analitik Operasional
int hitungPasienDitangani(const ListRoom& L);
int hitungTotalKapasitasRoom(const ListRoom& L);
int hitungJumlahRoom(const ListRoom& L);

#endif // HOSPITAL_H
