# Ringkasan Serah-Terima Proyek — Retro Feature Phone Prototype V1.1

Tanggal: 2026-12-06. Dokumen ini merangkum keadaan proyek: apa yang ada, apa yang terbukti, apa yang berbeda dari dokumen spesifikasi, dan apa yang masih terbuka. Rincian ada di [TESTING.md](TESTING.md) (hasil uji), [DEVLOG.md](DEVLOG.md) (keputusan teknis), dan [WIRING.md](WIRING.md) (pengkabelan).

## 1. Hardware dan firmware

| Komponen | Yang dipakai |
|---|---|
| MCU | ESP32-S3 DevKitC-1 klon, N16R8 (flash 16 MB QIO, PSRAM 8 MB Octal), USB-serial CH343 |
| Display | ST7789 240×240, **modul 7 pin tanpa CS**, SPI2 (SCK 12, MOSI 11, DC 9, RST 8, BL 7) |
| Input | Joystick 5 sakelar digital (UP 4, DOWN 5, LEFT 6, RIGHT 15, CENTER 16), aktif-LOW |
| Penyimpanan | MicroSD 8 GB FAT32, modul 6 pin (AMS1117 + 74LVC125), SPI3 (SCK 17, MOSI 18, MISO 13, CS 14) |
| Toolchain | PlatformIO + pioarduino 55.03.39 (Arduino core 3.3.9, ESP-IDF 5.5), LovyanGFX 1.2.21, LVGL 9.5.0, ArduinoJson 7.x |

Env PlatformIO: `m1_hwcheck`, `m2_display`, `m3_input`, `m4_sd`, `m4_sddiag` (diagnostik SD level rendah), `m5_integration`, `selftest` (tes logika di board), dan `app` (firmware utama, default).

## 2. Fitur firmware utama (`app`)

Home (jam, ringkasan Tasks), Main Menu, **Tasks**, **Calendar**, **Notes**, **Calculator**, **Snake**, **Files** (File Manager), **Settings** (kecerahan, tanggal/jam, penyimpanan, info perangkat). **Alarm** masih placeholder. Data tersimpan di kartu SD dalam JSON dengan penulisan atomik (tulis `.tmp` → verifikasi → ganti) dan file rusak tidak pernah ditimpa. Kartu dicabut/dipasang saat menyala dideteksi otomatis (tiap ±2 s).

## 3. Status pengujian

Kolom "Bukti" menjelaskan seberapa kuat hasilnya. **Log/kartu** = terbukti dari log serial atau isi kartu; **Laporan** = hanya dilaporkan pengguna secara visual, tanpa log.

| Area | Hasil | Bukti |
|---|---|---|
| T01 boot + pin + joystick digital | Lulus | Log |
| T02 display (warna, orientasi, backlight, ±42 FPS) | Lulus | Log + visual pengguna |
| T03 input joystick (debounce, short/long, repeat) | Lulus | Log |
| T04 mount SD (dengan 5 V eksternal) | Lulus | Log + diagnostik SPI mentah |
| T05 baca-tulis 4 KB | Lulus | Log |
| T07 persistensi setelah reset | Lulus | Log |
| T08 tanpa kartu / kartu dicabut-dipasang | Lulus | Log (sebagian: pemulihan hot-plug awalnya hanya tidak langsung; sudah diperbaiki, lihat D-14) |
| T06 integrasi 11 menit | Lulus: 2544 OK, 0 gagal, tanpa reset | Log |
| Tasks dan Notes: simpan + muat ulang setelah reboot | Lulus | Log + isi kartu |
| Calendar: persistensi | Lulus | Log (`1 event dimuat` setelah reset) |
| Hot-plug SD di firmware utama | Lulus | Log |
| Logika murni (kalkulator, tanggal, File Manager, Snake) | **96/96 lulus** | Tes otomatis di board (`selftest`) |
| Navigasi, keyboard layar, Calculator, Calendar, File Manager, Snake (tampilan dan kontrol) | Lulus | **Laporan pengguna** |
| Skor tertinggi Snake tersimpan di kartu | Belum diverifikasi | — |
| Pesan error tanpa SD di UI | Lulus | **Laporan pengguna** |

## 4. Perbedaan dari dokumen spesifikasi

| ID | Perbedaan | Alasan |
|---|---|---|
| D-07 | MicroSD dipindah ke bus SPI3: SCK GPIO 17, MOSI GPIO 18 (dokumen: 12/11 bersama display). GPIO 10 tidak dipakai | Modul display tidak punya pin CS, sehingga tidak bisa berbagi bus dengan SD. Flag `TFT_HAS_CS` di `config.h` mengembalikan desain dokumen bila modul ber-CS dipakai |
| R-02 | **VCC modul SD dari catu 5 V eksternal** (GND disatukan), bukan 3V3 atau pin 5V board | AMS1117 di modul membuat kartu kurang tegangan di 3V3; pin 5V board klon ini tidak berfungsi |
| D-01 | pioarduino (Arduino core 3.x), bukan platform PlatformIO resmi | Platform resmi hanya sampai core 2.0.17 |
| D-13 | Library ArduinoJson ditambahkan | Dibutuhkan untuk JSON Bab 6.2/6.3 |
| D-10 | UI berbahasa Inggris, log/dokumentasi Indonesia | Mengikuti mockup dokumen |
| D-17, D-18 | Menu **Files** dan **Snake** ditambahkan | Atas permintaan pengguna, di luar daftar menu Bab 8.3 |
| — | Calendar dan Calculator dikerjakan di V1.1 | Atas permintaan pengguna; dokumen menyebutnya sasaran bertahap |

## 5. Risiko dan masalah terbuka

1. **Catu SD (prioritas tinggi).** Modul SD masih butuh 5 V eksternal. Solusi permanen: modul SD 3,3 V murni, atau selidiki jumper/dioda 5V board klon.
2. **Satu reset acak tak terjelaskan** (POWERON) saat T03. Tidak muncul lagi di T06 (651 s) maupun di sesi aplikasi, tetapi penyebabnya belum diketahui.
3. **Tidak ada RTC.** Jam hilang tiap reboot; atur ulang lewat Settings atau NTP bila Wi-Fi diisi di `config.json`. Password Wi-Fi tersimpan sebagai teks biasa di kartu.
4. **Hot-plug SD:** layar berhenti ±0,65 s saat pencabutan terdeteksi; perubahan yang belum tersimpan hilang saat kartu dipasang kembali (data dimuat ulang dari kartu).
5. **Banyak hasil UI hanya laporan pengguna** (lihat tabel). Disarankan sesi uji ulang dengan log serial menyala untuk Snake (skor tersimpan), File Manager (hapus/ganti nama), dan Calculator (operasi lewat UI).
6. **Fitur ditunda:** Alarm (butuh buzzer/RTC, V1.3), pencarian dan pengingat Tasks, `theme.json`.

## 6. Cara membangun dan menguji

- Jalankan `pio` dari **PowerShell** atau terminal VS Code, **bukan Git Bash** (installer ESP-IDF menolak MSys). Build pertama bisa 10+ menit.
- Firmware utama: `pio run -e app -t upload`. Tes logika murni: `pio run -e selftest -t upload`, buka serial 115200, hasil di baris `HASIL: N PASS, 0 FAIL`.
- Tes SD: `m4_sd` (juga mencetak isi `tasks.json`, `notes.json`, `events.json`, `settings.json`, dan pohon `/RETROPHONE`) dan `m4_sddiag` (CMD0/CMD8/ACMD41 mentah).

## 7. Langkah berikut yang disarankan

1. Selesaikan catu SD permanen (risiko 1).
2. Jalankan ulang uji UI dengan log serial untuk menutup celah bukti (risiko 5).
3. Pertimbangkan app skrip dari kartu SD — proposal lengkap tiga opsi di [PROPOSAL_SD_APPS.md](PROPOSAL_SD_APPS.md).
4. Tahap hardware berikutnya sesuai dokumen: RTC (V1.3) dan baterai/battery gauge (V1.4); GPIO 1, 2, dan 10 masih bebas untuk ADC.
