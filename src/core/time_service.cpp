#include "time_service.h"
#include <WiFi.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>

namespace timesvc {

enum class Source : uint8_t { None, Manual, Ntp };
static Source s_source = Source::None;
static bool s_wifiStarted = false;
static String s_tz = "WIB-7";

static void onNtpSync(struct timeval*) {
  s_source = Source::Ntp;
  Serial.println(F("[time] sinkronisasi NTP berhasil"));
}

void begin(const char* posixTz) {
  if (posixTz && *posixTz) s_tz = posixTz;
  setenv("TZ", s_tz.c_str(), 1);
  tzset();
}

void startNtp(const char* ssid, const char* password, const char* server) {
  if (!ssid || !*ssid) {
    Serial.println(F("[time] Wi-Fi tidak dikonfigurasi; waktu diatur manual"));
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  s_wifiStarted = true;
  sntp_set_time_sync_notification_cb(onNtpSync);
  configTzTime(s_tz.c_str(), (server && *server) ? server : "pool.ntp.org", "time.google.com");
  Serial.printf("[time] Wi-Fi '%s' dimulai, menunggu NTP\n", ssid);
}

void loop() {}

bool valid() {
  if (s_source == Source::None) return false;
  return time(nullptr) > 1700000000;  // > Nov 2023
}

bool wifiConnected() { return s_wifiStarted && WiFi.status() == WL_CONNECTED; }

const char* sourceText() {
  switch (s_source) {
    case Source::Ntp: return "NTP";
    case Source::Manual: return "Manual";
    default: return "Not set";
  }
}

static bool rangesOk(int y, int mo, int d, int h, int mi) {
  static const int dim[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (y < 2024 || y > 2099 || mo < 1 || mo > 12 || h < 0 || h > 23 || mi < 0 || mi > 59) return false;
  int maxD = dim[mo - 1];
  if (mo == 2 && !((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) maxD = 28;
  return d >= 1 && d <= maxD;
}

bool setLocal(int y, int mo, int d, int h, int mi) {
  if (!rangesOk(y, mo, d, h, mi)) return false;
  struct tm t = {};
  t.tm_year = y - 1900;
  t.tm_mon = mo - 1;
  t.tm_mday = d;
  t.tm_hour = h;
  t.tm_min = mi;
  t.tm_isdst = -1;
  time_t epoch = mktime(&t);  // memakai TZ lokal
  struct timeval tv = {epoch, 0};
  settimeofday(&tv, nullptr);
  s_source = Source::Manual;
  Serial.printf("[time] diatur manual: %04d-%02d-%02d %02d:%02d\n", y, mo, d, h, mi);
  return true;
}

String hhmm() {
  if (!valid()) return "--:--";
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[8];
  strftime(buf, sizeof(buf), "%H:%M", &t);
  return buf;
}

String dateLine() {
  if (!valid()) return "TIME NOT SET";
  static const char* days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char* months[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                 "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[24];
  snprintf(buf, sizeof(buf), "%s, %02d %s", days[t.tm_wday], t.tm_mday, months[t.tm_mon]);
  return buf;
}

String stamp() {
  if (!valid()) return "";
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[20];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &t);
  return buf;
}

bool parseStamp(const String& s, int& y, int& mo, int& d, int& h, int& mi) {
  String v = s;
  v.trim();
  if (v.length() != 16) return false;
  if (sscanf(v.c_str(), "%4d-%2d-%2d %2d:%2d", &y, &mo, &d, &h, &mi) != 5) return false;
  return rangesOk(y, mo, d, h, mi);
}

}  // namespace timesvc
