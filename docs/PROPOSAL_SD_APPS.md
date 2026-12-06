# Proposal: Aplikasi yang Dimuat dari Kartu SD

**Status: usulan, BELUM dikerjakan.** Ditunda atas permintaan pengguna (2026-12-06). Dokumen ini menyimpan ketiga opsi agar bisa dilanjutkan kapan saja.

## Latar belakang

Saat ini semua aplikasi (Tasks, Notes, Calendar, Calculator, Snake, Files) dikompilasi ke dalam firmware dan berada di flash internal ESP32-S3. Kartu SD hanya menyimpan data. Pertanyaannya: bisakah aplikasi tambahan (game, utilitas) ditambahkan **tanpa kompilasi dan tanpa flash ulang**, cukup dengan menyalin file ke kartu?

Jawabannya: bisa, dengan tiga pendekatan berikut.

## Ringkasan perbandingan

| | Opsi 1: skrip di kartu (Lua) | Opsi 2: kode mesin dari kartu | Opsi 3: launcher firmware dari kartu |
|---|---|---|---|
| Cara kerja | Interpreter di firmware menjalankan `.lua` dari kartu | Memuat file ELF (C++ terkompilasi) ke RAM lalu menjalankannya | Menulis firmware `.bin` penuh dari kartu ke flash lalu reboot |
| Tambah app baru | Salin folder, selesai | Kompilasi khusus tiap app | Kompilasi satu firmware penuh per app |
| Keamanan/stabilitas | Bagus: sandbox, batas langkah dan memori | Buruk: kode berjalan tanpa batasan | Sedang: tiap app firmware penuh |
| Kecepatan | Cukup untuk game sederhana | Penuh | Penuh |
| Kerumitan | Sedang | Tinggi, rapuh | Sedang |
| Keausan flash | Tidak ada | Tidak ada | Ya, tiap ganti app |
| Rekomendasi | **Ya** | Tidak | Hanya untuk update firmware |

## Opsi 1 — Aplikasi skrip (rekomendasi)

Firmware menanam interpreter skrip kecil dan menjalankan app dari kartu.

- **Interpreter:** Lua (±150–200 KB flash, mudah ditanam, sandbox mudah). Alternatif: MicroPython (±400 KB lebih besar), WebAssembly/WAMR atau wasm3 (lebih rumit, bahasa bebas).
- **Struktur di kartu** (usulan):
  ```
  /RETROPHONE/APPS/<nama-app>/app.json    {"name":"Pong","icon":"play","version":1}
  /RETROPHONE/APPS/<nama-app>/main.lua
  ```
  Catatan: folder `/RETROPHONE/APPS` saat ini dilindungi di File Manager (hanya bisa dilihat). Lokasi app skrip perlu diputuskan (mis. `/RETROPHONE/SCRIPTS/` agar bisa dikelola dari perangkat) sebelum dikerjakan.
- **Menu:** saat boot firmware memindai folder app dan menambahkan entri otomatis di MAIN MENU setelah app bawaan.
- **API yang diberikan ke skrip** (sengaja terbatas): `screen.clear/rect/text`, `input.poll()` (UP/DOWN/LEFT/RIGHT/SELECT), `timer.every(ms, fn)`, `storage.read/write` hanya di folder app itu sendiri, `app.exit()`. Skrip **tidak** boleh mengakses GPIO, SPI, Wi-Fi, atau file app lain secara langsung.
- **Sandbox:** batas langkah per detik (hook instruksi) agar skrip macet tidak mengunci perangkat; batas memori (mis. 256 KB heap Lua dari PSRAM); error skrip ditangkap dan ditampilkan sebagai pesan, perangkat tetap hidup; tombol tahan CENTER selalu bisa keluar.
- **Tahapan kerja:**
  1. Integrasi Lua + API dasar (gambar, input, timer) dan satu skrip tes.
  2. Pemindai app + entri menu dinamis + manifest `app.json`.
  3. Sandbox (batas langkah/memori), penanganan error, dan tes otomatis.
  4. App contoh: Snake versi skrip (atau Pong) sebagai bukti.
  5. Dokumentasi API untuk penulis app, serta pengujian di hardware dengan log.
- **Batasan:** cocok untuk game sederhana dan utilitas; tidak untuk grafis berat. Skrip jauh lebih lambat daripada C++.
- **Risiko:** bertambahnya permukaan keamanan (skrip dari kartu adalah kode yang tidak dikenal); mitigasi: API terbatas dan sandbox. Memori: heap internal tersisa ±247 KB saat boot, PSRAM 8 MB bebas dipakai untuk heap Lua.

## Opsi 2 — Memuat kode mesin dari kartu (tidak disarankan)

Memakai pemuat ELF (mis. komponen ELF loader Espressif) untuk memuat modul C++ yang sudah dikompilasi sebagai berkas relokatabel.

- **Kelebihan:** kecepatan penuh, bisa memakai bahasa dan library yang sama.
- **Kekurangan:** perlu toolchain dan skrip build khusus per app; kode berjalan dengan hak penuh (bug atau kode jahat bisa merusak firmware, kartu, atau hardware); kompatibilitas antar-versi firmware rapuh (alamat simbol berubah); dukungan Arduino core 3.x terbatas dan eksperimental.
- **Kapan dipertimbangkan:** hanya bila kecepatan penuh mutlak dibutuhkan dan semua app dibuat oleh pihak tepercaya.

## Opsi 3 — Launcher firmware dari kartu

Kartu menyimpan beberapa file firmware `.bin` lengkap. Launcher menuliskan pilihan ke partisi OTA flash, lalu reboot ke firmware itu.

- **Kelebihan:** tiap app berdiri sendiri dan berjalan sepenuh kecepatan; mekanisme update firmware dari kartu sekaligus tersedia (library `Update`).
- **Kekurangan:** setiap pergantian app menulis flash (aus, ±beberapa detik); tiap app harus menyertakan driver display/input/SD sendiri; data bersama perlu kesepakatan format; partisi OTA terbatas (tabel partisi saat ini `default_16MB.csv` punya dua slot aplikasi).
- **Kapan dipertimbangkan:** untuk fitur **update firmware dari kartu SD** (tanpa kabel USB), bukan untuk app kecil.

## Keputusan yang diperlukan sebelum dikerjakan

1. Opsi mana (rekomendasi: Opsi 1, Lua).
2. Lokasi folder app skrip dan apakah dapat dikelola dari File Manager.
3. Apakah Snake bawaan tetap, atau diganti versi skrip.
4. Apakah update firmware dari kartu (kegunaan Opsi 3) perlu ditambahkan terpisah.
