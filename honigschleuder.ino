// =====================================================================
// Honigschleuder Steuerung - Display UI
// Version: 0.8.0 (DHT22: Temperatur und Luftfeuchte in der Fusszeile)
// =====================================================================

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <lvgl.h>
#include <Preferences.h>
#include <DHT.h>          // Bibliothek "DHT sensor library" (Adafruit)

// Eigene Konfigurationsdateien einbinden
#include "farben.h"
#include "programme.h"

#define FW_VERSION "0.8.0"

// --- DISPLAY PINS (ESP32-S3) ---
#define TFT_CS   10
#define TFT_RST   9
#define TFT_DC    8
#define TFT_MOSI 11
#define TFT_SCK  12
#define TFT_MISO 13

#define SCREEN_W 320
#define SCREEN_H 240

// Hardware-SPI fuer schnellen Bildaufbau
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
uint32_t draw_buf[SCREEN_W * SCREEN_H / 4 / 2];

// --- TASTER PINS ---
const int PIN_BTN_PROG  = 4;  // Gelb: Programm / Auswahl / Tempo
const int PIN_BTN_START = 5;  // Gruen: Start / Pause / Untermenue / Seite Runter
const int PIN_BTN_STOPP = 6;  // Rot:  Stopp / Zurueck / Seite Hoch

// --- BUZZER (passiver Piezo gegen GND) ---
const int PIN_BUZZER = 7;

// --- Temperatur-/Feuchtesensor DHT22 (Datenleitung) ---
const int PIN_DHT = 15;

FarbSchema aktFarben;

// --- ZUSTAENDE ---
bool splashAktiv = true;
unsigned long splashStartMillis = 0;

int ausgewaehlterModus = 0;
bool laeuft = false;
bool pausiert = false;

int aktuellerSchritt = 0;
unsigned long schrittStartMillis = 0;
unsigned long pauseRestSek = 0;      // Restzeit der Phase in Sekunden (Anzeige waehrend der Pause)
unsigned long pauseStartMillis = 0;  // Zeitpunkt, an dem die Pause begonnen hat

// Manueller Modus & Untermenue
bool manuellUntermenue = false;
int manuellVorwahlRichtung = 1;   // 1 = Rechts, -1 = Links
int manuellStufenIndex = 0;       // Startet bei 30 %
int manuellAktivRichtung = 0;     // 0 = Stopp, 1 = Rechts, -1 = Links
int manuellTimerIdx = 0;          // Index in manuellTimerSekunden (0 s = AUS)
bool manuellMitTimer = false;     // Timer fuer den aktuellen Lauf aktiv
unsigned long manuellTimerEnde = 0; // millis()-Zeitpunkt, an dem der Timer ablaeuft
int manuellWunschIdx = -1;        // gewuenschte Tempo-Stufe waehrend des Countdowns (-1 = keine)
unsigned long manuellWunschEnde = 0; // millis()-Zeitpunkt, an dem die Wunschstufe uebernommen wird
unsigned long manuellStartMillis = 0; // millis()-Zeitpunkt des Starts (fuer die Laufzeit)

// Auslauf nach Stopp (Anzeige AUSLAUF, danach BEREIT + Ton)
bool auslaufAktiv = false;
unsigned long auslaufEnde = 0;    // millis()-Zeitpunkt, an dem der Auslauf endet

// SETUP-Menue (Menuepunkt 6)
const int SETUP_ZEILEN = 4;
bool setupUntermenue = false;
int setupZeile = 0;
bool tonTaste = true;             // Ton beim Tastendruck
bool tonEnde  = true;             // Ton am Programmende / Timer-Ende
bool sensorAktiv = false;         // DHT22 vorhanden: Temperatur und Feuchte anzeigen

// Programm-Info Scroll-Position (Seitenweise: 8 Zeilen pro Seite)
const int INFO_SEITEN_ZEILEN = 8;
int infoScrollZeile = 0;
int infoGesamtZeilen = 0;

// Taster: saubere Flanken-Erkennung + Entprellung, gemeinsam fuer alle 3 Taster
// (Entprellzeit ENTPRELL_MS steht in programme.h)
struct Taster {
  int pin;
  bool zuletzt;               // Zustand im vorigen Durchlauf
  unsigned long entprellt;    // Zeitpunkt der letzten Flanke (Druck oder Loslassen)
  unsigned long druckStart;   // Zeitpunkt des letzten akzeptierten Drucks
  bool gedrueckt;             // neuer, entprellter Druck in diesem Durchlauf
  bool losgelassen;           // Taste wurde in diesem Durchlauf losgelassen
  bool unten;                 // Taste ist gerade gedrueckt (LOW)
};
Taster tasterGelb  = { PIN_BTN_PROG,  HIGH, 0, 0, false, false, false };
Taster tasterGruen = { PIN_BTN_START, HIGH, 0, 0, false, false, false };
Taster tasterRot   = { PIN_BTN_STOPP, HIGH, 0, 0, false, false, false };

// Langer Druck auf Gelb (Timer-Vorwahl im Handbetrieb)
const unsigned long LANG_DRUCK_MS = 600;
bool gelbVerzoegert = false;      // Kurzer Druck wird erst beim Loslassen ausgewertet
bool gelbLang = false;            // Langer Druck wurde bereits ausgeloest

// --- LVGL OBJEKTE ---
lv_obj_t *scr;
lv_obj_t *header;
lv_obj_t *lbl_modus;
lv_obj_t *lbl_schritt_info;

// Tacho links + Phasenzeit darunter
lv_obj_t *arc_speed;
lv_obj_t *lbl_speed;
lv_obj_t *lbl_speed_sub;
lv_obj_t *lbl_gauge_phasezeit;

// Kacheln rechts
lv_obj_t *card_status;
lv_obj_t *lbl_status;
lv_obj_t *lbl_pfeil;
lv_obj_t *lbl_richtung;

lv_obj_t *card_zeit;
lv_obj_t *lbl_zeit_titel;
lv_obj_t *lbl_zeit;
lv_obj_t *lbl_gesamt_zeit;

// Programm-Info Ansicht (Menuepunkt 5)
lv_obj_t *card_info;
lv_obj_t *lbl_info_text;

// SETUP Ansicht (Menuepunkt 6)
lv_obj_t *card_setup;
lv_obj_t *setup_row[SETUP_ZEILEN];
lv_obj_t *setup_name[SETUP_ZEILEN];
lv_obj_t *setup_wert[SETUP_ZEILEN];

// Fortschrittsbalken & Softkeys
lv_obj_t *bar_progress;
lv_obj_t *lbl_sensor_temp;   // Fusszeile: Temperatur
lv_obj_t *lbl_sensor_hum;    // Fusszeile: Luftfeuchte
lv_obj_t *btn_ui_gelb;
lv_obj_t *lbl_ui_gelb;
lv_obj_t *btn_ui_gruen;
lv_obj_t *lbl_ui_gruen;
lv_obj_t *btn_ui_rot;
lv_obj_t *lbl_ui_rot;

// Startbildschirm (Splash-Overlay mit generierter Waben-Grafik)
lv_obj_t *splash_panel;
uint16_t waben_img_buf[96 * 84];
lv_image_dsc_t waben_img_dsc;

// =====================================================================
// BUZZER (passiver Piezo) - nicht-blockierend ueber kleine Ton-Warteschlange
// =====================================================================
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define BUZZER_CORE3 1
#else
  #define BUZZER_KANAL 0
#endif

// Tonhoehen in Hz (passiver Piezo: tiefe Toene klingen leiser, ca. 2-4 kHz sind am lautesten)
const uint16_t TON_BEREIT_HZ     = 2600;   // 3x Piepen bei BEREIT
const uint16_t TON_START_TIEF_HZ = 1800;   // Doppelton Start / Stopp
const uint16_t TON_START_HOCH_HZ = 2400;
const uint16_t TON_ABBRUCH_HZ    = 1200;   // langer tiefer Ton bei Abbruch mit Rot

struct BuzzerNote {
  uint16_t freq;   // Hz, 0 = Pause
  uint16_t ms;     // Dauer in Millisekunden
};

const int BUZZER_QUEUE_MAX = 12;
BuzzerNote buzzerQueue[BUZZER_QUEUE_MAX];
int buzzerKopf = 0;
int buzzerAnzahl = 0;
bool buzzerSpielt = false;
unsigned long buzzerNoteEnde = 0;

void buzzerTon(uint16_t freq) {
#ifdef BUZZER_CORE3
  tone(PIN_BUZZER, freq);
#else
  ledcWriteTone(BUZZER_KANAL, freq);
#endif
}

void buzzerStill() {
#ifdef BUZZER_CORE3
  noTone(PIN_BUZZER);
#else
  ledcWriteTone(BUZZER_KANAL, 0);
#endif
}

void initBuzzer() {
  pinMode(PIN_BUZZER, OUTPUT);
#ifndef BUZZER_CORE3
  ledcSetup(BUZZER_KANAL, 2000, 8);
  ledcAttachPin(PIN_BUZZER, BUZZER_KANAL);
#endif
  buzzerStill();
}

void buzzerPush(uint16_t freq, uint16_t ms) {
  if (buzzerAnzahl >= BUZZER_QUEUE_MAX) return;
  BuzzerNote n = { freq, ms };
  buzzerQueue[(buzzerKopf + buzzerAnzahl) % BUZZER_QUEUE_MAX] = n;
  buzzerAnzahl++;
}

// Muss in jedem loop()-Durchlauf aufgerufen werden
void buzzerUpdate() {
  unsigned long jetzt = millis();
  if (buzzerSpielt && (long)(jetzt - buzzerNoteEnde) >= 0) {
    buzzerStill();
    buzzerSpielt = false;
  }
  if (!buzzerSpielt && buzzerAnzahl > 0) {
    BuzzerNote n = buzzerQueue[buzzerKopf];
    buzzerKopf = (buzzerKopf + 1) % BUZZER_QUEUE_MAX;
    buzzerAnzahl--;
    if (n.freq > 0) buzzerTon(n.freq); else buzzerStill();
    buzzerNoteEnde = jetzt + n.ms;
    buzzerSpielt = true;
  }
}

// Kurzer Klick bei jedem Tastendruck (Setup: "Ton Tastendruck")
void tastenKlick() {
  if (tonTaste) buzzerPush(2400, 30);
}

// 3x Piepsen bei BEREIT nach jedem Stopp (Setup: "Ton Programmende")
void endeSignal() {
  if (!tonEnde) return;
  for (int i = 0; i < 3; i++) {
    buzzerPush(TON_BEREIT_HZ, 250);
    if (i < 2) buzzerPush(0, 150);
  }
}

// Verwirft noch wartende Toene (z. B. den Tastenklick), damit ein Signal sofort startet
void buzzerLoeschen() {
  buzzerAnzahl = 0;
  buzzerKopf = 0;
  if (buzzerSpielt) {
    buzzerStill();
    buzzerSpielt = false;
  }
}

// Start des Programms bzw. des Handbetriebs: aufsteigender Doppelton (Setup: "Ton Tastendruck")
void startSignal() {
  if (!tonTaste) return;
  buzzerLoeschen();
  buzzerPush(TON_START_TIEF_HZ, 100);
  buzzerPush(0, 30);
  buzzerPush(TON_START_HOCH_HZ, 140);
}

// Beginn des Auslaufs (Setup: "Ton Programmende")
//   regulaeres Ende (Programm/Timer): fallender Doppelton
//   Abbruch mit Rot: ein langer, tiefer Ton
void stoppSignal(bool regulaer) {
  if (!tonEnde) return;
  buzzerLoeschen();
  if (regulaer) {
    buzzerPush(TON_START_HOCH_HZ, 100);
    buzzerPush(0, 30);
    buzzerPush(TON_START_TIEF_HZ, 140);
  } else {
    buzzerPush(TON_ABBRUCH_HZ, 600);
  }
}

// Tempo wurde nach dem Countdown uebernommen: Doppelklick (Setup: "Ton Tastendruck")
void tempoSignal() {
  if (!tonTaste) return;
  buzzerPush(2400, 30);
  buzzerPush(0, 70);
  buzzerPush(2400, 30);
}

// =====================================================================
// EINSTELLUNGEN (dauerhaft im Flash gespeichert)
// =====================================================================
Preferences prefs;

void ladeEinstellungen() {
  prefs.begin("schleuder", false);
  farbKonzept = prefs.getUChar("farbe", 1);
  tonTaste = prefs.getBool("tonTaste", true);
  tonEnde = prefs.getBool("tonEnde", true);
  sensorAktiv = prefs.getBool("dht", false);
  prefs.end();
  if (farbKonzept != 1 && farbKonzept != 2) farbKonzept = 1;
}

void speichereEinstellungen() {
  prefs.begin("schleuder", false);
  prefs.putUChar("farbe", (uint8_t)farbKonzept);
  prefs.putBool("tonTaste", tonTaste);
  prefs.putBool("tonEnde", tonEnde);
  prefs.putBool("dht", sensorAktiv);
  prefs.end();
}

void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  tft.drawRGBBitmap(area->x1, area->y1, (uint16_t *)px_map, w, h);
  lv_display_flush_ready(disp);
}

// Zeichnet ein Sechseck (Honigwabe) in den RGB565-Bildpuffer
void zeichneWabeInBuffer(uint16_t *buf, int bufW, int bufH, int cx, int cy, int r, uint16_t colFill, uint16_t colBorder) {
  for (int y = cy - r; y <= cy + r; y++) {
    for (int x = cx - r; x <= cx + r; x++) {
      if (x < 0 || x >= bufW || y < 0 || y >= bufH) continue;
      float dx = abs(x - cx);
      float dy = abs(y - cy);
      float d = max(dx * 0.866025f + dy * 0.5f, dy);
      if (d <= r - 2.0f) {
        buf[y * bufW + x] = colFill;
      } else if (d <= r) {
        buf[y * bufW + x] = colBorder;
      }
    }
  }
}

// Generiert das Startbild (Honigwaben-Grafik) direkt beim Start im Speicher
void generiereWabenLogo() {
  const int W = 96;
  const int H = 84;
  uint16_t bgCol     = 0x1082; // Dunkles Anthrazit (#111827 in RGB565)
  uint16_t goldHell  = 0xFD84; // Leuchtendes Honiggelb (#FACC15)
  uint16_t goldWarm  = 0xEC80; // Warmes Bernstein (#E09F1F)
  uint16_t goldDunk  = 0xB3A0; // Dunkler Honig (#B45309)
  uint16_t randCol   = 0xFEF0; // Heller Glanzrand

  for (int i = 0; i < W * H; i++) {
    waben_img_buf[i] = bgCol;
  }

  int r = 15;
  zeichneWabeInBuffer(waben_img_buf, W, H, 48, 42, r, goldHell, randCol);
  zeichneWabeInBuffer(waben_img_buf, W, H, 48, 15, r, goldWarm, randCol);
  zeichneWabeInBuffer(waben_img_buf, W, H, 48, 69, r, goldDunk, randCol);
  zeichneWabeInBuffer(waben_img_buf, W, H, 24, 28, r, goldWarm, randCol);
  zeichneWabeInBuffer(waben_img_buf, W, H, 72, 28, r, goldHell, randCol);
  zeichneWabeInBuffer(waben_img_buf, W, H, 24, 56, r, goldDunk, randCol);
  zeichneWabeInBuffer(waben_img_buf, W, H, 72, 56, r, goldWarm, randCol);

  waben_img_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
  waben_img_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
  waben_img_dsc.header.w = W;
  waben_img_dsc.header.h = H;
  waben_img_dsc.header.stride = W * 2;
  waben_img_dsc.data_size = sizeof(waben_img_buf);
  waben_img_dsc.data = (const uint8_t *)waben_img_buf;
}

void erstelleSplashScreen() {
  generiereWabenLogo();

  splash_panel = lv_obj_create(scr);
  lv_obj_set_size(splash_panel, 320, 240);
  lv_obj_align(splash_panel, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_bg_color(splash_panel, lv_color_hex(0x111827), 0);
  lv_obj_set_style_border_color(splash_panel, lv_color_hex(0xFACC15), 0);
  lv_obj_set_style_border_width(splash_panel, 3, 0);
  lv_obj_set_style_radius(splash_panel, 0, 0);
  lv_obj_remove_flag(splash_panel, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *img = lv_image_create(splash_panel);
  lv_image_set_src(img, &waben_img_dsc);
  lv_obj_align(img, LV_ALIGN_TOP_MID, 0, 12);

  lv_obj_t *lbl_titel = lv_label_create(splash_panel);
  lv_obj_set_style_text_color(lbl_titel, lv_color_hex(0xFACC15), 0);
  lv_obj_set_style_text_font(lbl_titel, &lv_font_montserrat_28, 0);
  lv_label_set_text(lbl_titel, "Imkerei Lindlein");
  lv_obj_align(lbl_titel, LV_ALIGN_CENTER, 0, 32);

  lv_obj_t *lbl_ver = lv_label_create(splash_panel);
  lv_obj_set_style_text_color(lbl_ver, lv_color_hex(0xE5E7EB), 0);
  lv_obj_set_style_text_font(lbl_ver, &lv_font_montserrat_20, 0);
  lv_label_set_text_fmt(lbl_ver, "Software %s", FW_VERSION);
  lv_obj_align(lbl_ver, LV_ALIGN_BOTTOM_MID, 0, -16);
}

// Prueft, ob Modus und aktuelle Phase innerhalb der Programm-Arrays liegen.
// Schuetzt vor Zugriffen ausserhalb von programme[] / schrittAnzahl[].
bool phaseGueltig() {
  return ausgewaehlterModus >= 0 && ausgewaehlterModus < ANZAHL_AUTO_PROG &&
         aktuellerSchritt >= 0 && aktuellerSchritt < schrittAnzahl[ausgewaehlterModus];
}

// Berechnet die Gesamtdauer eines Automatikprogramms in Sekunden
unsigned long berechneGesamtDauerSek(int modusIdx) {
  if (modusIdx >= MODUS_MANUELL) return 0;
  unsigned long summe = 0;
  for (int i = 0; i < schrittAnzahl[modusIdx]; i++) {
    summe += programme[modusIdx][i].dauerSek;
  }
  return summe;
}

// Berechnet die verbleibende Gesamtzeit ab dem aktuellen Schritt in Sekunden
unsigned long berechneGesamtRestSek(int modusIdx, int aktSchritt, unsigned long aktPhaseRestSek) {
  if (modusIdx >= MODUS_MANUELL) return 0;
  unsigned long rest = aktPhaseRestSek;
  for (int i = aktSchritt + 1; i < schrittAnzahl[modusIdx]; i++) {
    rest += programme[modusIdx][i].dauerSek;
  }
  return rest;
}

// Baut den seitenweise blaetterbaren Text fuer "5: PROG-INFO" zusammen (8 Zeilen pro Seite)
// Programm-Info: Jede Zeile wird per snprintf in einen festen Puffer geschrieben.
// Kein String, keine Heap-Allokation, keine Fragmentierung.
const int INFO_ZEILE_MAX = 48;                               // Zeichen pro Zeile inkl. Ende
char infoPuffer[INFO_SEITEN_ZEILEN * INFO_ZEILE_MAX];        // Text einer Seite

// Gesamtzahl der Zeilen: Kopfzeile + je Programm (Titel + Phasen) + Trennlinien
int infoZeilenAnzahl() {
  int z = 1;
  for (int p = 0; p < ANZAHL_AUTO_PROG; p++) z += 1 + schrittAnzahl[p];
  z += ANZAHL_AUTO_PROG - 1;
  return z;
}

// Schreibt Zeile "index" (0-basiert) in buf
void infoZeile(int index, char* buf, size_t groesse) {
  buf[0] = '\0';
  if (index == 0) {
    snprintf(buf, groesse, "Imkerei Lindlein - SW v%s", FW_VERSION);
    return;
  }
  int pos = 1;
  for (int p = 0; p < ANZAHL_AUTO_PROG; p++) {
    if (index == pos) {
      unsigned long ges = berechneGesamtDauerSek(p);
      snprintf(buf, groesse, "%s (Gesamt %lu:%02lu)", modusNamen[p], ges / 60, ges % 60);
      return;
    }
    pos++;
    if (index < pos + schrittAnzahl[p]) {
      int s = index - pos;
      Schritt ph = programme[p][s];
      const char* rTxt = (ph.richtung == 1) ? "Rechts" : (ph.richtung == -1 ? "Links " : "Pause ");
      snprintf(buf, groesse, "  P%d: %s %3d%%  %lu:%02lu",
               s + 1, rTxt, ph.drehzahl, ph.dauerSek / 60, ph.dauerSek % 60);
      return;
    }
    pos += schrittAnzahl[p];
    if (p < ANZAHL_AUTO_PROG - 1) {
      if (index == pos) {
        snprintf(buf, groesse, "------------------------");
        return;
      }
      pos++;
    }
  }
}

// Baut den Text der aktuellen Seite (INFO_SEITEN_ZEILEN Zeilen ab infoScrollZeile)
void baueProgrammInfoText(char* ziel, size_t groesse) {
  infoGesamtZeilen = infoZeilenAnzahl();
  int maxStart = max(0, infoGesamtZeilen - INFO_SEITEN_ZEILEN);
  if (infoScrollZeile > maxStart) infoScrollZeile = maxStart;
  if (infoScrollZeile < 0) infoScrollZeile = 0;

  ziel[0] = '\0';
  size_t laenge = 0;
  int ende = min(infoGesamtZeilen, infoScrollZeile + INFO_SEITEN_ZEILEN);
  for (int i = infoScrollZeile; i < ende; i++) {
    char zeile[INFO_ZEILE_MAX];
    infoZeile(i, zeile, sizeof(zeile));
    int n = snprintf(ziel + laenge, groesse - laenge, "%s%s", zeile, (i < ende - 1) ? "\n" : "");
    if (n < 0 || (size_t)n >= groesse - laenge) break;
    laenge += n;
  }
}

void wendeFarbKonzeptAn() {
  aktFarben = (farbKonzept == 1) ? KONZEPT_1 : KONZEPT_2;

  lv_obj_set_style_bg_color(scr, lv_color_hex(aktFarben.bg), 0);
  lv_obj_set_style_bg_color(header, lv_color_hex(aktFarben.headerBg), 0);
  lv_obj_set_style_text_color(lbl_modus, lv_color_hex(aktFarben.headerText), 0);
  lv_obj_set_style_text_color(lbl_schritt_info, lv_color_hex(aktFarben.headerText), 0);

  lv_obj_set_style_arc_color(arc_speed, lv_color_hex(aktFarben.arcBg), LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc_speed, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
  lv_obj_set_style_text_color(lbl_speed, lv_color_hex(aktFarben.textMain), 0);
  lv_obj_set_style_text_color(lbl_speed_sub, lv_color_hex(aktFarben.textMuted), 0);
  lv_obj_set_style_text_color(lbl_gauge_phasezeit, lv_color_hex(aktFarben.textMain), 0);

  lv_obj_set_style_bg_color(card_status, lv_color_hex(aktFarben.cardBg), 0);
  lv_obj_set_style_border_color(card_status, lv_color_hex(aktFarben.cardBorder), 0);

  lv_obj_set_style_bg_color(card_zeit, lv_color_hex(aktFarben.cardBg), 0);
  lv_obj_set_style_border_color(card_zeit, lv_color_hex(aktFarben.cardBorder), 0);
  lv_obj_set_style_text_color(lbl_zeit_titel, lv_color_hex(aktFarben.textMuted), 0);
  lv_obj_set_style_text_color(lbl_zeit, lv_color_hex(aktFarben.textMain), 0);
  lv_obj_set_style_text_color(lbl_gesamt_zeit, lv_color_hex(aktFarben.textMuted), 0);

  lv_obj_set_style_bg_color(card_info, lv_color_hex(aktFarben.cardBg), 0);
  lv_obj_set_style_border_color(card_info, lv_color_hex(aktFarben.cardBorder), 0);
  lv_obj_set_style_text_color(lbl_info_text, lv_color_hex(aktFarben.textMain), 0);

  lv_obj_set_style_bg_color(card_setup, lv_color_hex(aktFarben.cardBg), 0);
  lv_obj_set_style_border_color(card_setup, lv_color_hex(aktFarben.cardBorder), 0);

  lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcBg), LV_PART_MAIN);
  lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
}

void setzeStatusFarbe(uint32_t farbeHex, bool hervorheben) {
  lv_obj_set_style_text_color(lbl_status, lv_color_hex(farbeHex), 0);
  if (hervorheben) {
    lv_obj_set_style_border_color(card_status, lv_color_hex(farbeHex), 0);
    lv_obj_set_style_border_width(card_status, 2, 0);
  } else {
    lv_obj_set_style_border_color(card_status, lv_color_hex(aktFarben.cardBorder), 0);
    lv_obj_set_style_border_width(card_status, 1, 0);
  }
}

lv_obj_t* erstelleSoftkey(lv_obj_t *parent, int x, uint32_t bgHex, uint32_t txtHex, lv_obj_t **lblOut) {
  lv_obj_t *box = lv_obj_create(parent);
  lv_obj_set_size(box, 100, 26);
  lv_obj_align(box, LV_ALIGN_BOTTOM_LEFT, x, -4);
  lv_obj_set_style_bg_color(box, lv_color_hex(bgHex), 0);
  lv_obj_set_style_border_width(box, 0, 0);
  lv_obj_set_style_radius(box, 5, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  *lblOut = lv_label_create(box);
  lv_obj_set_style_text_color(*lblOut, lv_color_hex(txtHex), 0);
  lv_obj_set_style_text_font(*lblOut, &lv_font_montserrat_14, 0);
  lv_obj_center(*lblOut);
  return box;
}

void setzeSoftkeys(const char* txtGelb, const char* txtGruen, const char* txtRot) {
  lv_label_set_text(lbl_ui_gelb, txtGelb);
  lv_label_set_text(lbl_ui_gruen, txtGruen);
  lv_label_set_text(lbl_ui_rot, txtRot);

  lv_obj_set_style_bg_opa(btn_ui_gelb,  (txtGelb[0]  == '-') ? LV_OPA_30 : LV_OPA_COVER, 0);
  lv_obj_set_style_bg_opa(btn_ui_gruen, (txtGruen[0] == '-') ? LV_OPA_30 : LV_OPA_COVER, 0);
  lv_obj_set_style_bg_opa(btn_ui_rot,   (txtRot[0]   == '-') ? LV_OPA_30 : LV_OPA_COVER, 0);
}

// Umschalten der Ansicht: 0 = Betrieb (Tacho + Kacheln), 1 = Programm-Info, 2 = Setup
void setzeAnsicht(int ansicht) {
  lv_obj_t *betrieb[] = { arc_speed, lbl_gauge_phasezeit, card_status, card_zeit, bar_progress };
  for (int i = 0; i < 5; i++) {
    if (ansicht == 0) lv_obj_remove_flag(betrieb[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(betrieb[i], LV_OBJ_FLAG_HIDDEN);
  }
  if (ansicht == 1) lv_obj_remove_flag(card_info, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(card_info, LV_OBJ_FLAG_HIDDEN);
  if (ansicht == 2) lv_obj_remove_flag(card_setup, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(card_setup, LV_OBJ_FLAG_HIDDEN);
}

// Zeichnet die drei Zeilen des SETUP-Menues (markierte Zeile nur im geoeffneten Untermenue)
void zeichneSetupZeilen() {
  const char* namen[SETUP_ZEILEN] = { "Farbkonzept", "Ton Tastendruck", "Ton Programmende", "DHT22 Sensor" };
  const char* werte[SETUP_ZEILEN] = {
    (farbKonzept == 1) ? "Tageslicht" : "Ampel",
    tonTaste ? "EIN" : "AUS",
    tonEnde  ? "EIN" : "AUS",
    sensorAktiv ? "JA" : "NEIN"
  };
  for (int i = 0; i < SETUP_ZEILEN; i++) {
    bool markiert = setupUntermenue && (i == setupZeile);
    uint32_t bg = markiert ? aktFarben.headerBg : aktFarben.cardBg;
    uint32_t txtName = markiert ? aktFarben.headerText : aktFarben.textMain;
    uint32_t txtWert = markiert ? aktFarben.headerText : aktFarben.textRichtung;
    lv_obj_set_style_bg_color(setup_row[i], lv_color_hex(bg), 0);
    lv_obj_set_style_bg_opa(setup_row[i], LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(setup_name[i], lv_color_hex(txtName), 0);
    lv_obj_set_style_text_color(setup_wert[i], lv_color_hex(txtWert), 0);
    lv_label_set_text(setup_name[i], namen[i]);
    lv_label_set_text(setup_wert[i], werte[i]);
  }
}

void erstelleUI() {
  scr = lv_screen_active();

  // 1. Kopfzeile
  header = lv_obj_create(scr);
  lv_obj_set_size(header, 320, 34);
  lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_border_width(header, 0, 0);
  lv_obj_set_style_radius(header, 0, 0);
  lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);

  lbl_modus = lv_label_create(header);
  lv_obj_set_style_text_font(lbl_modus, &lv_font_montserrat_20, 0);
  lv_obj_align(lbl_modus, LV_ALIGN_LEFT_MID, -4, 0);

  lbl_schritt_info = lv_label_create(header);
  lv_obj_set_style_text_font(lbl_schritt_info, &lv_font_montserrat_14, 0);
  lv_obj_align(lbl_schritt_info, LV_ALIGN_RIGHT_MID, 4, 0);

  // 2. Tacho links (126x126, Phasenzeit darunter)
  arc_speed = lv_arc_create(scr);
  lv_obj_set_size(arc_speed, 126, 126);
  lv_obj_align(arc_speed, LV_ALIGN_TOP_LEFT, 13, 39);
  lv_arc_set_rotation(arc_speed, 135);
  lv_arc_set_bg_angles(arc_speed, 0, 270);
  lv_arc_set_range(arc_speed, 0, 100);
  lv_obj_remove_style(arc_speed, NULL, LV_PART_KNOB);
  lv_obj_remove_flag(arc_speed, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc_speed, 14, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc_speed, 14, LV_PART_INDICATOR);

  lbl_speed = lv_label_create(arc_speed);
  lv_obj_set_style_text_font(lbl_speed, &lv_font_montserrat_28, 0);
  lv_obj_align(lbl_speed, LV_ALIGN_CENTER, 0, -4);

  lbl_speed_sub = lv_label_create(arc_speed);
  lv_obj_set_style_text_font(lbl_speed_sub, &lv_font_montserrat_12, 0);
  lv_label_set_text(lbl_speed_sub, "TEMPO");
  lv_obj_align(lbl_speed_sub, LV_ALIGN_CENTER, 0, 20);

  lbl_gauge_phasezeit = lv_label_create(scr);
  lv_obj_set_style_text_font(lbl_gauge_phasezeit, &lv_font_montserrat_14, 0);
  lv_obj_set_width(lbl_gauge_phasezeit, 136);
  lv_obj_set_style_text_align(lbl_gauge_phasezeit, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(lbl_gauge_phasezeit, LV_ALIGN_TOP_LEFT, 8, 168);

  // 3a. Kachel 1 (oben rechts): Status & Drehrichtung
  card_status = lv_obj_create(scr);
  lv_obj_set_size(card_status, 162, 58);
  lv_obj_align(card_status, LV_ALIGN_TOP_RIGHT, -6, 39);
  lv_obj_set_style_radius(card_status, 8, 0);
  lv_obj_set_style_border_width(card_status, 1, 0);
  lv_obj_set_style_pad_all(card_status, 5, 0);
  lv_obj_remove_flag(card_status, LV_OBJ_FLAG_SCROLLABLE);

  lbl_status = lv_label_create(card_status);
  lv_obj_set_style_text_font(lbl_status, &lv_font_montserrat_14, 0);
  lv_obj_align(lbl_status, LV_ALIGN_TOP_LEFT, 2, -1);

  lbl_pfeil = lv_label_create(card_status);
  lv_obj_set_style_text_font(lbl_pfeil, &lv_font_montserrat_28, 0);
  lv_obj_align(lbl_pfeil, LV_ALIGN_BOTTOM_LEFT, 2, 3);

  lbl_richtung = lv_label_create(card_status);
  lv_obj_set_style_text_font(lbl_richtung, &lv_font_montserrat_20, 0);
  lv_obj_align(lbl_richtung, LV_ALIGN_BOTTOM_LEFT, 34, 1);

  // 3b. Kachel 2 (unten rechts): 48px Zeit + Unterzeile
  card_zeit = lv_obj_create(scr);
  lv_obj_set_size(card_zeit, 162, 85);
  lv_obj_align(card_zeit, LV_ALIGN_TOP_RIGHT, -6, 101);
  lv_obj_set_style_radius(card_zeit, 8, 0);
  lv_obj_set_style_border_width(card_zeit, 1, 0);
  lv_obj_set_style_pad_all(card_zeit, 3, 0);
  lv_obj_remove_flag(card_zeit, LV_OBJ_FLAG_SCROLLABLE);

  lbl_zeit_titel = lv_label_create(card_zeit);
  lv_obj_set_style_text_font(lbl_zeit_titel, &lv_font_montserrat_12, 0);
  lv_label_set_text(lbl_zeit_titel, "RESTZEIT");
  lv_obj_align(lbl_zeit_titel, LV_ALIGN_TOP_MID, 0, 0);

  lbl_zeit = lv_label_create(card_zeit);
  lv_obj_set_style_text_font(lbl_zeit, &lv_font_montserrat_48, 0);
  lv_obj_align(lbl_zeit, LV_ALIGN_CENTER, 0, 0);

  lbl_gesamt_zeit = lv_label_create(card_zeit);
  lv_obj_set_style_text_font(lbl_gesamt_zeit, &lv_font_montserrat_14, 0);
  lv_obj_align(lbl_gesamt_zeit, LV_ALIGN_BOTTOM_MID, 0, 0);

  // 3c. Programm-Info Karte (Menuepunkt 5: PROG-INFO, kompakte 12px Schrift)
  card_info = lv_obj_create(scr);
  lv_obj_set_size(card_info, 308, 164);
  lv_obj_align(card_info, LV_ALIGN_TOP_MID, 0, 39);
  lv_obj_set_style_radius(card_info, 8, 0);
  lv_obj_set_style_border_width(card_info, 1, 0);
  lv_obj_set_style_pad_all(card_info, 8, 0);
  lv_obj_remove_flag(card_info, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(card_info, LV_OBJ_FLAG_HIDDEN);

  lbl_info_text = lv_label_create(card_info);
  lv_obj_set_style_text_font(lbl_info_text, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_line_space(lbl_info_text, 4, 0);
  lv_obj_align(lbl_info_text, LV_ALIGN_TOP_LEFT, 0, 0);

  // 3d. SETUP Karte (Menuepunkt 6: SETUP) mit drei Zeilen
  card_setup = lv_obj_create(scr);
  lv_obj_set_size(card_setup, 308, 164);
  lv_obj_align(card_setup, LV_ALIGN_TOP_MID, 0, 39);
  lv_obj_set_style_radius(card_setup, 8, 0);
  lv_obj_set_style_border_width(card_setup, 1, 0);
  lv_obj_set_style_pad_all(card_setup, 8, 0);
  lv_obj_remove_flag(card_setup, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(card_setup, LV_OBJ_FLAG_HIDDEN);

  for (int i = 0; i < SETUP_ZEILEN; i++) {
    setup_row[i] = lv_obj_create(card_setup);
    lv_obj_set_size(setup_row[i], 288, 34);
    lv_obj_align(setup_row[i], LV_ALIGN_TOP_LEFT, 0, i * 37);
    lv_obj_set_style_radius(setup_row[i], 6, 0);
    lv_obj_set_style_border_width(setup_row[i], 0, 0);
    lv_obj_set_style_pad_all(setup_row[i], 0, 0);
    lv_obj_remove_flag(setup_row[i], LV_OBJ_FLAG_SCROLLABLE);

    setup_name[i] = lv_label_create(setup_row[i]);
    lv_obj_set_style_text_font(setup_name[i], &lv_font_montserrat_16, 0);
    lv_obj_align(setup_name[i], LV_ALIGN_LEFT_MID, 8, 0);

    setup_wert[i] = lv_label_create(setup_row[i]);
    lv_obj_set_style_text_font(setup_wert[i], &lv_font_montserrat_16, 0);
    lv_obj_align(setup_wert[i], LV_ALIGN_RIGHT_MID, -8, 0);
  }

  // 4. Fortschrittsbalken ueber den Softkeys
  bar_progress = lv_bar_create(scr);
  lv_obj_set_size(bar_progress, 308, 11);
  lv_obj_align(bar_progress, LV_ALIGN_BOTTOM_LEFT, 6, -34);
  lv_bar_set_range(bar_progress, 0, 100);

  // Sensor-Werte in der Fusszeile, rechts neben dem Fortschrittsbalken (nur mit DHT22 = JA)
  lbl_sensor_hum = lv_label_create(scr);
  lv_obj_set_style_text_font(lbl_sensor_hum, &lv_font_montserrat_12, 0);
  lv_obj_align(lbl_sensor_hum, LV_ALIGN_BOTTOM_RIGHT, -6, -33);
  lv_obj_add_flag(lbl_sensor_hum, LV_OBJ_FLAG_HIDDEN);
  lbl_sensor_temp = lv_label_create(scr);
  lv_obj_set_style_text_font(lbl_sensor_temp, &lv_font_montserrat_12, 0);
  lv_obj_add_flag(lbl_sensor_temp, LV_OBJ_FLAG_HIDDEN);

  // 5. Drei farbige Softkey-Buttons ganz unten
  btn_ui_gelb  = erstelleSoftkey(scr,   6, 0xFACC15, 0x111827, &lbl_ui_gelb);
  btn_ui_gruen = erstelleSoftkey(scr, 110, 0x16A34A, 0xFFFFFF, &lbl_ui_gruen);
  btn_ui_rot   = erstelleSoftkey(scr, 214, 0xDC2626, 0xFFFFFF, &lbl_ui_rot);

  wendeFarbKonzeptAn();
  erstelleSplashScreen();
}

void setzeRichtungAnzeige(int dir, const char* ersatzText = "") {
  lv_obj_set_style_text_color(lbl_pfeil, lv_color_hex(aktFarben.textRichtung), 0);
  lv_obj_set_style_text_color(lbl_richtung, lv_color_hex(aktFarben.textRichtung), 0);

  if (dir == 1) {
    lv_label_set_text(lbl_pfeil, LV_SYMBOL_RIGHT);
    lv_obj_align(lbl_richtung, LV_ALIGN_BOTTOM_LEFT, 34, 1);
    lv_label_set_text(lbl_richtung, "RECHTS");
  } else if (dir == -1) {
    lv_label_set_text(lbl_pfeil, LV_SYMBOL_LEFT);
    lv_obj_align(lbl_richtung, LV_ALIGN_BOTTOM_LEFT, 34, 1);
    lv_label_set_text(lbl_richtung, "LINKS");
  } else {
    lv_label_set_text(lbl_pfeil, "");
    lv_obj_align(lbl_richtung, LV_ALIGN_BOTTOM_LEFT, 2, 1);
    lv_label_set_text(lbl_richtung, ersatzText);
  }
}

void aktualisiereUI() {
  static int lastModus = -1;
  static int lastKonzept = -1;
  static bool lastLaeuft = false;
  static bool lastPausiert = false;
  static bool lastManuellSub = false;
  static int lastManuellVorwahl = -1;
  static int lastSchritt = -1;
  static int lastManuellIdx = -1;
  static int lastManuellDir = -1;
  static int lastTimerIdx = -1;
  static int lastWunschIdx = -2;
  static unsigned long lastWunschSek = 999999;
  static bool lastAuslauf = false;
  static unsigned long lastAuslaufSek = 999999;
  static int lastInfoScroll = -1;
  static bool lastSetupSub = false;
  static int lastSetupZeile = -1;
  static bool lastTonTaste = false;
  static bool lastTonEnde = false;
  static unsigned long lastRestSek = 999999;

  bool konzeptGeaendert = false;
  if (farbKonzept != lastKonzept) {
    lastKonzept = farbKonzept;
    wendeFarbKonzeptAn();
    konzeptGeaendert = true;   // alle Farben neu setzen
  }

  // Restzeit in Sekunden: Phasenzeit (Automatik) bzw. Timer-Restzeit (Handbetrieb)
  unsigned long restSek = 0;
  if (laeuft && ausgewaehlterModus < MODUS_MANUELL && phaseGueltig()) {
    Schritt s = programme[ausgewaehlterModus][aktuellerSchritt];
    unsigned long vergangen = (millis() - schrittStartMillis) / 1000;
    restSek = pausiert ? pauseRestSek : ((s.dauerSek > vergangen) ? (s.dauerSek - vergangen) : 0);
  } else if (laeuft && ausgewaehlterModus == MODUS_MANUELL && manuellMitTimer) {
    long restMs = (long)(manuellTimerEnde - millis());
    restSek = (restMs > 0) ? ((unsigned long)restMs + 999) / 1000 : 0;
  } else if (laeuft && ausgewaehlterModus == MODUS_MANUELL) {
    restSek = (millis() - manuellStartMillis) / 1000;   // ohne Timer: Laufzeit hochzaehlen
  }

  // Countdown bis zur Uebernahme der Wunschstufe (Handbetrieb)
  unsigned long wunschSek = 0;
  if (laeuft && ausgewaehlterModus == MODUS_MANUELL && manuellWunschIdx >= 0) {
    long wunschMs = (long)(manuellWunschEnde - millis());
    wunschSek = (wunschMs > 0) ? ((unsigned long)wunschMs + 999) / 1000 : 0;
  }

  // Restzeit des Auslaufs in Sekunden
  unsigned long auslaufSek = 0;
  if (auslaufAktiv) {
    long auslaufMs = (long)(auslaufEnde - millis());
    auslaufSek = (auslaufMs > 0) ? ((unsigned long)auslaufMs + 999) / 1000 : 0;
  }

  if (!konzeptGeaendert &&
      ausgewaehlterModus == lastModus &&
      laeuft == lastLaeuft &&
      pausiert == lastPausiert &&
      manuellUntermenue == lastManuellSub &&
      manuellVorwahlRichtung == lastManuellVorwahl &&
      aktuellerSchritt == lastSchritt &&
      manuellStufenIndex == lastManuellIdx &&
      manuellAktivRichtung == lastManuellDir &&
      manuellTimerIdx == lastTimerIdx &&
      manuellWunschIdx == lastWunschIdx &&
      wunschSek == lastWunschSek &&
      auslaufAktiv == lastAuslauf &&
      auslaufSek == lastAuslaufSek &&
      infoScrollZeile == lastInfoScroll &&
      setupUntermenue == lastSetupSub &&
      setupZeile == lastSetupZeile &&
      tonTaste == lastTonTaste &&
      tonEnde == lastTonEnde &&
      restSek == lastRestSek) {
    return;
  }

  lastModus = ausgewaehlterModus;
  lastLaeuft = laeuft;
  lastPausiert = pausiert;
  lastManuellSub = manuellUntermenue;
  lastManuellVorwahl = manuellVorwahlRichtung;
  lastSchritt = aktuellerSchritt;
  lastManuellIdx = manuellStufenIndex;
  lastManuellDir = manuellAktivRichtung;
  lastTimerIdx = manuellTimerIdx;
  lastWunschIdx = manuellWunschIdx;
  lastWunschSek = wunschSek;
  lastAuslauf = auslaufAktiv;
  lastAuslaufSek = auslaufSek;
  lastInfoScroll = infoScrollZeile;
  lastSetupSub = setupUntermenue;
  lastSetupZeile = setupZeile;
  lastTonTaste = tonTaste;
  lastTonEnde = tonEnde;
  lastRestSek = restSek;

  lv_label_set_text(lbl_modus, modusNamen[ausgewaehlterModus]);

  // Standardmaessig TEMPO-Label einblenden (wird nur bei Pause ausgeblendet)
  lv_obj_remove_flag(lbl_speed_sub, LV_OBJ_FLAG_HIDDEN);

  // --- ZUSTAND: MENUEPUNKT 5 (PROGRAMM-INFO UEBERSICHT, SEITENWEISE) ---
  if (ausgewaehlterModus == MODUS_INFO) {
    setzeAnsicht(1);
    baueProgrammInfoText(infoPuffer, sizeof(infoPuffer));
    lv_label_set_text(lbl_info_text, infoPuffer);

    int gesamtSeiten = max(1, (infoGesamtZeilen + INFO_SEITEN_ZEILEN - 1) / INFO_SEITEN_ZEILEN);
    int aktuelleSeite = (infoScrollZeile / INFO_SEITEN_ZEILEN) + 1;
    if (aktuelleSeite > gesamtSeiten) aktuelleSeite = gesamtSeiten;

    lv_label_set_text_fmt(lbl_schritt_info, "v%s  S.%d/%d", FW_VERSION, aktuelleSeite, gesamtSeiten);

    int maxStart = max(0, infoGesamtZeilen - INFO_SEITEN_ZEILEN);
    const char* txtGruen = (infoScrollZeile < maxStart) ? (LV_SYMBOL_DOWN " SEITE") : "---";
    const char* txtRot   = (infoScrollZeile > 0)        ? (LV_SYMBOL_UP " SEITE")   : "---";
    setzeSoftkeys("WEITER", txtGruen, txtRot);
    return;
  }

  // --- ZUSTAND: MENUEPUNKT 6 (SETUP) ---
  if (ausgewaehlterModus == MODUS_SETUP) {
    setzeAnsicht(2);
    zeichneSetupZeilen();
    if (setupUntermenue) {
      lv_label_set_text(lbl_schritt_info, "EINSTELLEN");
      setzeSoftkeys("ZEILE", "AENDERN", "ZURUECK");
    } else {
      lv_label_set_text_fmt(lbl_schritt_info, "v%s", FW_VERSION);
      setzeSoftkeys("WEITER", "OEFFNEN", "---");
    }
    return;
  }

  setzeAnsicht(0);

  unsigned long gesamtDauer = berechneGesamtDauerSek(ausgewaehlterModus);

  // Zustand: Auslauf nach Stopp (Programmende, Timer-Ende oder Abbruch)
  if (auslaufAktiv) {
    lv_arc_set_value(arc_speed, 0);
    lv_label_set_text(lbl_speed, "0%");
    lv_label_set_text(lbl_gauge_phasezeit, "");
    lv_label_set_text(lbl_schritt_info, "STOPP");
    setzeStatusFarbe(aktFarben.statusStop, true);
    lv_label_set_text(lbl_status, "AUSLAUF");
    setzeRichtungAnzeige(0, "Laeuft aus");
    lv_label_set_text(lbl_zeit_titel, "BEREIT IN");
    lv_label_set_text_fmt(lbl_zeit, "%lu s", auslaufSek);
    lv_label_set_text(lbl_gesamt_zeit, "Bitte warten");
    lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcStop), LV_PART_INDICATOR);
    int auslaufFortschritt = 100 - (int)(auslaufSek * 100 / AUSLAUF_ANZEIGE_SEK);
    lv_bar_set_value(bar_progress, constrain(auslaufFortschritt, 0, 100), LV_ANIM_OFF);
    setzeSoftkeys("---", "---", "---");
    return;
  }

  // Zustand: Modus 4 (Manuell)
  if (ausgewaehlterModus == MODUS_MANUELL) {
    lv_label_set_text(lbl_gauge_phasezeit, "");
    if (!manuellUntermenue) {
      lv_arc_set_value(arc_speed, 0);
      lv_label_set_text(lbl_speed, "HAND");
      lv_label_set_text_fmt(lbl_schritt_info, "v%s", FW_VERSION);
      setzeStatusFarbe(aktFarben.statusReady, false);
      lv_label_set_text(lbl_status, "BETRIEBSART");
      setzeRichtungAnzeige(0, "Manuell");
      lv_label_set_text(lbl_zeit_titel, "STARTTEMPO");
      lv_label_set_text_fmt(lbl_zeit, "%d%%", manuellStufen[0]);
      lv_label_set_text(lbl_gesamt_zeit, "Optional mit Timer");
      lv_bar_set_value(bar_progress, 0, LV_ANIM_OFF);
      setzeSoftkeys("WEITER", "OEFFNEN", "---");
      return;
    }

    int zielTempo = manuellStufen[manuellStufenIndex];

    if (manuellAktivRichtung == 0) {
      int timerSek = manuellTimerSekunden[manuellTimerIdx];
      lv_label_set_text(lbl_gauge_phasezeit, "Gelb lang: Timer");
      lv_arc_set_value(arc_speed, 0);
      lv_label_set_text_fmt(lbl_speed, "%d%%", manuellStufen[0]);
      lv_label_set_text(lbl_schritt_info, "VORWAHL");
      setzeStatusFarbe(aktFarben.statusReady, false);
      lv_label_set_text(lbl_status, "RICHTUNG");
      setzeRichtungAnzeige(manuellVorwahlRichtung);
      lv_label_set_text(lbl_zeit_titel, "TIMER");
      if (timerSek > 0) lv_label_set_text_fmt(lbl_zeit, "%d:%02d", timerSek / 60, timerSek % 60);
      else lv_label_set_text(lbl_zeit, "AUS");
      lv_label_set_text_fmt(lbl_gesamt_zeit, "Start mit %d%%", manuellStufen[0]);
      lv_bar_set_value(bar_progress, 0, LV_ANIM_OFF);
      setzeSoftkeys("RICHTUNG", "START", "ZURUECK");
    } else {
      lv_arc_set_value(arc_speed, zielTempo);
      lv_label_set_text_fmt(lbl_speed, "%d%%", zielTempo);
      lv_label_set_text(lbl_schritt_info, "HAND");
      lv_obj_set_style_arc_color(arc_speed, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
      setzeStatusFarbe(aktFarben.statusRun, true);
      lv_label_set_text(lbl_status, "LAEUFT");
      setzeRichtungAnzeige(manuellAktivRichtung);
      if (manuellWunschIdx >= 0) {
        lv_label_set_text_fmt(lbl_gauge_phasezeit, "Tempo %d%% in %lus", manuellStufen[manuellWunschIdx], wunschSek);
      }
      // Mit Timer: Restzeit rueckwaerts, ohne Timer: Laufzeit hochzaehlend
      lv_label_set_text(lbl_zeit_titel, manuellMitTimer ? "RESTZEIT" : "LAUFZEIT");
      lv_label_set_text_fmt(lbl_zeit, "%lu:%02lu", restSek / 60, restSek % 60);
      lv_label_set_text_fmt(lbl_gesamt_zeit, "Tempo: %d%%", zielTempo);
      lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
      lv_bar_set_value(bar_progress, zielTempo, LV_ANIM_OFF);
      setzeSoftkeys("TEMPO +", (manuellWunschIdx >= 0) ? "ABBRUCH" : "---", "STOPP");
    }
    return;
  }

  // Zustand: Automatik Bereit
  if (!laeuft) {
    lv_arc_set_value(arc_speed, 0);
    lv_label_set_text(lbl_speed, "0%");
    lv_label_set_text_fmt(lbl_gauge_phasezeit, "Phase 1: %lu:%02lu",
                          programme[ausgewaehlterModus][0].dauerSek / 60,
                          programme[ausgewaehlterModus][0].dauerSek % 60);
    lv_label_set_text_fmt(lbl_schritt_info, "%d Phasen", schrittAnzahl[ausgewaehlterModus]);
    setzeStatusFarbe(aktFarben.statusReady, false);
    lv_label_set_text(lbl_status, "STATUS");
    setzeRichtungAnzeige(0, "BEREIT");
    lv_label_set_text(lbl_zeit_titel, "GESAMTDAUER");
    lv_label_set_text_fmt(lbl_zeit, "%lu:%02lu", gesamtDauer / 60, gesamtDauer % 60);
    lv_label_set_text_fmt(lbl_gesamt_zeit, "%d Phasen", schrittAnzahl[ausgewaehlterModus]);
    lv_bar_set_value(bar_progress, 0, LV_ANIM_OFF);
    setzeSoftkeys("PROGRAMM", "START", "---");
    return;
  }

  // Zustand: Automatik Laeuft oder Pausiert
  if (!phaseGueltig()) return;   // Schutz vor Zugriff ausserhalb der Programm-Arrays
  Schritt s = programme[ausgewaehlterModus][aktuellerSchritt];
  unsigned long gesamtRest = berechneGesamtRestSek(ausgewaehlterModus, aktuellerSchritt, restSek);

  lv_label_set_text_fmt(lbl_gauge_phasezeit, "Phase: %lu:%02lu", restSek / 60, restSek % 60);
  lv_label_set_text_fmt(lbl_schritt_info, "Phase %d/%d", aktuellerSchritt + 1, schrittAnzahl[ausgewaehlterModus]);
  lv_label_set_text(lbl_zeit_titel, "RESTZEIT");
  lv_label_set_text_fmt(lbl_zeit, "%lu:%02lu", gesamtRest / 60, gesamtRest % 60);
  lv_label_set_text_fmt(lbl_gesamt_zeit, "Gesamt: %lu:%02lu", gesamtDauer / 60, gesamtDauer % 60);

  if (pausiert) {
    lv_arc_set_value(arc_speed, 0);
    lv_label_set_text(lbl_speed, "PAUSE");
    lv_obj_add_flag(lbl_speed_sub, LV_OBJ_FLAG_HIDDEN);
    setzeStatusFarbe(aktFarben.statusPause, true);
    lv_label_set_text(lbl_status, "PAUSIERT");
    setzeRichtungAnzeige(0, "Angehalten");
    lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcPause), LV_PART_INDICATOR);
    setzeSoftkeys("---", "WEITER", "ABBRUCH");
  } else {
    lv_arc_set_value(arc_speed, s.drehzahl);
    lv_label_set_text_fmt(lbl_speed, "%d%%", s.drehzahl);

    if (s.drehzahl == 0) {
      lv_obj_set_style_arc_color(arc_speed, lv_color_hex(aktFarben.arcStop), LV_PART_INDICATOR);
      setzeStatusFarbe(aktFarben.statusStop, true);
      lv_label_set_text(lbl_status, "AUSLAUF");
      lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcStop), LV_PART_INDICATOR);
    } else {
      lv_obj_set_style_arc_color(arc_speed, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
      setzeStatusFarbe(aktFarben.statusRun, true);
      lv_label_set_text(lbl_status, "LAEUFT");
      lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
    }

    setzeRichtungAnzeige(s.richtung, "WENDE-PAUSE");

    int fortschritt = (gesamtDauer > 0) ? ((gesamtDauer - gesamtRest) * 100 / gesamtDauer) : 0;
    lv_bar_set_value(bar_progress, constrain(fortschritt, 0, 100), LV_ANIM_OFF);
    setzeSoftkeys("---", "PAUSE", "STOPP");
  }
}

// MOTOR-BEGIN
// =====================================================================
// MOTORSTEUERUNG MIT RAMPE
// Die Ablaufsteuerung (Automatik, Handbetrieb, Pause, Stopp, Timer) gibt
// nur noch eine SOLL-Drehzahl und -Richtung vor. Die tatsaechliche
// Drehzahl folgt dieser Vorgabe als Rampe (RAMPE_SCHRITT_PROZENT alle
// RAMPE_INTERVALL_MS, beides in programme.h einstellbar).
// Ein Richtungswechsel erfolgt nie bei laufender Trommel: erst auf 0 %
// herunterfahren, dann umschalten, dann wieder hochfahren.
// Beim Bremsen auf 0 % wird unter MOTOR_ABSCHALT_SCHWELLE_PROZENT der Motor
// abgeschaltet, die Trommel laeuft dann von selbst aus.
// =====================================================================
int motorSollDrehzahl = 0;   // Ziel in Prozent (0..100)
int motorSollRichtung = 0;   // 1 = Rechts, -1 = Links, 0 = keine
int motorIstDrehzahl  = 0;   // aktuelle Drehzahl auf der Rampe
int motorIstRichtung  = 0;   // aktuell geschaltete Richtung
unsigned long motorLetzterRampenSchritt = 0;

// Hier spaeter die echte Hardware ansteuern (PWM fuer die Drehzahl,
// Ausgang oder Relais fuer die Richtung). Wird nur bei Aenderungen
// aufgerufen. drehzahlProzent: 0..100, richtung: 1 = Rechts, -1 = Links.
void motorHardwareSetze(int drehzahlProzent, int richtung) {
  (void)drehzahlProzent;
  (void)richtung;
  // Beispiel (spaeter):
  //   ledcWrite(PIN_MOTOR_PWM, drehzahlProzent * 255 / 100);
  //   digitalWrite(PIN_MOTOR_RICHTUNG, richtung > 0 ? HIGH : LOW);
}

// Zentrale Stelle fuer die Vorgabe: Ziel-Drehzahl und -Richtung
void motorSetze(int drehzahl, int richtung) {
  // Ohne gueltige Richtung kein Antrieb (schuetzt vor Fehlern in programme.h)
  if (richtung == 0) drehzahl = 0;
  motorSollDrehzahl = constrain(drehzahl, 0, 100);
  motorSollRichtung = (motorSollDrehzahl > 0) ? (richtung > 0 ? 1 : -1) : 0;
}

// Leitet die Vorgabe aus dem Programmzustand ab (Lauf, Pause, Stopp, Ende)
void motorZielAusZustand() {
  int drehzahl = 0;
  int richtung = 0;
  if (laeuft) {
    if (ausgewaehlterModus < MODUS_MANUELL) {
      if (!pausiert && phaseGueltig()) {
        Schritt s = programme[ausgewaehlterModus][aktuellerSchritt];
        drehzahl = s.drehzahl;
        richtung = s.richtung;
      }
    } else if (ausgewaehlterModus == MODUS_MANUELL && manuellAktivRichtung != 0) {
      drehzahl = manuellStufen[manuellStufenIndex];
      richtung = manuellAktivRichtung;
    }
  }
  motorSetze(drehzahl, richtung);
}

// Muss in jedem loop()-Durchlauf aufgerufen werden
void motorUpdate() {
  unsigned long jetzt = millis();
  if (jetzt - motorLetzterRampenSchritt < RAMPE_INTERVALL_MS) return;
  motorLetzterRampenSchritt = jetzt;

  int ziel = motorSollDrehzahl;

  // Richtungswechsel nur im Stillstand: erst auf 0 % herunterfahren
  if (ziel > 0 && motorIstDrehzahl > 0 && motorSollRichtung != motorIstRichtung) {
    ziel = 0;
  }
  // Im Stillstand die neue Richtung uebernehmen
  if (motorIstDrehzahl == 0 && motorSollDrehzahl > 0) {
    motorIstRichtung = motorSollRichtung;
  }

  if (motorIstDrehzahl < ziel) {
    motorIstDrehzahl = min(ziel, motorIstDrehzahl + RAMPE_SCHRITT_PROZENT);
  } else if (motorIstDrehzahl > ziel) {
    int neu = max(ziel, motorIstDrehzahl - RAMPE_SCHRITT_PROZENT);
    // Beim Bremsen auf Stillstand: unter der Schwelle den Motor abschalten
    if (ziel == 0 && neu < MOTOR_ABSCHALT_SCHWELLE_PROZENT) neu = 0;
    motorIstDrehzahl = neu;
  }

  static int zuletztDrehzahl = -1;
  static int zuletztRichtung = 0;
  if (motorIstDrehzahl != zuletztDrehzahl || motorIstRichtung != zuletztRichtung) {
    zuletztDrehzahl = motorIstDrehzahl;
    zuletztRichtung = motorIstRichtung;
    motorHardwareSetze(motorIstDrehzahl, motorIstRichtung);
  }
}
// MOTOR-END

// =====================================================================
// AUSLAUF NACH STOPP
// Nach jedem Stopp (Programmende, Timer-Ende, Abbruch mit Rot) zeigt das
// Display AUSLAUF_ANZEIGE_SEK Sekunden lang AUSLAUF, danach BEREIT mit Ton.
// Waehrend des Auslaufs sind die Tasten gesperrt.
// =====================================================================
void starteAuslauf(bool regulaer) {
  auslaufAktiv = true;
  auslaufEnde = millis() + (unsigned long)AUSLAUF_ANZEIGE_SEK * 1000UL;
  stoppSignal(regulaer);
}

// Ton beim Wechsel zu BEREIT (Setup: "Ton Programmende")
void bereitSignal() {
  endeSignal();   // BEREIT: immer 3x Piepen, auch nach Abbruch mit Rot
}

void auslaufUpdate() {
  if (!auslaufAktiv) return;
  if ((long)(millis() - auslaufEnde) >= 0) {
    auslaufAktiv = false;
    bereitSignal();
  }
}

// Beendet jeden Lauf (Automatik oder Handbetrieb) an EINER Stelle:
// setzt alle Laufzustaende zurueck und startet den Auslauf.
//   regulaer = true:  Programmende bzw. Timer-Ende (fallender Doppelton)
//   regulaer = false: Abbruch mit Rot (langer tiefer Ton)
void beendeLauf(bool regulaer) {
  laeuft = false;
  pausiert = false;
  manuellAktivRichtung = 0;
  manuellStufenIndex = 0;
  manuellMitTimer = false;
  manuellWunschIdx = -1;
  starteAuslauf(regulaer);
}
// Timer im Handbetrieb: schaltet nach Ablauf selbststaendig ab und piept 3x
void pruefeManuellTimer() {
  if (!(laeuft && manuellAktivRichtung != 0)) return;

  // Wunschstufe uebernehmen, sobald der Tempo-Countdown abgelaufen ist
  if (manuellWunschIdx >= 0 && (long)(millis() - manuellWunschEnde) >= 0) {
    manuellStufenIndex = manuellWunschIdx;
    manuellWunschIdx = -1;
    tempoSignal();
  }

  // Laufzeit-Timer abgelaufen: stoppen und 3x piepen
  if (manuellMitTimer && (long)(millis() - manuellTimerEnde) >= 0) {
    beendeLauf(true);
  }
}

// Aendert den Wert der markierten SETUP-Zeile und speichert dauerhaft
void aendereSetupWert() {
  if (setupZeile == 0) {
    farbKonzept = (farbKonzept == 1) ? 2 : 1;
  } else if (setupZeile == 1) {
    tonTaste = !tonTaste;
  } else if (setupZeile == 2) {
    tonEnde = !tonEnde;
  } else {
    sensorAktiv = !sensorAktiv;
  }
  speichereEinstellungen();
}

// =====================================================================
// SENSOR (DHT22): Temperatur und Luftfeuchte im Schleuderraum
// Anzeige rechts in der Fusszeile, nur wenn in SETUP "DHT22 Sensor: JA".
// Die Luftfeuchte wird ab LUFTFEUCHTE_WARNUNG_PROZENT (programme.h) gelb.
// =====================================================================
DHT dht(PIN_DHT, DHT22);
float sensorTemp = 0;
float sensorFeuchte = 0;
bool sensorGueltig = false;          // true = aktuelle Messwerte vorhanden
unsigned long sensorLetzteLesung = 0;
int sensorFehler = 0;                // aufeinanderfolgende Lesefehler
const int SENSOR_MAX_FEHLER = 3;     // erst danach wird "--" angezeigt

void initSensor() {
  dht.begin();
  sensorLetzteLesung = millis();
}

// Liest alle SENSOR_INTERVALL_MS einmal. Einzelne Lesefehler werden
// uebergangen, erst SENSOR_MAX_FEHLER Fehler in Folge loeschen die Anzeige.
void sensorUpdate() {
  static bool warAktiv = false;
  if (!sensorAktiv) {
    sensorGueltig = false;
    sensorFehler = 0;
    warAktiv = false;
    return;
  }
  unsigned long jetzt = millis();
  if (warAktiv && jetzt - sensorLetzteLesung < SENSOR_INTERVALL_MS) return;
  warAktiv = true;
  sensorLetzteLesung = jetzt;

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    if (++sensorFehler >= SENSOR_MAX_FEHLER) sensorGueltig = false;
  } else {
    sensorTemp = t;
    sensorFeuchte = h;
    sensorGueltig = true;
    sensorFehler = 0;
  }
}

// Erzeugt die Anzeigetexte. warnung = gerundete Feuchte >= Schwelle.
void sensorTexte(bool gueltig, float t, float h, char* tempText, size_t tempGroesse,
                 char* feuchteText, size_t feuchteGroesse, bool* warnung) {
  if (!gueltig) {
    snprintf(tempText, tempGroesse, "--.-\xC2\xB0" "C");
    snprintf(feuchteText, feuchteGroesse, "--%%");
    *warnung = false;
    return;
  }
  int t10 = (int)lroundf(t * 10.0f);
  int tabs = (t10 < 0) ? -t10 : t10;
  snprintf(tempText, tempGroesse, "%s%d.%d\xC2\xB0" "C", (t10 < 0) ? "-" : "", tabs / 10, tabs % 10);
  int feuchte = (int)lroundf(h);
  snprintf(feuchteText, feuchteGroesse, "%d%%", feuchte);
  *warnung = (feuchte >= LUFTFEUCHTE_WARNUNG_PROZENT);
}

// Zeigt die Werte in der Fusszeile (nur bei Aenderung) und kuerzt dafuer den Balken
void aktualisiereSensorAnzeige() {
  static bool angezeigt = false;
  static char letzteTemp[16] = "";
  static char letzteFeuchte[8] = "";
  static bool letzteWarnung = false;
  static int letztesKonzept = -1;

  if (!sensorAktiv) {
    if (angezeigt) {
      lv_obj_add_flag(lbl_sensor_temp, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(lbl_sensor_hum, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_width(bar_progress, 308);
      angezeigt = false;
    }
    return;
  }

  char tempText[16];
  char feuchteText[8];
  bool warnung = false;
  sensorTexte(sensorGueltig, sensorTemp, sensorFeuchte, tempText, sizeof(tempText),
              feuchteText, sizeof(feuchteText), &warnung);

  if (angezeigt && strcmp(tempText, letzteTemp) == 0 && strcmp(feuchteText, letzteFeuchte) == 0 &&
      warnung == letzteWarnung && farbKonzept == letztesKonzept) {
    return;
  }
  snprintf(letzteTemp, sizeof(letzteTemp), "%s", tempText);
  snprintf(letzteFeuchte, sizeof(letzteFeuchte), "%s", feuchteText);
  letzteWarnung = warnung;
  letztesKonzept = farbKonzept;

  if (!angezeigt) {
    lv_obj_set_width(bar_progress, 226);   // Platz fuer die Werte rechts neben dem Balken
    lv_obj_remove_flag(lbl_sensor_temp, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(lbl_sensor_hum, LV_OBJ_FLAG_HIDDEN);
    angezeigt = true;
  }

  lv_label_set_text(lbl_sensor_temp, tempText);
  lv_label_set_text(lbl_sensor_hum, feuchteText);
  lv_obj_set_style_text_color(lbl_sensor_temp, lv_color_hex(aktFarben.textMuted), 0);
  lv_obj_set_style_text_color(lbl_sensor_hum, lv_color_hex(warnung ? aktFarben.arcPause : aktFarben.textMuted), 0);
  lv_obj_align(lbl_sensor_hum, LV_ALIGN_BOTTOM_RIGHT, -6, -33);
  lv_obj_update_layout(lbl_sensor_hum);
  lv_obj_align_to(lbl_sensor_temp, lbl_sensor_hum, LV_ALIGN_OUT_LEFT_MID, -8, 0);
}

// Liest einen Taster und setzt gedrueckt / losgelassen / unten fuer diesen Durchlauf.
// Entprellt wird beim Druecken UND beim Loslassen (ENTPRELL_MS).
void tasterLesen(Taster &t, unsigned long jetzt) {
  bool aktuell = digitalRead(t.pin);
  t.unten = (aktuell == LOW);
  t.gedrueckt = (aktuell == LOW && t.zuletzt == HIGH && (jetzt - t.entprellt > ENTPRELL_MS));
  t.losgelassen = (aktuell == HIGH && t.zuletzt == LOW);
  if (t.gedrueckt) {
    t.entprellt = jetzt;
    t.druckStart = jetzt;
  }
  if (t.losgelassen) {
    t.entprellt = jetzt;
  }
  t.zuletzt = aktuell;
}

// --- ROT: Stopp / Zurueck / Seite hoch ---
void behandleRot() {
  if (!tasterRot.gedrueckt) return;
  tastenKlick();   // vor beendeLauf(): der Stopp-Ton ersetzt den Klick

  if (ausgewaehlterModus == MODUS_INFO) {
    infoScrollZeile = max(0, infoScrollZeile - INFO_SEITEN_ZEILEN);
  } else if (ausgewaehlterModus == MODUS_SETUP) {
    setupUntermenue = false;
  } else if (ausgewaehlterModus == MODUS_MANUELL && manuellUntermenue) {
    if (manuellAktivRichtung != 0) {
      beendeLauf(false);        // Abbruch im Handbetrieb
    } else {
      manuellUntermenue = false;
    }
  } else if (laeuft) {
    beendeLauf(false);          // Abbruch im Automatikbetrieb
  }
}

// --- GELB: Programm waehlen / Richtung / Tempo + / Setup-Zeile / Timer (lang) ---
void behandleGelb(unsigned long jetzt) {
  // Neuer Druck
  if (tasterGelb.gedrueckt) {

    if (ausgewaehlterModus == MODUS_MANUELL && manuellUntermenue) {
      if (manuellAktivRichtung == 0) {
        // Vorwahl: kurz = Richtung (beim Loslassen), lang = Timer
        gelbVerzoegert = true;
        gelbLang = false;
      } else {
        // Tempo +: Wunschstufe setzen, Countdown startet bei jedem Druck neu
        int basis = (manuellWunschIdx >= 0) ? manuellWunschIdx : manuellStufenIndex;
        manuellWunschIdx = (basis + 1) % ANZAHL_STUFEN;
        manuellWunschEnde = jetzt + (unsigned long)MANUELL_TEMPO_WARTEZEIT_SEK * 1000UL;
      }
    } else if (ausgewaehlterModus == MODUS_SETUP && setupUntermenue) {
      setupZeile = (setupZeile + 1) % SETUP_ZEILEN;
    } else if (!laeuft) {
      ausgewaehlterModus = (ausgewaehlterModus + 1) % ANZAHL_MODI;
      if (ausgewaehlterModus == MODUS_INFO) {
        infoScrollZeile = 0;
      }
    }
    tastenKlick();
  }

  // Gehalten: Timer weiterschalten (Werte aus programme.h)
  if (gelbVerzoegert && tasterGelb.unten && !gelbLang && (jetzt - tasterGelb.druckStart >= LANG_DRUCK_MS) &&
      ausgewaehlterModus == MODUS_MANUELL && manuellUntermenue && manuellAktivRichtung == 0) {
    gelbLang = true;
    manuellTimerIdx = (manuellTimerIdx + 1) % ANZAHL_TIMER;
    tastenKlick();
  }

  // Losgelassen: kurzer Druck = Richtung wechseln
  if (tasterGelb.losgelassen && gelbVerzoegert) {
    gelbVerzoegert = false;
    if (!gelbLang && ausgewaehlterModus == MODUS_MANUELL && manuellUntermenue && manuellAktivRichtung == 0) {
      manuellVorwahlRichtung = (manuellVorwahlRichtung == 1) ? -1 : 1;
    }
  }
}

// --- GRUEN: Start / Pause / Weiter / Untermenue oeffnen / Seite runter / Setup-Wert aendern ---
void behandleGruen() {
  if (!tasterGruen.gedrueckt) return;

  if (ausgewaehlterModus == MODUS_INFO) {
    int maxStart = max(0, infoGesamtZeilen - INFO_SEITEN_ZEILEN);
    infoScrollZeile = min(maxStart, infoScrollZeile + INFO_SEITEN_ZEILEN);
  } else if (ausgewaehlterModus == MODUS_SETUP) {
    if (!setupUntermenue) {
      setupUntermenue = true;
      setupZeile = 0;
    } else {
      aendereSetupWert();
    }
  } else if (ausgewaehlterModus == MODUS_MANUELL) {
    if (!manuellUntermenue) {
      manuellUntermenue = true;
      manuellAktivRichtung = 0;
      manuellStufenIndex = 0;
    } else if (manuellAktivRichtung == 0) {
      manuellStufenIndex = 0;
      manuellAktivRichtung = manuellVorwahlRichtung;
      laeuft = true;
      int timerSek = manuellTimerSekunden[manuellTimerIdx];
      manuellStartMillis = millis();
      manuellMitTimer = (timerSek > 0);
      manuellTimerEnde = millis() + (unsigned long)timerSek * 1000UL;
      manuellWunschIdx = -1;
      gelbVerzoegert = false;   // noch gehaltenes Gelb loest nach dem Start nichts mehr aus
    } else if (manuellWunschIdx >= 0) {
      manuellWunschIdx = -1;    // ABBRUCH: Tempo-Wunsch verwerfen
    }
  } else {
    // Automatik-Programme: Start -> Pause -> Weiter
    if (!laeuft) {
      laeuft = true;
      pausiert = false;
      aktuellerSchritt = 0;
      schrittStartMillis = millis();
    } else if (!pausiert) {
      pausiert = true;
      pauseStartMillis = millis();
      Schritt s = programme[ausgewaehlterModus][aktuellerSchritt];
      unsigned long vergangen = (pauseStartMillis - schrittStartMillis) / 1000;
      pauseRestSek = (s.dauerSek > vergangen) ? (s.dauerSek - vergangen) : 0;   // nur fuer die Anzeige
    } else {
      pausiert = false;
      // Pausendauer auf die Startzeit der Phase aufschlagen: exakt, ohne Rundung auf Sekunden
      schrittStartMillis += millis() - pauseStartMillis;
    }
  }
  tastenKlick();
}

void pruefeTaster() {
  if (splashAktiv) return;
  unsigned long jetzt = millis();

  tasterLesen(tasterRot, jetzt);
  tasterLesen(tasterGelb, jetzt);
  tasterLesen(tasterGruen, jetzt);

  // Waehrend des Auslaufs sind alle Tasten gesperrt
  if (auslaufAktiv) {
    gelbVerzoegert = false;
    return;
  }

  behandleRot();
  behandleGelb(jetzt);
  behandleGruen();
}

void ausfuehrenAutomatik() {
  if (!phaseGueltig()) {   // ungueltiger Zustand (z. B. Fehler in programme.h): sicher stoppen
    beendeLauf(false);
    return;
  }
  Schritt s = programme[ausgewaehlterModus][aktuellerSchritt];
  if ((millis() - schrittStartMillis) / 1000 >= s.dauerSek) {
    aktuellerSchritt++;
    if (aktuellerSchritt >= schrittAnzahl[ausgewaehlterModus]) {
      beendeLauf(true);   // regulaeres Programmende
    } else {
      schrittStartMillis += s.dauerSek * 1000UL;   // exakter Phasenwechsel, kein Drift durch loop()-Latenz
    }
  }
}

void setup() {
  pinMode(PIN_BTN_PROG,  INPUT_PULLUP);
  pinMode(PIN_BTN_START, INPUT_PULLUP);
  pinMode(PIN_BTN_STOPP, INPUT_PULLUP);

  ladeEinstellungen();
  initBuzzer();
  initSensor();

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(40000000);
  tft.setRotation(1);

  lv_init();
  lv_tick_set_cb(millis);

  lv_display_t *disp = lv_display_create(SCREEN_W, SCREEN_H);
  lv_display_set_flush_cb(disp, my_disp_flush);
  lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

  erstelleUI();
  aktualisiereUI();
  splashStartMillis = millis();
}

void loop() {
  if (splashAktiv) {
    if (millis() - splashStartMillis >= 2000) {
      splashAktiv = false;
      lv_obj_add_flag(splash_panel, LV_OBJ_FLAG_HIDDEN);
      lv_obj_invalidate(scr);
    }
    lv_timer_handler();
    delay(5);
    return;
  }

  pruefeTaster();
  if (ausgewaehlterModus < MODUS_MANUELL && laeuft && !pausiert) {
    ausfuehrenAutomatik();
  }
  pruefeManuellTimer();

  // Start erkannt: Signal (der Stopp wird zentral in beendeLauf() behandelt)
  static bool laeuftVorher = false;
  if (!laeuftVorher && laeuft && ausgewaehlterModus <= MODUS_MANUELL) {
    startSignal();
  }
  laeuftVorher = laeuft;
  auslaufUpdate();

  motorZielAusZustand();
  motorUpdate();
  buzzerUpdate();
  sensorUpdate();

  static unsigned long lastUI = 0;
  if (millis() - lastUI >= 100) {
    lastUI = millis();
    aktualisiereUI();
    aktualisiereSensorAnzeige();
  }

  lv_timer_handler();
  delay(5);
}
