// =============================================================================
//  Tahap 3 — Input test / T03
//  Mencatat setiap event joystick ke Serial beserta statistik per tombol.
//  Kriteria: setiap tekanan tunggal menghasilkan TEPAT satu event (tidak ada
//  event ganda akibat bouncing). Auto-repeat ditandai "(repeat)".
//  Ketik 'r' di Serial Monitor untuk reset statistik, 's' untuk ringkasan.
// =============================================================================
#include <Arduino.h>
#include "config.h"
#include "hardware/joystick.h"

using joystick::Key;
using joystick::EventType;

static uint32_t s_count[(int)Key::Count][3];   // [key][type]
static uint32_t s_rawEdges[(int)Key::Count];   // perubahan level mentah (untuk deteksi bounce)
static int s_lastRaw[(int)Key::Count];
static const uint8_t kPins[] = {PIN_JOY_UP, PIN_JOY_DOWN, PIN_JOY_LEFT, PIN_JOY_RIGHT, PIN_JOY_CENTER};

static void printSummary() {
  Serial.println(F("------------- RINGKASAN T03 -------------"));
  Serial.println(F("Tombol  PRESS  SHORT  LONG  RAW-EDGES"));
  for (int k = 0; k < (int)Key::Count; k++) {
    Serial.printf("%-6s  %5lu  %5lu  %4lu  %9lu\n", joystick::keyName((Key)k),
                  (unsigned long)s_count[k][0], (unsigned long)s_count[k][1],
                  (unsigned long)s_count[k][2], (unsigned long)s_rawEdges[k]);
  }
  Serial.println(F("RAW-EDGES/2 jauh lebih besar dari jumlah tekanan = ada bouncing,"));
  Serial.println(F("tetapi event setelah debounce harus tetap satu per tekanan."));
  Serial.println(F("-----------------------------------------"));
}

void setup() {
  Serial.begin(LOG_BAUD);
  delay(1500);
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);

  joystick::begin();
  for (int k = 0; k < (int)Key::Count; k++) s_lastRaw[k] = digitalRead(kPins[k]);

  Serial.println(F("\n=========== T03: JOYSTICK TEST ==========="));
  Serial.printf("Debounce %d ms | long-press %d ms | repeat %d/%d ms\n", JOY_DEBOUNCE_MS,
                JOY_LONGPRESS_MS, JOY_REPEAT_DELAY_MS, JOY_REPEAT_RATE_MS);
  Serial.println(F("Prosedur: tekan tiap arah 10x, CENTER 10x singkat dan 3x lama."));
  Serial.println(F("Ketik 's' = ringkasan, 'r' = reset statistik."));
}

void loop() {
  // Hitung tepi mentah (sebelum debounce) untuk melihat kualitas sakelar.
  for (int k = 0; k < (int)Key::Count; k++) {
    int lv = digitalRead(kPins[k]);
    if (lv != s_lastRaw[k]) { s_lastRaw[k] = lv; s_rawEdges[k]++; }
  }

  joystick::update();
  joystick::Event ev;
  while (joystick::poll(ev)) {
    s_count[(int)ev.key][(int)ev.type]++;
    Serial.printf("[%8lu ms] %-6s %-5s%s\n", (unsigned long)ev.timeMs, joystick::keyName(ev.key),
                  joystick::typeName(ev.type), ev.repeat ? " (repeat)" : "");
  }

  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's') printSummary();
    if (c == 'r') {
      memset(s_count, 0, sizeof(s_count));
      memset(s_rawEdges, 0, sizeof(s_rawEdges));
      Serial.println(F("Statistik direset."));
    }
  }
  delay(1);
}
