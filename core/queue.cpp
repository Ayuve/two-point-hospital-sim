#include "queue.h"
#include <algorithm>
#include <cctype>
#include <iostream>

namespace {
std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

adrPasien alokasiPasien(const Pasien& P) {
    adrPasien baru = new ElmPasien;
    baru->info = P;
    baru->next = nullptr;
    return baru;
}
} // namespace

void createQueue(Queue& Q, int maxKapasitas) {
    Q.head = nullptr;
    Q.tail = nullptr;
    Q.jumlahAntrean = 0;
    Q.maxKapasitas = (maxKapasitas > 0) ? maxKapasitas : 15;
}

bool isEmpty(const Queue& Q) {
    return Q.head == nullptr;
}

bool isFull(const Queue& Q) {
    return Q.jumlahAntrean >= Q.maxKapasitas;
}

bool enqueue(Queue& Q, const Pasien& P) {
    if (isFull(Q)) {
        return false;
    }

    adrPasien baru = alokasiPasien(P);
    if (isEmpty(Q)) {
        Q.head = baru;
        Q.tail = baru;
    } else {
        Q.tail->next = baru;
        Q.tail = baru;
    }
    Q.jumlahAntrean++;
    return true;
}

bool dequeue(Queue& Q, Pasien& P) {
    if (isEmpty(Q)) {
        return false;
    }

    adrPasien hapus = Q.head;
    P = hapus->info;
    Q.head = hapus->next;
    if (Q.head == nullptr) {
        Q.tail = nullptr;
    }
    delete hapus;
    Q.jumlahAntrean--;
    return true;
}

bool peek(const Queue& Q, Pasien& P) {
    if (isEmpty(Q)) {
        return false;
    }
    P = Q.head->info;
    return true;
}

void tampilAntrean(const Queue& Q) {
    if (isEmpty(Q)) {
        std::cout << "Antrean pasien saat ini kosong.\n";
        return;
    }

    adrPasien curr = Q.head;
    int idx = 1;
    std::cout << "=== Antrean Pasien (" << Q.jumlahAntrean << "/" << Q.maxKapasitas << ") ===\n";
    while (curr != nullptr) {
        std::string labelUrgensi = (curr->info.urgensi == 2) ? "Darurat" : "Biasa";
        std::cout << idx << ". [" << curr->info.idPasien << "] "
                  << curr->info.namaPasien << " - "
                  << curr->info.penyakit << " - "
                  << labelUrgensi << " (" << curr->info.statusPasien << ")\n";
        curr = curr->next;
        idx++;
    }
}

adrPasien cariPasienAntrean(const Queue& Q, int idPasien) {
    adrPasien curr = Q.head;
    while (curr != nullptr) {
        if (curr->info.idPasien == idPasien) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

adrPasien cariPasienAntreanByNama(const Queue& Q, const std::string& nama) {
    std::string target = toLowerCopy(nama);
    adrPasien curr = Q.head;
    while (curr != nullptr) {
        if (toLowerCopy(curr->info.namaPasien) == target) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

bool hapusPasienAntrean(Queue& Q, int idPasien, Pasien& removed) {
    if (isEmpty(Q)) {
        return false;
    }

    adrPasien prev = nullptr;
    adrPasien curr = Q.head;
    while (curr != nullptr && curr->info.idPasien != idPasien) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == nullptr) {
        return false;
    }

    removed = curr->info;
    if (prev == nullptr) {
        // Menghapus node head
        Q.head = curr->next;
        if (Q.head == nullptr) {
            Q.tail = nullptr;
        }
    } else {
        prev->next = curr->next;
        if (curr == Q.tail) {
            Q.tail = prev;
        }
    }

    delete curr;
    Q.jumlahAntrean--;
    return true;
}

bool sisipPrioritas(Queue& Q, const Pasien& P) {
    if (isFull(Q)) {
        return false;
    }

    adrPasien baru = alokasiPasien(P);
    if (isEmpty(Q)) {
        Q.head = baru;
        Q.tail = baru;
    } else if (Q.head->info.urgensi == 1) {
        // Belum ada pasien darurat di depan
        baru->next = Q.head;
        Q.head = baru;
    } else {
        // Cari pasien darurat terakhir
        adrPasien bantu = Q.head;
        while (bantu->next != nullptr && bantu->next->info.urgensi == 2) {
            bantu = bantu->next;
        }
        baru->next = bantu->next;
        bantu->next = baru;
        if (baru->next == nullptr) {
            Q.tail = baru;
        }
    }

    Q.jumlahAntrean++;
    return true;
}

void destroyQueue(Queue& Q) {
    adrPasien curr = Q.head;
    while (curr != nullptr) {
        adrPasien next = curr->next;
        delete curr;
        curr = next;
    }
    Q.head = nullptr;
    Q.tail = nullptr;
    Q.jumlahAntrean = 0;
}
