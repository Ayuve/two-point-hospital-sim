#ifndef QUEUE_H
#define QUEUE_H

#include "types.h"
#include <string>

// Operasi Primitif Queue (Tabel 3.2)
void createQueue(Queue& Q, int maxKapasitas = 15);
bool isEmpty(const Queue& Q);
bool isFull(const Queue& Q);
bool enqueue(Queue& Q, const Pasien& P);
bool dequeue(Queue& Q, Pasien& P);
bool peek(const Queue& Q, Pasien& P);
void tampilAntrean(const Queue& Q);
adrPasien cariPasienAntrean(const Queue& Q, int idPasien);
adrPasien cariPasienAntreanByNama(const Queue& Q, const std::string& nama);
bool hapusPasienAntrean(Queue& Q, int idPasien, Pasien& removed);

// Subprogram Prioritas Pasien Darurat (Tabel 3.4)
bool sisipPrioritas(Queue& Q, const Pasien& P);

// Pembersihan memori
void destroyQueue(Queue& Q);

#endif // QUEUE_H
