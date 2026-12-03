#include "mll.h"
#include <cctype>
#include <iostream>

namespace {
std::string toLowerStr(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}
} // namespace

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    return toLowerStr(a) == toLowerStr(b);
}

void createList(ListRoom& L) {
    L.first = nullptr;
}

adrRoom cariRoom(const ListRoom& L, int idRoom) {
    adrRoom curr = L.first;
    while (curr != nullptr) {
        if (curr->info.idRoom == idRoom) {
            return curr;
        }
        curr = curr->nextRoom;
    }
    return nullptr;
}

bool tambahRoom(ListRoom& L, const Room& R) {
    if (R.kapasitas <= 0 || cariRoom(L, R.idRoom) != nullptr) {
        return false;
    }

    adrRoom baru = new ElmRoom;
    baru->info = R;
    baru->info.jumlahPasien = 0;
    baru->nextRoom = nullptr;
    baru->firstPasien = nullptr;

    if (L.first == nullptr) {
        L.first = baru;
    } else {
        adrRoom curr = L.first;
        while (curr->nextRoom != nullptr) {
            curr = curr->nextRoom;
        }
        curr->nextRoom = baru;
    }
    return true;
}

bool hapusRoom(ListRoom& L, int idRoom, std::string& pesan) {
    if (L.first == nullptr) {
        pesan = "Daftar room kosong.";
        return false;
    }

    adrRoom prev = nullptr;
    adrRoom curr = L.first;
    while (curr != nullptr && curr->info.idRoom != idRoom) {
        prev = curr;
        curr = curr->nextRoom;
    }

    if (curr == nullptr) {
        pesan = "Room tidak ditemukan.";
        return false;
    }

    if (curr->firstPasien != nullptr || curr->info.jumlahPasien > 0) {
        pesan = "Room tidak dapat dihapus karena masih menangani pasien.";
        return false;
    }

    if (prev == nullptr) {
        L.first = curr->nextRoom;
    } else {
        prev->nextRoom = curr->nextRoom;
    }

    pesan = "Room " + curr->info.namaRoom + " berhasil dihapus.";
    delete curr;
    return true;
}

bool cekKapasitas(adrRoom R) {
    return R != nullptr && R->info.jumlahPasien < R->info.kapasitas;
}

bool insertPasien(adrRoom R, const Pasien& P) {
    if (R == nullptr || !cekKapasitas(R)) {
        return false;
    }

    adrPasien baru = new ElmPasien;
    baru->info = P;
    baru->info.statusPasien = "ditangani";
    baru->next = nullptr;

    if (R->firstPasien == nullptr) {
        R->firstPasien = baru;
    } else {
        adrPasien curr = R->firstPasien;
        while (curr->next != nullptr) {
            curr = curr->next;
        }
        curr->next = baru;
    }

    R->info.jumlahPasien++;
    return true;
}

bool deletePasien(adrRoom R, int idPasien, Pasien& removed) {
    if (R == nullptr || R->firstPasien == nullptr) {
        return false;
    }

    adrPasien prev = nullptr;
    adrPasien curr = R->firstPasien;
    while (curr != nullptr && curr->info.idPasien != idPasien) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == nullptr) {
        return false;
    }

    removed = curr->info;
    if (prev == nullptr) {
        R->firstPasien = curr->next;
    } else {
        prev->next = curr->next;
    }

    delete curr;
    if (R->info.jumlahPasien > 0) {
        R->info.jumlahPasien--;
    }
    return true;
}

void tampilRoom(const ListRoom& L) {
    if (L.first == nullptr) {
        std::cout << "Belum ada room yang terdaftar.\n";
        return;
    }

    adrRoom r = L.first;
    while (r != nullptr) {
        std::cout << "[Room " << r->info.idRoom << "] " << r->info.namaRoom
                  << " | Penyakit: " << r->info.jenisPenyakit
                  << " | Kapasitas: " << r->info.jumlahPasien << "/" << r->info.kapasitas << "\n";
        adrPasien p = r->firstPasien;
        if (p == nullptr) {
            std::cout << "   (Kosong)\n";
        } else {
            while (p != nullptr) {
                std::string urg = (p->info.urgensi == 2) ? "Darurat" : "Biasa";
                std::cout << "   -> [" << p->info.idPasien << "] " << p->info.namaPasien
                          << " (" << p->info.penyakit << ", " << urg << ")\n";
                p = p->next;
            }
        }
        r = r->nextRoom;
    }
}

adrPasien cariPasienRoom(const ListRoom& L, int idPasien, adrRoom& outRoom) {
    outRoom = nullptr;
    adrRoom r = L.first;
    while (r != nullptr) {
        adrPasien p = r->firstPasien;
        while (p != nullptr) {
            if (p->info.idPasien == idPasien) {
                outRoom = r;
                return p;
            }
            p = p->next;
        }
        r = r->nextRoom;
    }
    return nullptr;
}

adrPasien cariPasienRoomByNama(const ListRoom& L, const std::string& nama, adrRoom& outRoom) {
    outRoom = nullptr;
    adrRoom r = L.first;
    while (r != nullptr) {
        adrPasien p = r->firstPasien;
        while (p != nullptr) {
            if (equalsIgnoreCase(p->info.namaPasien, nama)) {
                outRoom = r;
                return p;
            }
            p = p->next;
        }
        r = r->nextRoom;
    }
    return nullptr;
}

bool pindahPasien(ListRoom& L, int idPasien, int idRoomAsal, int idRoomTujuan, std::string& pesan) {
    if (idRoomAsal == idRoomTujuan) {
        pesan = "Room asal dan room tujuan tidak boleh sama.";
        return false;
    }

    adrRoom asal = cariRoom(L, idRoomAsal);
    if (asal == nullptr) {
        pesan = "Room asal tidak ditemukan.";
        return false;
    }

    adrRoom tujuan = cariRoom(L, idRoomTujuan);
    if (tujuan == nullptr) {
        pesan = "Room tujuan tidak ditemukan.";
        return false;
    }

    if (!cekKapasitas(tujuan)) {
        pesan = "Room tujuan penuh, perpindahan dibatalkan.";
        return false;
    }

    // Cari node pasien pada room asal
    adrPasien prev = nullptr;
    adrPasien target = asal->firstPasien;
    while (target != nullptr && target->info.idPasien != idPasien) {
        prev = target;
        target = target->next;
    }

    if (target == nullptr) {
        pesan = "Pasien tidak ditemukan di room asal.";
        return false;
    }

    if (!equalsIgnoreCase(tujuan->info.jenisPenyakit, target->info.penyakit)) {
        pesan = "Penyakit pasien (" + target->info.penyakit +
                ") tidak sesuai dengan room tujuan (" + tujuan->info.jenisPenyakit + ").";
        return false;
    }

    // Lepas pointer dari room asal
    if (prev == nullptr) {
        asal->firstPasien = target->next;
    } else {
        prev->next = target->next;
    }
    target->next = nullptr;
    asal->info.jumlahPasien--;

    // Sambung pointer ke room tujuan
    if (tujuan->firstPasien == nullptr) {
        tujuan->firstPasien = target;
    } else {
        adrPasien tailTujuan = tujuan->firstPasien;
        while (tailTujuan->next != nullptr) {
            tailTujuan = tailTujuan->next;
        }
        tailTujuan->next = target;
    }
    tujuan->info.jumlahPasien++;

    pesan = "Pasien " + target->info.namaPasien + " dipindahkan dari " +
            asal->info.namaRoom + " ke " + tujuan->info.namaRoom + ".";
    return true;
}

void destroyListRoom(ListRoom& L) {
    adrRoom r = L.first;
    while (r != nullptr) {
        adrPasien p = r->firstPasien;
        while (p != nullptr) {
            adrPasien nextP = p->next;
            delete p;
            p = nextP;
        }
        adrRoom nextR = r->nextRoom;
        delete r;
        r = nextR;
    }
    L.first = nullptr;
}
