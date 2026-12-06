// Sumber waktu V1.1 (tanpa RTC, Bab 8.4):
//   - Manual: diatur pengguna lewat Settings (hilang saat reboot)
//   - Jaringan: NTP via Wi-Fi bila SSID diisi di /RETROPHONE/SYSTEM/config.json
#pragma once
#include <Arduino.h>

namespace timesvc {

void begin(const char* posixTz);
// Mulai Wi-Fi + sinkronisasi NTP (non-blocking). Abaikan bila ssid kosong.
void startNtp(const char* ssid, const char* password, const char* server);
void loop();

bool valid();             // jam sudah pernah diatur (manual atau NTP)
bool wifiConnected();
const char* sourceText(); // "NTP", "Manual", "Not set"

// Atur waktu lokal secara manual. false bila nilai tidak valid.
bool setLocal(int year, int month, int day, int hour, int minute);

String hhmm();            // "12:45" atau "--:--"
String dateLine();        // "MON, 02 DEC" atau "TIME NOT SET"
String stamp();           // "2026-12-06 14:05" atau "" bila belum valid

// Parse "YYYY-MM-DD HH:MM". true bila format & rentang nilai benar.
bool parseStamp(const String& s, int& y, int& mo, int& d, int& h, int& mi);

}  // namespace timesvc
