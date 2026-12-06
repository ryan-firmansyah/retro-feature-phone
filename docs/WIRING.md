# Wiring — Prototype V1.1 (revisi D-07: ST7789 tanpa CS)

Semua pin berada di **header kiri** ESP32-S3 DevKitC-1. Suplai modul dari pin **3V3** board, GND bersama.

| Perangkat | Pin modul | GPIO | Pin header kiri (urutan dari atas) | Catatan |
|---|---|---|---|---|
| ST7789 | VCC | 3V3 | 1 / 2 | Hanya bila modul mendukung 3,3 V |
| ST7789 | GND | GND | 22 | |
| ST7789 | SCL / SCK | **12** | 18 | SPI2 (FSPI) |
| ST7789 | SDA / MOSI | **11** | 17 | SPI2 (FSPI) |
| ST7789 | RES / RST | **8** | 12 | |
| ST7789 | DC | **9** | 15 | |
| ST7789 | BLK / BL | **7** | 7 | PWM; cek rangkaian BL (R-04) |
| ST7789 | CS | — | — | Tidak ada di modul 7 pin |
| MicroSD | VCC | **5V eksternal** | — | Modul 6 pin ber-AMS1117 + 74LVC125 butuh 5 V (R-02, lihat bawah). Pin 5V board klon ini tidak memberi 5 V yang cukup, jadi pakai sumber 5 V eksternal dengan **GND disatukan ke GND board**. Modul murni 3,3 V pakai 3V3 |
| MicroSD | GND | GND | 22 | |
| MicroSD | SCK | **17** | 10 | SPI3 — **berubah** dari dokumen (12) |
| MicroSD | MOSI | **18** | 11 | SPI3 — **berubah** dari dokumen (11) |
| MicroSD | MISO | **13** | 19 | sama dengan dokumen |
| MicroSD | CS | **14** | 20 | sama dengan dokumen |
| Joystick | UP | **4** | 4 | INPUT_PULLUP, aktif-LOW |
| Joystick | DOWN | **5** | 5 | |
| Joystick | LEFT | **6** | 6 | |
| Joystick | RIGHT | **15** | 8 | |
| Joystick | CENTER | **16** | 9 | |
| Joystick | COM | GND | 22 | |

Urutan header kiri DevKitC-1 (dari ujung antena ke USB): 3V3, 3V3, RST, 4, 5, 6, 7, 15, 16, 17, 18, 8, 3, 46, 9, 10, 11, 12, 13, 14, 5V, GND. Selalu cocokkan dengan silkscreen board fisik — board klon bisa berbeda.

**Catatan VCC MicroSD (R-02, terkonfirmasi 2026-12-06):** dengan VCC ke 3V3, modul SD 6 pin ber-regulator AMS1117 gagal inisialisasi (`APP_OP_COND failed: 1`) karena regulator di papan menurunkan 3,3 V menjadi ±2 V. Modul jenis ini harus diberi VCC **5 V**; IC level shifter 74LVC125 di papan menjaga sinyal MISO ke ESP32 tetap 3,3 V. Pada prototipe ini 5 V diambil dari sumber eksternal (hasil uji 2026-12-06: pin 5V board tidak berfungsi, MISO terkunci LOW; dengan 5 V eksternal kartu siap dalam ±12 ms). Hanya pin VCC modul SD yang ke 5 V; display dan joystick tetap 3,3 V / GND.

GPIO 10 tidak dipakai (sebelumnya CS display). GPIO 3 dan 46 adalah strapping pin: jangan disambungkan.

## Bila kelak memakai modul ST7789 dengan pin CS

Set `TFT_HAS_CS 1` di `include/config.h`. Wiring kembali ke dokumen: CS display ke GPIO 10, SCK/MOSI MicroSD ke GPIO 12/11 (bus bersama).
