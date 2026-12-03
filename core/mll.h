#ifndef MLL_H
#define MLL_H

#include "types.h"
#include <string>

// Operasi Primitif Multi Linked List (Tabel 3.3)
void createList(ListRoom& L);
bool tambahRoom(ListRoom& L, const Room& R);
adrRoom cariRoom(const ListRoom& L, int idRoom);
bool hapusRoom(ListRoom& L, int idRoom, std::string& pesan);

bool cekKapasitas(adrRoom R);
bool insertPasien(adrRoom R, const Pasien& P);
bool deletePasien(adrRoom R, int idPasien, Pasien& removed);
void tampilRoom(const ListRoom& L);

adrPasien cariPasienRoom(const ListRoom& L, int idPasien, adrRoom& outRoom);
adrPasien cariPasienRoomByNama(const ListRoom& L, const std::string& nama, adrRoom& outRoom);

// Memindahkan node pasien antar room dengan melepas dan menyambung pointer
bool pindahPasien(ListRoom& L, int idPasien, int idRoomAsal, int idRoomTujuan, std::string& pesan);

// Utilitas & pembersihan memori
bool equalsIgnoreCase(const std::string& a, const std::string& b);
void destroyListRoom(ListRoom& L);

#endif // MLL_H
