# DEVLOG — Retro Feature Phone V1.1

Catatan keputusan teknis dan status validasi. Spesifikasi dasar: `Laporan_Retro_Feature_Phone_Prototype_V1_1.docx`.

## 2026-12-06 — Sesi 1: Review dokumen & persiapan proyek

### Validasi GPIO (pinout ESP32-S3 DevKitC-1 vs Bab 5)

| Cek | Hasil |
|---|---|
| Semua pin (4–16) ada di header kiri DevKitC-1 | OK |
| Strapping pin (0, 3, 45, 46) | Tidak dipakai — OK |
| Flash/PSRAM (26–32; 33–37 untuk Octal PSRAM N16R8) | Tidak dipakai — OK |
| USB (19/20), UART0 (43/44) | Tidak dipakai — OK |
| SPI display di pin IO_MUX FSPI (CLK 12, MOSI 11) | OK — display bisa 40 MHz+ |
| GPIO 15/16 (XTAL_32K) | Aman selama kristal 32 kHz eksternal tidak diaktifkan |
| GPIO 8/9 (default SDA/SCL Arduino) | Dipakai TFT RST/DC. Catatan untuk RTC I2C (V1.3): pakai pin lain |
| Sisa ADC1 untuk battery gauge (V1.4) | GPIO 1, 2 (dan 10 setelah D-07) |

### Risiko hardware

- **R-01 (kritis) — TERKONFIRMASI:** modul ST7789 yang dipakai tidak punya pin CS (info pengguna). Ditangani oleh D-07.
- **R-02 (TERKONFIRMASI 2026-12-06):** modul MicroSD adalah tipe 6 pin ber-AMS1117 + 74LVC125 dan butuh VCC 5 V. Dengan VCC 3V3 kartu merespons CMD0/CMD8 tetapi ACMD41 tak pernah selesai (tegangan kartu kurang). Pin 5V pada board klon ini tidak memberi 5 V yang cukup (MISO terkunci LOW); dengan 5 V dari sumber eksternal (GND bersama) kartu siap dalam ±12 ms. Konsekuensi: prototipe memerlukan catu 5 V eksternal untuk modul SD; perlu dicari penyebab pin 5V board (jumper/dioda) atau memakai modul SD 3,3 V murni.
- **R-03:** tipe joystick (5 sakelar digital atau resistor ladder) belum diverifikasi — diuji di Tahap 1.
- **R-04:** rangkaian backlight (BL) modul belum diketahui — diuji di Tahap 2.

### Keputusan

- **D-01 Toolchain:** PlatformIO + pioarduino 55.03.39 (Arduino core 3.3.9, ESP-IDF 5.5). Platform resmi PlatformIO hanya sampai core 2.0.17 dan tidak diperbarui. *Efek samping instalasi:* pioarduino mengganti paket PlatformIO Core di `~/.platformio/penv` menjadi fork `pioarduino` 6.2.0 (kompatibel; perintah `pio` tetap sama).
  *Temuan:* `pio` yang dijalankan dari Git Bash gagal (`idf_tools.py: MSys/Mingw is not supported`, compiler `xtensa-esp32s3-elf-g++` tidak ditemukan). Dari PowerShell berhasil.
- **D-02 Driver display:** LovyanGFX 1.2.21 (bukan TFT_eSPI). Konfigurasi di kode, mendukung bus bersama, dipelihara untuk core 3.x. Hanya satu driver display yang dipakai.
- **D-03 GUI:** LVGL 9.5.0. Buffer gambar 2 × (240 × 40) px di SRAM internal DMA-capable; objek LVGL memakai `malloc` (boleh di PSRAM).
- **D-04 Urutan init SPI:** CS MicroSD di-set HIGH sebelum perangkat SPI apa pun diinisialisasi. Semua akses LVGL, display, dan SD dilakukan dari `loop()` (satu task) — tidak perlu mutex.
- **D-05 Penamaan pin:** prefiks `PIN_`; nomor GPIO tidak berubah kecuali D-07.
- **D-06 Library ditambahkan per milestone**, dan tiap tahap uji punya env PlatformIO sendiri (`m1_hwcheck` … `m5_integration`, `app`).
- **D-07 (disetujui pengguna) MicroSD pindah ke SPI3:** display tanpa CS akan membaca semua trafik di bus, sehingga tidak bisa berbagi bus dengan SD. Display tetap di SPI2 (SCK 12, MOSI 11, tanpa CS, SPI mode 3). MicroSD ke SPI3: **SCK 17, MOSI 18**, MISO 13 dan CS 14 tetap. GPIO 10 bebas. Opsi `TFT_HAS_CS 1` di `config.h` mengembalikan rancangan dokumen.
- **D-08 (disetujui pengguna) Input teks:** keyboard layar LVGL dinavigasi joystick. Input tanggal/jam memakai keyboard angka khusus (`0-9 - : spasi`).
- **D-09 Pemetaan tombol:** UP/DOWN = pindah fokus; SELECT (CENTER singkat) atau RIGHT = pilih; LEFT atau CENTER ditahan 700 ms = BACK. Arah ditahan → auto-repeat (450 ms lalu tiap 130 ms). Di keyboard layar, LEFT/RIGHT memindah tombol, jadi BACK hanya lewat tahan CENTER.
- **D-10 Bahasa UI:** Inggris, mengikuti mockup dokumen (Bab 8.2/8.3: "MAIN MENU", "Tasks: 03 Pending"). Log Serial dan dokumentasi berbahasa Indonesia.
- **D-11 Penyimpanan aman (Bab 6.4):** `storage::writeJson` menulis `file.tmp` → membaca ulang & membandingkan → `file`→`file.bak` → `file.tmp`→`file` → hapus `.bak`. Saat baca, bila `file` hilang tetapi `.bak` ada (listrik putus di tengah penggantian), `.bak` dipulihkan otomatis. File JSON yang rusak **tidak** ditimpa: aplikasi masuk mode baca-saja dan menampilkan pesan.
- **D-12 Sumber waktu (tanpa RTC):** manual lewat Settings (hilang saat reboot) atau NTP bila `wifi.ssid` diisi di `/RETROPHONE/SYSTEM/config.json`. Zona waktu default `WIB-7` (UTC+7). Password Wi-Fi tersimpan sebagai teks biasa di kartu SD — catatan keamanan untuk versi berikutnya.
- **D-13 Library tambahan:** ArduinoJson 7.x untuk format JSON (Bab 6.2/6.3). Tidak ada di tabel Bab 7.1, tetapi dibutuhkan untuk membaca/menulis JSON dengan aman.

### Lingkup yang dikerjakan vs ditunda

| Fitur | Status |
|---|---|
| Tahap 1–5: firmware uji per komponen | Selesai, **diuji di hardware** (lihat TESTING.md) |
| Tahap 6: Home, Main Menu, Settings, Device info, navigasi | Selesai, diuji (laporan pengguna + log) |
| Tahap 7: Tasks (buat, status, prioritas, kategori, deadline, catatan, hapus, filter) | Selesai; penyimpanan + muat ulang setelah reboot terbukti (log + isi kartu) |
| Tahap 7: Notes (buat, baca, edit, ganti judul, hapus) | Selesai; penyimpanan + muat ulang setelah reboot terbukti (log + isi kartu) |
| Tasks: pencarian, pengingat deadline | Ditunda (pengingat butuh sumber waktu andal/RTC V1.3) |
| Calendar, Calculator | Selesai (D-16) |
| Alarm | Placeholder "Not available in prototype V1.1" (butuh buzzer/RTC, di luar V1.1) |
| File Manager, Snake | Ditambahkan atas permintaan pengguna (D-17, D-18) |
| Deteksi cabut/pasang kartu SD otomatis | Selesai (D-14) |
| `theme.json` | Ditunda — palet saat ini di `ui/theme/theme.h` |

### Hasil kompilasi (2026-12-06, pioarduino 55.03.39 / core 3.3.9)

| Env | Status | RAM | Flash |
|---|---|---|---|
| m1_hwcheck | SUCCESS | 22,5 KB | 337 KB |
| m2_display | SUCCESS | — | — |
| m3_input | SUCCESS | — | — |
| m4_sd | SUCCESS | — | — |
| m5_integration | SUCCESS | — | — |
| app | SUCCESS | 50,2 KB (15,3%) | 1,60 MB (24,5%) |

Build memakai library ESP-IDF varian `qio_opi` (`CONFIG_SPIRAM_MODE_OCT=1`), sesuai N16R8. Image dibuat dengan `--flash-size 16MB`.

*Catatan:* tabel kompilasi di atas adalah ukuran awal (sebelum Calendar, Calculator, File Manager, Snake). Kompilasi sukses tidak membuktikan perilaku hardware; hasil uji hardware yang sebenarnya ada di `docs/TESTING.md`.

Perilaku LVGL yang diverifikasi dari source 9.5.0 (bukan dari hardware): keypad indev mengirim arah ke buttonmatrix (navigasi keyboard layar), tombol `✕`/`⌨` memicu `LV_EVENT_CANCEL`, `✓` memicu `LV_EVENT_READY` ke keyboard dan textarea.

### Build di VS Code (2026-12-06)

- Folder `RetroFeaturePhone` ditandai *Trusted* di VS Code (izin pengguna). Tanpa ini PlatformIO nonaktif (Restricted Mode).
- Saat pertama dibuka, ekstensi PlatformIO IDE meng-upgrade Core otomatis (`platformio upgrade --dev`). Build berikutnya memasang ulang paket `pioarduino`, sehingga sekarang keduanya terpasang di penv (`platformio 6.2.0`, `pioarduino 6.2.0.post1`). Build tetap berjalan.
- `m1_hwcheck` → Build dari panel PlatformIO: **SUCCESS** (171 s, rebuild penuh framework).
- Pemilih task global (tombol ✓ di status bar) sempat macet di "Activating task providers". Menjalankan Build dari panel Project Tasks berhasil.
- Upload belum bisa: tidak ada board ESP32-S3 yang terdeteksi (tidak ada port COM / perangkat USB CP210x, CH340, atau 303A).

### Struktur kode

```
include/config.h, lv_conf.h
src/main.cpp                      firmware utama (env app)
src/hardware/                     display (LovyanGFX), joystick, microsd
src/core/                         input_manager, screen_manager, app_manager,
                                  storage_manager, settings, time_service
src/ui/                           lvgl_port, theme/, components/widgets, screens/
src/apps/                         home/, tasks/, notes/, calendar/, calculator/, files/, snake/
src/tests/                        m1..m5, m4_sddiag, selftest (tidak ikut env app)
```

## 2026-12-06 - D-14: deteksi hot-plug MicroSD

- **Masalah:** pencabutan kartu tidak terlihat selagi status mount 'terpasang' (baru ketahuan saat I/O gagal), dan kartu yang dipasang kembali tidak dipakai tanpa remount manual.
- **Keputusan:** `microsd::poll()` dipanggil dari loop utama lewat `storage::poll()`. Terpasang: tiap 2 s baca sektor 0 (`SD.readRAW`, cek tanda 0x55AA), gagal 2x -> Removed (`SD.end()`). Tidak ada kartu: tiap 3 s CMD0 SPI mentah (<1 ms); bila R1=0x01 -> mount ulang otomatis -> Inserted. Hanya status NoCard yang dicoba otomatis; filesystem tidak valid tetap manual (Settings > Storage > Remount) agar tidak berulang tanpa henti.
- **Reaksi UI (main.cpp):** Removed -> status bar + pesan 'Card removed'. Inserted -> `settings::load()`, `tasks::store().load()`, `notes::store().load()` + pesan 'Card detected. Data reloaded.'
- **Kompromi:** data yang belum tersimpan hilang saat kartu dipasang (dimuat ulang dari kartu, supaya kartu pengganti tidak tertimpa data kartu lama); teks SAVE FAILED sudah disesuaikan. Layar berhenti sekitar 0,65 s sekali saat pencabutan terdeteksi.

## 2026-12-06 - D-15: indikator tombol pada keyboard layar

- **Masalah:** pengguna tidak bisa melihat tombol (huruf/angka) mana yang sedang dipilih; warna fokus bawaan tema LVGL terlalu samar di layar 240x240.
- **Perbaikan (`common_screens.cpp`, `TextEditScreen`):** tombol terpilih berlatar aksen + bingkai putih 3 px (gaya dipasang untuk state FOCUS_KEY/FOCUSED/EDITED/PRESSED setelah gaya tema), tombol lain gelap berbingkai tipis; footer menampilkan nama tombol terpilih (`Key: [ 5 ]   |   Hold = cancel`, nama khusus: Backspace, OK (done), Cancel, Cursor left/right, Space, Enter) lewat timer LVGL 80 ms; font keyboard tanggal 20 pt, keyboard teks 14 pt.
- **Verifikasi:** pengguna mengonfirmasi tombol terpilih sudah jelas ('Sudah jelas'); log serial 150 s tanpa panic/reset. Keyboard tanggal vs huruf tidak dipisahkan dalam laporan pengguna.

## 2026-12-06 - D-16: aplikasi Calculator dan Calendar

- **Calculator** (`apps/calculator/`): mesin `calc_engine.h` (tanpa LVGL; hitung kiri-ke-kanan ala kalkulator saku; maks 12 digit; bagi nol/overflow = Error) + layar dengan `lv_buttonmatrix` 4x5 memakai gaya tombol bersama `ui::applyKeypadStyle`. Mode input Edit (arah diteruskan ke LVGL).
- **Calendar** (`apps/calendar/`): `calendar_date.h` (fungsi tanggal murni; minggu mulai Senin; tahun 2000-2099), `calendar_store` (events.json: id, date, time, title; penulisan atomik + file rusak tidak ditimpa, sama seperti Notes), grid bulan buatan sendiri (42 sel, hari ini berbingkai, titik kuning = ada event, akhir pekan merah), layar Day dan Event. Tanggal awal = hari ini bila jam valid, selain itu tanggal build (`__DATE__`).
- **Keputusan:** hanya satu waktu per event ('HH:MM' atau sepanjang hari); tanpa pengulangan, durasi, atau pengingat. Alarm tetap placeholder. Data Calendar ikut dimuat ulang saat kartu SD dipasang kembali (D-14).
- **Pengujian:** env `selftest` menjalankan 42 pemeriksaan logika di board (semua lulus). Bug ditemukan pengguna: keypad tak tergambar karena tinggi dari `lv_obj_get_height()` sebelum layout valid (pola yang sama pernah dihindari di TextEditScreen dengan `lv_obj_update_layout`); diganti konstanta tema.

## 2026-12-06 - D-17: File Manager

- **Menu:** entri baru 'Files' di MAIN MENU (di atas Settings). Ini menambah item di luar daftar menu Bab 8.3 dokumen; dibuat atas permintaan pengguna.
- **Arsitektur:** semua operasi berkas lewat `storage_manager` (`listDir`, `statEntry`, `preview`, `removeEntry`, `renameEntry`, `FsResult`); fungsi murni di `core/file_utils.h` (join/parent, `isProtected`, `validName`, `formatSize`, `sanitizePreview`) agar bisa diuji. UI di `apps/files/` (FilesScreen, FileViewScreen, ActionsScreen).
- **Keselamatan:** folder inti dan seluruh isi `/RETROPHONE/APPS` dan `/RETROPHONE/SYSTEM` ditolak untuk hapus/ganti nama di lapisan storage (bukan hanya disembunyikan di UI). Hapus hanya file atau folder kosong dengan konfirmasi. Tanpa copy/pindah (tidak ada papan klip dengan joystick). Daftar maksimal 100 entri per folder; pratinjau teks maksimal 4 KB; byte non-ASCII ditampilkan '?' karena font tidak memuatnya.
- **Kartu dicabut saat File Manager terbuka:** setiap halaman memanggil `popToRoot()` di `onResume` bila kartu tidak tersedia (pesan 'Card removed' dari D-14).

## 2026-12-06 - D-18: game Snake

- **Menu:** entri 'Snake' di MAIN MENU (di atas Files). Di luar daftar menu Bab 8.3; dibuat atas permintaan pengguna.
- **Desain:** `snake_engine.h` (logika murni, RNG xorshift32 deterministik, bisa diuji), `snake_app.cpp` (UI). Papan 23x15 sel x 10 px digambar ke `lv_canvas` (buffer RGB565 dari `lv_draw_buf_create`, ±69 KB) dengan penggambaran diferensial: hanya kepala lama, kepala baru, ekor yang dihapus, dan makanan yang digambar ulang tiap langkah. Langkah dijalankan `lv_timer` (200 ms, turun 6 ms per poin sampai 80 ms). Antrean belok maksimal 2 agar dua tekanan cepat tidak membalik arah.
- **Aturan:** dinding mematikan (gaya Nokia klasik); tanpa mode lain. Skor tertinggi disimpan ke `/RETROPHONE/APPS/GAMES/snake.json` hanya saat rekor baru (tidak menulis tiap frame, sesuai Bab 6.4); folder `GAMES` ditambahkan ke struktur otomatis dan ikut dilindungi di File Manager.
