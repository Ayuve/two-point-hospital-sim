# TPH-Sim: Two Point Hospital Simulator (Queue & Multi Linked List)

Proyek Tugas Besar Mata Kuliah **Struktur Data** — Program Studi S-1 Sains Data, Fakultas Informatika, Universitas Telkom Purwokerto (2026).

Aplikasi ini mereplikasi dua mekanik utama dari game **Two Point Hospital**:
1. **Patient Queue** menggunakan struktur data **Linked List Queue** dengan sisip prioritas (pasien darurat didahulukan, urutan FIFO antar tingkat urgensi tetap terjaga) serta batas kapasitas maksimal antrean.
2. **Room Treatment** menggunakan struktur data **Multi Linked List (1-to-Many)** di mana setiap `Room` berperan sebagai *parent* (`ElmRoom`) dan pasien yang sedang ditangani berperan sebagai *child* (`ElmPasien`).

Dilengkapi dengan **implementasi C++ (Desktop GUI & Console)** serta **Web Interactive Flow Visualizer** sebagai media bantu pemahaman alur tim:
1. **Desktop GUI (Win32 Native C++)** — Jendela aplikasi visual dengan kartu antrean pasien, denah visual *Treatment Rooms*, interaksi klik kartu, dan panel kontrol (`tph_sim_gui.exe`).
2. **Terminal Dashboard UI (Console)** — Tampilan menu & dashboard berbasis teks (`tph_sim.exe`).
3. **Web Flow Visualizer (`web/index.html`)** — Simulasi alur interaktif di browser (siap deploy ke Vercel untuk tim).

---

## Anggota Kelompok 1
* **Eky Ayu Veriska** (`109102530003`)
* **Dina Fithratul Khilma** (`109102500008`)
* **Carrissa Asti Widya Artanti** (`109102500006`)

---

## Struktur Proyek

```text
TWO POINT HOSPITAL/
├── core/
│   ├── types.h          # Definisi struct Pasien, Room, ElmPasien, ElmRoom, Queue, ListRoom
│   ├── queue.h / .cpp   # Operasi primitif Queue + sisipPrioritas + kapasitas maksimal
│   ├── mll.h / .cpp     # Operasi primitif Multi Linked List + pindahPasien (manipulasi pointer)
│   └── hospital.h/.cpp  # Logika integrasi mekanik (assign, auto-assign, selesai, seed data)
├── ui/
│   ├── dashboard_ui.h / .cpp  # Terminal Dashboard UI interaktif (Console)
│   └── gui_win32.h / .cpp     # Desktop GUI Visual (Win32 API + GDI, pure C++)
├── web/
│   └── index.html       # Web Interactive Flow Visualizer (pendamping tim, deployable ke Vercel)
├── main.cpp             # Entry point versi Console
├── gui_main.cpp         # Entry point versi Desktop GUI
├── build.bat            # Compile & run versi Console (tph_sim.exe)
├── build_gui.bat        # Compile & run versi Desktop GUI (tph_sim_gui.exe)
├── vercel.json          # Konfigurasi output static Vercel ke folder web/
├── .gitignore
└── README.md            # Dokumentasi proyek
```

---

## Cara Kompilasi & Menjalankan Program

### Prasyarat
* Compiler C++ (`g++` / MinGW) yang mendukung minimal **C++11**.

### Cara 1: Menjalankan Versi Desktop GUI (Direkomendasikan)
Klik dua kali **`tph_sim_gui.exe`** atau **`build_gui.bat`** (untuk compile ulang + langsung buka jendela GUI).
Atau via terminal:
```cmd
g++ -std=c++11 -Wall -Wextra -Icore -Iui gui_main.cpp core/queue.cpp core/mll.cpp core/hospital.cpp ui/gui_win32.cpp -o tph_sim_gui.exe -lgdi32 -luser32 -mwindows
tph_sim_gui.exe
```

### Cara 2: Menjalankan Versi Console (Terminal Dashboard)
Klik dua kali **`tph_sim.exe`** atau **`build.bat`**, atau kompilasi manual via terminal:
```bash
g++ -std=c++11 -Wall -Wextra -Icore -Iui main.cpp core/queue.cpp core/mll.cpp core/hospital.cpp ui/dashboard_ui.cpp -o tph_sim.exe
```

---

## Panduan Penggunaan Menu

Saat program dimulai, sistem otomatis memuat 5 *room* awal khas *Two Point Hospital* (`Cardiology`, `GP's Office`, `De-Lux Clinic`, `Clown Clinic`, `Psychiatry`) dan 3 pasien awal di antrean reception.

| Menu | Fitur | Struktur Data / Subprogram |
| :--- | :--- | :--- |
| **1** | **Daftarkan Pasien** | `daftarkanPasien` (`enqueue` untuk biasa, `sisipPrioritas` untuk darurat) |
| **2** | **Lihat Detail Antrean** | `tampilAntrean` (traversal Queue) |
| **3** | **Panggil Pasien ke Room** | `assignPasienKeRoom` (pilih ID room) atau `autoAssignPasienKeRoom` (`cariRoomSesuai`) |
| **4** | **Lihat Pasien per Room** | `tampilRoom` (traversal Multi Linked List parent & child) |
| **5** | **Cari Pasien** | `cariPasienAntrean` / `cariPasienRoom` (berdasarkan ID atau Nama) |
| **6** | **Pindah Pasien Antar Room** | `pindahPasien` (melepas dan menyambung pointer child antar parent room) |
| **7** | **Hapus Pasien dari Antrean** | `batalkanAntrean` / `hapusPasienAntrean` |
| **8** | **Selesaikan Treatment** | `selesaikanTreatment` (`deletePasien` dari room, update status & kapasitas) |
| **9** | **Kelola Room** | `tambahRoom` / `hapusRoom` (hanya jika room kosong) |
| **10** | **Statistik Operasional** | Ringkasan beban antrean, utilisasi room (%), dan distribusi penyakit |
| **0** | **Keluar** | Membersihkan seluruh memori dinamis (`destroyQueue`, `destroyListRoom`) |


---

## Deploy Web Visualizer ke Vercel (Untuk Pemahaman Alur Tim)

Folder `web/index.html` berisi simulasi interaktif berbasis browser yang mereplikasi alur dan log *pointer* dari implementasi C++.

1. Push proyek ini ke repository **GitHub** (pastikan `.gitignore` ikut ter-push agar file `.exe` tidak masuk ke repo utama).
2. Buka [vercel.com](https://vercel.com) → **Add New Project** → pilih repository GitHub tersebut.
3. Pada **Framework Preset**, pilih **Other** (konfigurasi `vercel.json` sudah mengarahkan *output directory* ke `web`).
4. Klik **Deploy** — link publik siap dibagikan ke anggota kelompok untuk mencoba alur simulasi lewat browser/HP.
