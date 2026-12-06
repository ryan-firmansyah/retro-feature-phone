# Prosedur Pengujian — Prototype V1.1

Uji **bertahap**, satu env per tahap (Bab 10). Lanjut ke tahap berikutnya hanya bila tahap sebelumnya LULUS. Kolom "Hasil" diisi dari pengujian nyata di hardware. Semua tes belum dijalankan sampai kolom itu terisi.

Perintah dasar (dari folder `RetroFeaturePhone`, kabel di port **UART** board):

```
pio run -e <env> -t upload -t monitor
```

Keluar dari monitor: `Ctrl+C`.

---

## Tahap 1 — `m1_hwcheck` (T01)

Wiring: cukup board + joystick (display & SD boleh belum terpasang).

| Langkah | Yang diharapkan |
|---|---|
| Upload, buka monitor, tekan RESET | Log `T01: BOOT / HARDWARE CHECK` muncul **sekali** (tidak reset berulang) |
| Baca `Cek N16` / `Cek R8` | Keduanya `LULUS` (Flash 16 MB, PSRAM ~8 MB) |
| Baca `Semua idle HIGH` | `LULUS` |
| Tekan tiap arah joystick | Tepat **satu** pin yang berubah per arah, sesuai nama |
| Biarkan 1 menit | Ringkasan tiap 10 s, tanpa perubahan pin palsu |

Jika satu arah mengubah beberapa pin / tidak ada pin berubah → kemungkinan joystick analog (R-03). Hentikan dan laporkan.

| ID | Hasil | Tanggal | Catatan |
|---|---|---|---|
| T01 | LULUS | 2026-12-06 | Boot sekali (POWERON), ESP32-S3 rev 0.2, Flash 16 MB, PSRAM 8192 KB, semua pin joystick idle HIGH. Board klon, USB-serial CH343 (COM9) |
| R-03 joystick digital | LULUS | 2026-12-06 | Joystick tipe 5 sakelar digital. UP→GPIO4, RIGHT→GPIO15, DOWN→GPIO5, LEFT→GPIO6, CENTER→GPIO16; tiap arah hanya mengubah satu pin yang benar (LOW saat ditekan). Catatan: satu tekan CENTER tercatat 1 ms (kemungkinan bounce) — dinilai di T03. Uji pertama (joystick belum tersambung) tidak ada perubahan pin, sesuai harapan |

## Tahap 2 — `m2_display` (T02)

Wiring: + display ST7789.

| Halaman | Yang diharapkan | Jika salah |
|---|---|---|
| Warna penuh | Teks MERAH tampil merah, dst. | Merah↔biru tertukar: `cfg.rgb_order = true` di `display.cpp`. Warna negatif: ubah `TFT_INVERT` |
| Palet | 7 warna sesuai label | |
| Orientasi | Panah menunjuk ke atas, bingkai putih utuh di 4 sisi | Bingkai terpotong/bergeser: atur `offset_x/offset_y` atau `TFT_ROTATION` |
| Backlight | Layar meredup lalu terang | Tidak berubah: BL mungkin terhubung langsung ke VCC di modul. Terbalik: `TFT_BL_INVERT true` |
| Benchmark | Angka FPS di layar & Serial | Gambar rusak/acak: turunkan `TFT_SPI_FREQ_HZ` ke 20 MHz; layar hitam: coba `TFT_SPI_MODE` 0 |

| ID | Hasil | FPS | Catatan |
|---|---|---|---|
| T02 | LULUS | 42,0 | 2026-12-06: SPI 40 MHz mode 3, tanpa CS. Warna, orientasi/bingkai, dan fade backlight dikonfirmasi pengguna secara visual. `display::begin()` 266 ms. Tidak perlu mengubah invert/rgb_order/offset |

## Tahap 3 — `m3_input` (T03)

Tekan tiap arah 10×, CENTER 10× singkat dan 3× lama, lalu ketik `s`.

| Yang diharapkan |
|---|
| PRESS untuk UP/DOWN/LEFT/RIGHT = 10 masing-masing (tanpa "(repeat)" bila ditekan singkat) |
| CENTER: SHORT = 10, LONG = 3 |
| Tidak ada event saat joystick tidak disentuh |

| ID | Hasil | RAW-EDGES (bounce) | Catatan |
|---|---|---|---|
| T03 | LULUS | tidak diukur | 2026-12-06, log 150 s. Tiap tekanan = 1 event, tanpa duplikat (jarak antar event ≥ 250 ms), 0 event saat idle 30 s, CENTER SHORT 20 / LONG 5 (tanpa SHORT ikutan setelah LONG), auto-repeat 450/130 ms bekerja. LEFT ronde pertama 9 event (jumlah tekan pengguna tidak dipastikan). RAW-EDGES tidak diambil (perintah `s` tidak dikirim). **Catatan:** board reset sendiri 1× (`POWERON`) ±13 s setelah perekaman dimulai, penyebab belum diketahui — diawasi di tes berikutnya |

## Tahap 4 — `m4_sd` (T04, T05, T07, T08)

Wiring: + modul MicroSD (SCK 17, MOSI 18, MISO 13, CS 14). Kartu 8 GB FAT32.

| ID | Langkah | Yang diharapkan |
|---|---|---|
| T04 | Boot dengan kartu | `Mount : OK`, tipe `SDHC`, kapasitas ~8 GB |
| T05 | Otomatis; ulangi dengan `t` beberapa kali | `Isi cocok : LULUS` setiap kali |
| T07 | Tekan RESET 3× | Nilai `boot.txt` naik 1 setiap boot |
| T08 | Cabut kartu, tekan RESET | Pesan `[T08] Kartu SD tidak terdeteksi...` tiap 3 s, tanpa crash |
| T08 | Pasang kembali kartu | `Kartu terdeteksi`, tes berjalan ulang |

Jangan mencabut kartu saat tes tulis berjalan.

| ID | Hasil | Catatan |
|---|---|---|
| T04 | GAGAL (percobaan 1) | 2026-12-06: modul 6 pin ber-AMS1117, VCC ke 3V3 → `APP_OP_COND failed: 1`, `f_mount failed (3)`. Penyebab: tegangan kartu kurang (R-02). Perbaikan: VCC modul ke 5V, ulangi |
| T04 | GAGAL (percobaan 2) | 2026-12-06: VCC dipindah ke 5V → kartu sama sekali tidak merespons (`GO_IDLE_STATE failed`, `sdWait Wait Failed`). Diagnostik mentah (env `m4_sddiag`): GPIO13 (MISO) terbaca **LOW** walau pull-up internal aktif dan CS HIGH; byte MISO semua `0x00`; CMD0/CMD8 → R1=0x00. Artinya MISO ditahan LOW oleh sesuatu (korsleting ke GND / kabel salah pin / modul tak berdaya). Menunggu pengecekan kabel |
| T04 | GAGAL (percobaan 3, diagnostik) | 2026-12-06 (env `m4_sddiag`, kartu 8 GB): **VCC=3V3** → CMD0 R1=0x01, CMD8 echo 1AA (kartu SD v2 merespons), tetapi ACMD41 tetap busy (R1=0x01) selama 5 s → kartu kekurangan tegangan (AMS1117 di modul menurunkan 3,3 V). **VCC=5V** → MISO terkunci LOW (juga tanpa kartu; dengan kabel MISO dilepas pin ESP normal) → modul tidak berfungsi / tidak mendapat 5 V yang benar dari pin 5V board. Perlu: cek pin 5V board (multimeter) atau ganti modul SD 3,3 V murni |
| T04 | LULUS | 2026-12-06 (percobaan 4): VCC modul dari **sumber 5V eksternal** (GND bersama dengan board), bukan dari pin 5V board. Mount OK 33 ms, SDHC, 7,99 GB. Diagnostik mentah: CMD0 R1=0x01, CMD8 echo 1AA, ACMD41 siap dalam 2 percobaan (±12 ms), OCR C0FF8000. Pin 5V board klon ini terbukti tidak memberi 5 V yang cukup (R-02 terkonfirmasi) |
| T05 | LULUS | 2026-12-06: tulis/baca 4096 B, isi cocok. Percobaan 1: tulis 200 ms / baca 68 ms; boot berikutnya 51-59 ms / 9-10 ms |
| T07 | LULUS | 2026-12-06: `boot.txt` naik 1→2→3 lewat dua reset berurutan |
| T08 | LULUS (sebagian terverifikasi log) | 2026-12-06: reset tanpa kartu → `Mount GAGAL`, pesan `[T08] Kartu SD tidak terdeteksi` tiap 3 s selama ≥10 s, tanpa crash/reset. Kartu dipasang kembali saat board menyala: log pemulihan tidak sempat terekam, tetapi `boot.txt` naik 3→4 tanpa reset dari saya (tes dijalankan ulang otomatis), dan reset berikutnya mount OK (37 ms), isi cocok, boot.txt 4→5 |
| T08 hot-plug (firmware lama, `m4_sd`) | TEMUAN (celah firmware; diperbaiki di `app`, lihat baris berikut) | 2026-12-06, `m4_sd`, log 90 s: boot dengan kartu → mount OK; pengguna mencabut kartu ±20 s lalu memasangnya kembali tanpa RESET → **tidak ada satu pun baris log baru** (tanpa error, tanpa crash, tanpa pesan terdeteksi/hilang). Artinya firmware tidak mendeteksi pencabutan selagi `isMounted()` bernilai true: loop retry hanya jalan bila mount sudah gagal. Pencabutan baru ketahuan saat I/O berikutnya gagal (app: "SAVE FAILED"), dan tanpa remount otomatis kartu yang dipasang kembali tetap tak terpakai sampai Settings → remount atau RESET. Pemulihan otomatis saat boot tanpa kartu tetap terbukti (T08 di atas). Tidak ada perubahan kode dibuat |
| T08 hot-plug (`app`, deteksi otomatis) | LULUS (log) | 2026-12-06, log 120 s, tanpa panic/reset: cabut kartu → 2x probe sektor 0 gagal (`sdCommand: no token received`, `Card Failed`, sekitar 650 ms di loop) → `[storage] kartu SD DICABUT` → layar `Message` 'Card removed'. Pasang kembali tanpa RESET → `[storage] kartu SD terdeteksi, mount ulang OK` → `[tasks] 2 tugas dimuat`, `[notes] 1 catatan dimuat` → `Message` 'Card detected'. Tampilan layar hanya disimpulkan dari urutan push/pop `Message` di log dan laporan pengguna 'sudah selesai', tidak diverifikasi dengan foto. Catatan: layar berhenti sekitar 0,65 s saat pencabutan, dan perubahan yang belum tersimpan hilang saat kartu dipasang kembali (data dimuat ulang dari kartu) |

## Tahap 5 — `m5_integration` (T06)

Semua modul terpasang. Biarkan berjalan **≥ 10 menit**, sesekali gerakkan joystick.

| Yang diharapkan |
|---|
| Bar animasi bergerak mulus tanpa artefak |
| `GAGAL` tetap 0, `OK` terus bertambah |
| Event joystick tampil di layar |

| ID | Hasil | Durasi | SD OK / GAGAL | Catatan |
|---|---|---|---|---|
| T06 | LULUS (log) | 651 s | 2544 OK / 0 GAGAL | 2026-12-06. Tanpa reset/panic (1× POWERON dari awal perekaman), SD terlama 342 ms, animasi 25–37 FPS (stabil ±37). Percobaan pertama GAGAL: bug di kode tes (`bar.pushSprite(0,44)` tanpa induk sprite → null-pointer, boot-loop); diperbaiki dengan `pushSprite(lcd,0,44)`. Kehalusan animasi & event joystick di layar belum dikonfirmasi pengguna (tidak ada di log) |

## Tahap 6–7 — `app` (firmware utama)

Kontrol: UP/DOWN = pindah, SELECT (tekan CENTER) atau RIGHT = pilih, LEFT atau tahan CENTER = kembali. Di keyboard layar: arah = pindah tombol, SELECT = tekan tombol, tahan CENTER = batal.

| Langkah | Yang diharapkan |
|---|---|
| Boot | Home: jam `--:--` (belum diatur), `TIME NOT SET`, ringkasan Tasks |
| SELECT | MAIN MENU: Tasks, Calendar, Notes, Alarm, Calculator, Settings |
| Settings → Date & time | Isi `2026-12-07 08:00` → OK; jam di status bar & Home berjalan |
| Tasks → New task | Ketik judul → OK → halaman TASK terbuka |
| Ubah Status/Priority/Category/Deadline | Nilai berubah dan tersimpan |
| RESET board | Tugas masih ada (T07 tingkat aplikasi) |
| Notes → New note | Judul → teks → tampil di halaman baca |
| Cabut SD, RESET | Home: `Tasks: SD card missing`; Tasks menampilkan pesan merah, tanpa crash (T08) |
| Alarm | Pesan "Not available in prototype V1.1" (Calendar dan Calculator sudah ada, lihat bawah) |

Cek di PC: `/RETROPHONE/APPS/TASKS/tasks.json` berisi data sesuai format Bab 6.3.

| Langkah | Hasil | Catatan |
|---|---|---|
| Navigasi dasar (Tahap 6) | LULUS (laporan pengguna; log serial menunjukkan navigasi Menu→Tasks→Detail→Edit tanpa panic) | 2026-12-06, dilaporkan pengguna ("semua berjalan baik"); tanpa panic di log serial. Home, MAIN MENU, Settings → Date & time (jam berjalan), keyboard layar, Calendar/Alarm/Calculator menampilkan pesan "Not available". Boot 4236 ms, heap 248 KB, PSRAM 8158 KB |
| Tasks tersimpan setelah reboot (Tahap 7) | LULUS | 2026-12-06 (terbukti log + isi kartu). Log: `[tasks] simpan 2 tugas: OK` → RESET → `[tasks] 2 tugas dimuat`. Kartu: `tasks.json` 410 B, 2 tugas, JSON valid, kunci id/title/description/priority/category/deadline/status sesuai Bab 6.3. Catatan: catatan "lulus" yang lebih awal (hanya laporan pengguna) ternyata tidak didukung bukti — `tasks.json` belum ada saat itu; sudah diganti dengan hasil ini |
| Notes tersimpan setelah reboot | LULUS | 2026-12-06 (log + isi kartu). Log: `[notes] simpan 1 catatan: OK` (judul) dan lagi (teks) → RESET → `[notes] 1 catatan dimuat`. Kartu: `notes.json` 126 B, JSON valid (id/title/body/updated). `updated` kosong karena jam belum diatur (tanpa RTC, sesuai desain). Catatan lama "BELUM TERBUKTI" diganti hasil ini |
| Pesan error tanpa SD | LULUS | 2026-12-06, dilaporkan pengguna ("Pesan benar"): kartu dicabut + RESET → pesan SD hilang tampil benar di Home/Tasks. Tidak ada log serial untuk tes ini; pemulihan data setelah kartu dipasang kembali tidak dilaporkan secara terpisah |

### Calculator & Calendar (ditambahkan 2026-12-06)

Calculator: arah = pindah tombol, SELECT = tekan, tahan CENTER = keluar. Calendar: UP/DOWN = ±7 hari, LEFT/RIGHT = ±1 hari, SELECT = buka hari; di hari: New event → judul → halaman event (Title, When, Make all-day, Delete). Data: `/RETROPHONE/APPS/CALENDAR/events.json` (`{"events":[{id,date,time,title}]}`).

| Langkah | Hasil | Catatan |
|---|---|---|
| Logika kalkulator + fungsi tanggal (env `selftest`) | LULUS 42/42 | 2026-12-06 di board: hitung kiri-ke-kanan (12+3*2=30), bagi nol → Error, 0.1+0.2=0.3, batas 12 digit, `%`, `+/-`, hapus; weekday (6 Des 2026 = Minggu), tahun kabisat (2024, 2000 ya; 2100 bukan), addDays lintas bulan/tahun/batas, parse tanggal |
| Calculator: tampilan keypad | GAGAL lalu LULUS | Percobaan 1: keypad tidak tergambar (hanya layar `0`; tombol `7` masih bisa ditekan) — tinggi dihitung dari `lv_obj_get_height()` sebelum layout valid. Diperbaiki dengan konstanta tema. Percobaan 2: keypad tampil (laporan pengguna 'Sudah tampil') |
| Calculator: operasi di UI | Belum dilaporkan | Pengguna hanya mengonfirmasi tampilan; `12+3=`, `7/0=` di UI belum dilaporkan. Logikanya sudah lulus di selftest |
| Calendar: grid, navigasi, event | LULUS (laporan pengguna: 'berjalan dengan lancar') | Rincian langkah tidak dilaporkan |
| Calendar: persistensi | LULUS (log) | Setelah reset: `[calendar] 1 event dimuat` pada boot firmware `app` — `events.json` ada di kartu dan terbaca. Isi file tidak dicetak |

### File Manager (ditambahkan 2026-12-06)

MAIN MENU → Files. Daftar: UP/DOWN = pilih, SELECT = buka folder/lihat file, RIGHT = opsi (Info, Rename, Delete), LEFT/tahan CENTER = kembali. Isi `/RETROPHONE/APPS`, `/RETROPHONE/SYSTEM` dan folder inti hanya bisa dilihat (Info).

| Langkah | Hasil | Catatan |
|---|---|---|
| Logika path, proteksi data aplikasi, validasi nama, ukuran, pratinjau (env `selftest`) | LULUS 72/72 | 2026-12-06 di board (30 tes baru + 42 sebelumnya): join/parent/baseName, `/RETROPHONE`, `APPS/*`, `SYSTEM/` dilindungi (tanpa peduli huruf besar/kecil), `APPSX` bukan APPS, nama dengan `/ : \` atau berakhir spasi/titik ditolak, `1.5 KB`/`5.0 MB`/`7.81 GB`, deteksi biner |
| UI: jelajah, lihat file, Info, Rename, Delete, proteksi, biner, kartu dicabut | LULUS (laporan pengguna: 'Semua berjalan baik') | 2026-12-06. **Tanpa bukti log**: rekaman serial berakhir sebelum pengujian, jadi baris `[files] hapus/ganti nama` tidak terekam, dan isi kartu setelahnya tidak diperiksa. Rincian langkah tidak dilaporkan |

### Snake (ditambahkan 2026-12-06)

MAIN MENU → Snake. Arah = belok, SELECT = mulai/jeda/ulang, tahan CENTER = keluar. Papan 23x15 sel, dinding dan badan mematikan, makin cepat tiap makan (200 → 80 ms). Skor tertinggi di `/RETROPHONE/APPS/GAMES/snake.json`.

| Langkah | Hasil | Catatan |
|---|---|---|
| Logika game (env `selftest`) | LULUS 96/96 | 2026-12-06 di board (24 tes Snake baru): posisi awal, maju, belok, putar 180° ditolak, dinding, makan + tumbuh + skor, interval kecepatan, tabrak badan sendiri (U-turn panjang 5), menang (papan 4x2 penuh), makanan tidak pernah di tubuh (200 seed) |
| UI: papan, kontrol, game over, rekor, keluar | LULUS (laporan pengguna: 'Berjalan baik') | 2026-12-06. **Tanpa bukti log**: rekaman serial 300 s tidak mencakup sesi bermain (hanya baris boot), jadi `[snake] simpan skor tertinggi` tidak terekam dan isi `snake.json` tidak diperiksa. Rincian langkah tidak dilaporkan |
