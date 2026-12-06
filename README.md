# Retro Feature Phone — Firmware Prototype V1.1

Firmware prototipe "feature phone" retro berbasis ESP32-S3 DevKitC-1 (N16R8) + display ST7789 240×240 + joystick 5 arah + MicroSD. Dibuat dengan PlatformIO (pioarduino), LovyanGFX, dan LVGL 9.

> Dokumen spesifikasi asli (Laporan Prototype V1.1, `.docx`) tidak disertakan di repositori ini. Keputusan yang berbeda darinya dicatat di [docs/DEVLOG.md](docs/DEVLOG.md) dan [docs/HANDOVER.md](docs/HANDOVER.md).

## Fitur

Home (jam, ringkasan tugas), **Tasks**, **Notes**, **Calendar**, **Calculator**, **Snake**, **Files** (File Manager kartu SD), **Settings**. Alarm masih placeholder. Data tersimpan sebagai JSON di kartu SD dengan penulisan atomik, dan pencabutan/pemasangan kartu dideteksi otomatis.

## Dokumentasi

- Ringkasan serah-terima (status, perbedaan dari spesifikasi, risiko): [docs/HANDOVER.md](docs/HANDOVER.md)
- Wiring: [docs/WIRING.md](docs/WIRING.md) — **SCK/MOSI MicroSD pindah ke GPIO 17/18** (display tanpa CS); modul SD 6 pin butuh **5 V eksternal**
- Prosedur dan hasil uji per tahap: [docs/TESTING.md](docs/TESTING.md)
- Keputusan teknis: [docs/DEVLOG.md](docs/DEVLOG.md)
- Usulan app skrip dari kartu SD (belum dikerjakan): [docs/PROPOSAL_SD_APPS.md](docs/PROPOSAL_SD_APPS.md)

## Build & upload

Butuh PlatformIO (VS Code extension atau CLI). Sambungkan kabel ke port **UART** board.

```
pio run -e m1_hwcheck -t upload -t monitor      # Tahap 1
pio run -e m2_display -t upload -t monitor      # Tahap 2
pio run -e m3_input -t upload -t monitor        # Tahap 3
pio run -e m4_sd -t upload -t monitor           # Tahap 4
pio run -e m5_integration -t upload -t monitor  # Tahap 5
pio run -e app -t upload -t monitor             # Firmware utama
pio run -e selftest -t upload -t monitor        # Tes logika murni (kalkulator, tanggal, file, Snake)
```

Di VS Code: pilih env di status bar PlatformIO, lalu Upload and Monitor.

Catatan Windows:
- Jalankan `pio` dari **PowerShell** atau terminal VS Code, **bukan Git Bash**. Installer ESP-IDF di pioarduino menolak lingkungan MSys/MinGW, sehingga compiler tidak ditemukan.
- Build pertama tiap env bisa lama (framework ESP-IDF besar). Mengaktifkan *Win32 long paths* mempercepat build (lihat peringatan di log build).

## Kontrol (firmware utama)

| Tombol | Fungsi |
|---|---|
| UP / DOWN | Pindah item |
| CENTER (singkat) / RIGHT | Pilih |
| LEFT / CENTER ditahan | Kembali |
| Home: CENTER/LEFT, RIGHT | Main Menu, Info perangkat |

## Kartu SD

FAT32. Folder `/RETROPHONE/...` dibuat otomatis saat boot. Untuk jam via internet, isi `wifi.ssid` dan `wifi.password` di `/RETROPHONE/SYSTEM/config.json`, lalu restart.

## Lisensi

Belum ada berkas lisensi, sehingga secara bawaan semua hak dipegang pemilik repositori. Library pihak ketiga (LovyanGFX, LVGL, ArduinoJson) diunduh PlatformIO saat build dan memakai lisensinya masing-masing.
