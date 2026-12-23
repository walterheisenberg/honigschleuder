// =====================================================================
// Datei: anzeige_variante2.h
// Anzeige Honigschleuder fuer 480x320 - VORSCHLAG 2: Fernanzeige
//
// Diese Datei enthaelt die komplette grafische Darstellung inklusive
// Display-Treiber. Sie kennt keine Programmvariablen. Das Hauptprogramm
// fuellt nur die Struktur AnzeigeDaten und ruft diese Funktionen auf:
//   anzeigeInit()              Display und LVGL starten, Startbild zeigen
//   anzeigeSplashAus()         Startbild ausblenden
//   anzeigeAktualisieren(d)    Bild neu zeichnen (nur wenn sich d aendert)
//   anzeigeLaufen()            in jedem loop() aufrufen (LVGL)
// =====================================================================
#ifndef ANZEIGE_H
#define ANZEIGE_H

#include <Arduino.h>
#include <string.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>     // Bibliothek "LovyanGFX" (lovyan03)
#include <lvgl.h>
#include "farben.h"

// =====================================================================
// DISPLAY-TREIBER: hier den Controller deines Displays waehlen
// =====================================================================
#define DISPLAY_ST7796   1     // 1 = ST7796S, 0 = ILI9488
#define DISPLAY_DREHUNG  1     // 1 oder 3 (Querformat), 3 = um 180 Grad gedreht
#define DISPLAY_INVERT   false // true, falls Farben wie ein Negativ aussehen
#define DISPLAY_BGR      false // true, falls Rot und Blau vertauscht sind

// --- DISPLAY PINS (ESP32-S3), wie bisher ---
#define TFT_CS   10
#define TFT_RST   9
#define TFT_DC    8
#define TFT_MOSI 11
#define TFT_SCK  12
#define TFT_MISO 13

#define SCREEN_W 480
#define SCREEN_H 320

// Benoetigte Schriften in lv_conf.h (jeweils auf 1 setzen)
#if !LV_FONT_MONTSERRAT_16
  #error "lv_conf.h: LV_FONT_MONTSERRAT_16 auf 1 setzen"
#endif
#if !LV_FONT_MONTSERRAT_18
  #error "lv_conf.h: LV_FONT_MONTSERRAT_18 auf 1 setzen"
#endif
#if !LV_FONT_MONTSERRAT_20
  #error "lv_conf.h: LV_FONT_MONTSERRAT_20 auf 1 setzen"
#endif
#if !LV_FONT_MONTSERRAT_24
  #error "lv_conf.h: LV_FONT_MONTSERRAT_24 auf 1 setzen"
#endif
#if !LV_FONT_MONTSERRAT_36
  #error "lv_conf.h: LV_FONT_MONTSERRAT_36 auf 1 setzen"
#endif
#if !LV_FONT_MONTSERRAT_48
  #error "lv_conf.h: LV_FONT_MONTSERRAT_48 auf 1 setzen"
#endif

class SchleuderLCD : public lgfx::LGFX_Device {
#if DISPLAY_ST7796
  lgfx::Panel_ST7796 _panel;
#else
  lgfx::Panel_ILI9488 _panel;
#endif
  lgfx::Bus_SPI _bus;
public:
  SchleuderLCD() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = TFT_SCK;
      cfg.pin_mosi    = TFT_MOSI;
      cfg.pin_miso    = TFT_MISO;
      cfg.pin_dc      = TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs       = TFT_CS;
      cfg.pin_rst      = TFT_RST;
      cfg.pin_busy     = -1;
      cfg.panel_width  = 320;
      cfg.panel_height = 480;
      cfg.readable     = false;
      cfg.invert       = DISPLAY_INVERT;
      cfg.rgb_order    = DISPLAY_BGR;
      cfg.bus_shared   = false;
      _panel.config(cfg);
    }
    setPanel(&_panel);
  }
};

// =====================================================================
// SCHNITTSTELLE ZUM HAUPTPROGRAMM
// =====================================================================
const int ANZEIGE_INFO_ZEILEN  = 8;    // Zeilen pro Seite in PROG-INFO
const int ANZEIGE_MAX_PHASEN   = 64;   // gespeicherte Phasen je Programm
const int ANZEIGE_MAX_STUFEN   = 10;

enum AnzeigeZustand : uint8_t {
  Z_BEREIT,         // Automatik, wartet auf Start
  Z_LAEUFT,         // Automatik laeuft
  Z_PAUSE,          // Automatik pausiert
  Z_HAND_MENUE,     // Menuepunkt MANUELL, noch nicht geoeffnet
  Z_HAND_VORWAHL,   // Richtung / Timer waehlen
  Z_HAND_LAEUFT,    // Handbetrieb laeuft
  Z_AUSLAUF,        // nach Stopp
  Z_INFO,           // PROG-INFO
  Z_SETUP           // SETUP
};

struct AnzeigePhase {
  int tempo;                 // Prozent
  int richtung;              // 1 = Rechts, -1 = Links, 0 = Pause
  unsigned long sek;
};

// Immer mit memset auf 0 setzen, dann fuellen (Vergleich per memcmp)
struct AnzeigeDaten {
  AnzeigeZustand zustand;
  const char* titel;         // Menuename, z. B. "2: STANDARD"
  const char* version;

  int richtung;              // Drehrichtung bzw. Vorwahl
  int tempo;                 // aktuelles Tempo in Prozent
  int startTempo;            // erste Stufe im Handbetrieb

  unsigned long restSek;       // Phasen-Rest / Timer-Rest / Laufzeit / Auslauf
  unsigned long gesamtRestSek; // Rest des ganzen Programms
  unsigned long gesamtSek;     // Dauer des ganzen Programms

  int phaseNr;               // 1..phasenAnzahl
  int phasenAnzahl;
  AnzeigePhase phasen[ANZEIGE_MAX_PHASEN];

  int stufen[ANZEIGE_MAX_STUFEN];  // Tempo-Stufen im Handbetrieb
  int stufenAnzahl;
  int timerSek;              // Vorwahl, 0 = AUS
  bool mitTimer;
  int wunschTempo;           // -1 = keiner
  unsigned long wunschSek;
  unsigned long auslaufDauerSek;

  const char* infoText;
  int infoSeite;
  int infoSeiten;
  bool infoKannRunter;
  bool infoKannHoch;

  bool setupOffen;
  int setupZeile;
  bool tonTaste;
  bool tonEnde;
  int farbKonzept;

  bool sensorAktiv;
  bool sensorGueltig;
  float temperatur;
  float feuchte;
  int feuchteWarnung;        // Schwelle in Prozent
};

// =====================================================================
// GEMEINSAME BAUSTEINE
// =====================================================================
const int SETUP_ZEILEN = 4;

static SchleuderLCD lcd;
static uint8_t draw_buf[SCREEN_W * SCREEN_H / 10 * 2];
static FarbSchema aktFarben;

static lv_obj_t *scr;
static lv_obj_t *card_info, *lbl_info_text;
static lv_obj_t *card_setup;
static lv_obj_t *setup_row[SETUP_ZEILEN], *setup_name[SETUP_ZEILEN], *setup_wert[SETUP_ZEILEN];
static lv_obj_t *lbl_sensor_temp, *lbl_sensor_hum;
static lv_obj_t *softkey_box[3], *softkey_lbl[3];
static lv_obj_t *splash_panel;

static void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  lcd.pushImage(area->x1, area->y1, lv_area_get_width(area), lv_area_get_height(area),
                (lgfx::rgb565_t *)px_map);
  lv_display_flush_ready(disp);
}

static void sichtbar(lv_obj_t *o, bool an) {
  if (an) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void textFarbe(lv_obj_t *o, uint32_t hex) { lv_obj_set_style_text_color(o, lv_color_hex(hex), 0); }
static void flaeche(lv_obj_t *o, uint32_t hex)   { lv_obj_set_style_bg_color(o, lv_color_hex(hex), 0); }

static lv_obj_t* neuesLabel(lv_obj_t *parent, const lv_font_t *font) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_label_set_text(l, "");
  return l;
}

// Rechteck ohne Rahmen, Innenabstand und Scrollen
static lv_obj_t* neueBox(lv_obj_t *parent, int x, int y, int w, int h, int radius) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

static void zeitText(char *ziel, size_t n, unsigned long sek) {
  snprintf(ziel, n, "%lu:%02lu", sek / 60, sek % 60);
}

static void erstelleSoftkeys() {
  const uint32_t bg[3]  = { 0xFACC15, 0x16A34A, 0xDC2626 };
  const uint32_t txt[3] = { 0x111827, 0xFFFFFF, 0xFFFFFF };
  for (int i = 0; i < 3; i++) {
    softkey_box[i] = neueBox(scr, 6 + i * 159, SCREEN_H - 40, 150, 36, 7);
    flaeche(softkey_box[i], bg[i]);
    softkey_lbl[i] = neuesLabel(softkey_box[i], &lv_font_montserrat_20);
    textFarbe(softkey_lbl[i], txt[i]);
    lv_obj_center(softkey_lbl[i]);
  }
}

static void setzeSoftkeys(const char* gelb, const char* gruen, const char* rot) {
  const char* t[3] = { gelb, gruen, rot };
  for (int i = 0; i < 3; i++) {
    lv_label_set_text(softkey_lbl[i], t[i]);
    lv_obj_set_style_bg_opa(softkey_box[i], (t[i][0] == '-') ? LV_OPA_30 : LV_OPA_COVER, 0);
  }
}

// Softkey-Beschriftung je Zustand (bei beiden Vorschlaegen gleich)
static void softkeysFuerZustand(const AnzeigeDaten &d) {
  switch (d.zustand) {
    case Z_BEREIT:       setzeSoftkeys("PROGRAMM", "START", "---"); break;
    case Z_LAEUFT:       setzeSoftkeys("---", "PAUSE", "STOPP"); break;
    case Z_PAUSE:        setzeSoftkeys("---", "WEITER", "ABBRUCH"); break;
    case Z_HAND_MENUE:   setzeSoftkeys("WEITER", "OEFFNEN", "---"); break;
    case Z_HAND_VORWAHL: setzeSoftkeys("RICHTUNG", "START", "ZURUECK"); break;
    case Z_HAND_LAEUFT:  setzeSoftkeys("TEMPO +", (d.wunschTempo >= 0) ? "ABBRUCH" : "---", "STOPP"); break;
    case Z_AUSLAUF:      setzeSoftkeys("---", "---", "---"); break;
    case Z_INFO:         setzeSoftkeys("WEITER", d.infoKannRunter ? (LV_SYMBOL_DOWN " SEITE") : "---",
                                       d.infoKannHoch ? (LV_SYMBOL_UP " SEITE") : "---"); break;
    case Z_SETUP:        if (d.setupOffen) setzeSoftkeys("ZEILE", "AENDERN", "ZURUECK");
                         else setzeSoftkeys("WEITER", "OEFFNEN", "---");
                         break;
  }
}

// Karten fuer PROG-INFO und SETUP zwischen y und y+198
static void erstelleInfoUndSetup(int y) {
  card_info = neueBox(scr, 6, y, 468, 198, 8);
  lv_obj_set_style_border_width(card_info, 1, 0);
  lv_obj_set_style_pad_all(card_info, 6, 0);
  lbl_info_text = neuesLabel(card_info, &lv_font_montserrat_18);
  lv_obj_set_style_text_line_space(lbl_info_text, 2, 0);
  sichtbar(card_info, false);

  card_setup = neueBox(scr, 6, y, 468, 198, 8);
  lv_obj_set_style_border_width(card_setup, 1, 0);
  lv_obj_set_style_pad_all(card_setup, 6, 0);
  for (int i = 0; i < SETUP_ZEILEN; i++) {
    setup_row[i] = neueBox(card_setup, 0, i * 47, 454, 43, 6);
    setup_name[i] = neuesLabel(setup_row[i], &lv_font_montserrat_20);
    lv_obj_align(setup_name[i], LV_ALIGN_LEFT_MID, 12, 0);
    setup_wert[i] = neuesLabel(setup_row[i], &lv_font_montserrat_20);
    lv_obj_align(setup_wert[i], LV_ALIGN_RIGHT_MID, -12, 0);
  }
  sichtbar(card_setup, false);
}

static void zeichneInfoUndSetup(const AnzeigeDaten &d) {
  sichtbar(card_info, d.zustand == Z_INFO);
  sichtbar(card_setup, d.zustand == Z_SETUP);

  flaeche(card_info, aktFarben.cardBg);
  lv_obj_set_style_border_color(card_info, lv_color_hex(aktFarben.cardBorder), 0);
  textFarbe(lbl_info_text, aktFarben.textMain);
  flaeche(card_setup, aktFarben.cardBg);
  lv_obj_set_style_border_color(card_setup, lv_color_hex(aktFarben.cardBorder), 0);

  if (d.zustand == Z_INFO) lv_label_set_text(lbl_info_text, d.infoText);
  if (d.zustand != Z_SETUP) return;

  const char* namen[SETUP_ZEILEN] = { "Farbkonzept", "Ton Tastendruck", "Ton Programmende", "DHT22 Sensor" };
  const char* werte[SETUP_ZEILEN] = {
    (d.farbKonzept == 1) ? "Tageslicht" : "Ampel",
    d.tonTaste ? "EIN" : "AUS",
    d.tonEnde ? "EIN" : "AUS",
    d.sensorAktiv ? "JA" : "NEIN"
  };
  for (int i = 0; i < SETUP_ZEILEN; i++) {
    bool markiert = d.setupOffen && (i == d.setupZeile);
    flaeche(setup_row[i], markiert ? aktFarben.headerBg : aktFarben.cardBg);
    textFarbe(setup_name[i], markiert ? aktFarben.headerText : aktFarben.textMain);
    textFarbe(setup_wert[i], markiert ? aktFarben.headerText : aktFarben.textRichtung);
    lv_label_set_text(setup_name[i], namen[i]);
    lv_label_set_text(setup_wert[i], werte[i]);
  }
}

// Temperatur und Feuchte als Texte, Feuchte ab Schwelle in Warnfarbe
static void zeichneSensorTexte(const AnzeigeDaten &d) {
  sichtbar(lbl_sensor_temp, d.sensorAktiv);
  sichtbar(lbl_sensor_hum, d.sensorAktiv);
  if (!d.sensorAktiv) return;

  bool warnung = false;
  if (!d.sensorGueltig) {
    lv_label_set_text(lbl_sensor_temp, "--.-\xC2\xB0" "C");
    lv_label_set_text(lbl_sensor_hum, "--%");
  } else {
    int t10 = (int)lroundf(d.temperatur * 10.0f);
    int tabs = (t10 < 0) ? -t10 : t10;
    int f = (int)lroundf(d.feuchte);
    lv_label_set_text_fmt(lbl_sensor_temp, "%s%d.%d\xC2\xB0" "C", (t10 < 0) ? "-" : "", tabs / 10, tabs % 10);
    lv_label_set_text_fmt(lbl_sensor_hum, "%d%%", f);
    warnung = (f >= d.feuchteWarnung);
  }
  textFarbe(lbl_sensor_temp, aktFarben.textMuted);
  textFarbe(lbl_sensor_hum, warnung ? aktFarben.arcPause : aktFarben.textMuted);
}

// =====================================================================
// STARTBILD mit generierter Waben-Grafik
// =====================================================================
static uint16_t waben_img_buf[144 * 126];
static lv_image_dsc_t waben_img_dsc;

static void zeichneWabe(int cx, int cy, int r, uint16_t colFill, uint16_t colBorder) {
  for (int y = cy - r; y <= cy + r; y++) {
    for (int x = cx - r; x <= cx + r; x++) {
      if (x < 0 || x >= 144 || y < 0 || y >= 126) continue;
      float dx = fabsf((float)(x - cx));
      float dy = fabsf((float)(y - cy));
      float d = dx * 0.866025f + dy * 0.5f;
      if (dy > d) d = dy;
      if (d <= r - 3.0f)  waben_img_buf[y * 144 + x] = colFill;
      else if (d <= r)    waben_img_buf[y * 144 + x] = colBorder;
    }
  }
}

static void erstelleSplashScreen(const char* version) {
  for (int i = 0; i < 144 * 126; i++) waben_img_buf[i] = 0x10C4;   // Anthrazit #111827
  const uint16_t hell = 0xFD84, warm = 0xEC80, dunkel = 0xB3A0, rand = 0xFEF0;
  zeichneWabe( 72,  63, 22, hell,   rand);
  zeichneWabe( 72,  23, 22, warm,   rand);
  zeichneWabe( 72, 103, 22, dunkel, rand);
  zeichneWabe( 36,  42, 22, warm,   rand);
  zeichneWabe(108,  42, 22, hell,   rand);
  zeichneWabe( 36,  84, 22, dunkel, rand);
  zeichneWabe(108,  84, 22, warm,   rand);

  waben_img_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
  waben_img_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
  waben_img_dsc.header.w = 144;
  waben_img_dsc.header.h = 126;
  waben_img_dsc.header.stride = 144 * 2;
  waben_img_dsc.data_size = sizeof(waben_img_buf);
  waben_img_dsc.data = (const uint8_t *)waben_img_buf;

  splash_panel = neueBox(scr, 0, 0, SCREEN_W, SCREEN_H, 0);
  flaeche(splash_panel, 0x111827);
  lv_obj_set_style_border_color(splash_panel, lv_color_hex(0xFACC15), 0);
  lv_obj_set_style_border_width(splash_panel, 4, 0);

  lv_obj_t *img = lv_image_create(splash_panel);
  lv_image_set_src(img, &waben_img_dsc);
  lv_obj_align(img, LV_ALIGN_TOP_MID, 0, 28);

  lv_obj_t *titel = neuesLabel(splash_panel, &lv_font_montserrat_36);
  textFarbe(titel, 0xFACC15);
  lv_label_set_text(titel, "Imkerei Lindlein");
  lv_obj_align(titel, LV_ALIGN_CENTER, 0, 40);

  lv_obj_t *ver = neuesLabel(splash_panel, &lv_font_montserrat_20);
  textFarbe(ver, 0xE5E7EB);
  lv_label_set_text_fmt(ver, "Software %s", version);
  lv_obj_align(ver, LV_ALIGN_BOTTOM_MID, 0, -24);
}

// =====================================================================
// LAYOUT VORSCHLAG 2: Fernanzeige
// Farbiger Statusbalken, sehr grosse Ziffern, Phasen als Zeitstrahl
// =====================================================================
static lv_obj_t *banner, *lbl_status, *lbl_modus, *lbl_schritt_info;
static lv_obj_t *lbl_zeit_titel;
static lv_obj_t *lbl_pfeil, *lbl_richtung, *lbl_tempo, *bar_tempo;
const int STRAHL_FELDER  = ANZEIGE_MAX_STUFEN;  // Kaestchen (Phasen oder Tempo-Stufen)
const int STRAHL_ALLE    = 8;   // bis zu so vielen Phasen werden alle gezeigt
const int STRAHL_FENSTER = 6;   // sonst: so viele Kaestchen, die mitlaufen
const int STRAHL_PLATZ   = 3;   // Kaestchen, auf dem die aktuelle Phase stehen bleibt
static lv_obj_t *strahl[STRAHL_FELDER], *strahl_lbl[STRAHL_FELDER];
static lv_obj_t *lbl_davor, *lbl_danach;   // Zahl der nicht sichtbaren Phasen
static lv_obj_t *lbl_hinweis;

// --- Grosse Zeitanzeige in Montserrat (schrift_zeit_gross.c / _mittel.c) ---
extern "C" {
  LV_FONT_DECLARE(schrift_zeit_gross);    // 140 px, bis 4 Zeichen ("4:35")
  LV_FONT_DECLARE(schrift_zeit_mittel);   // 112 px, ab 5 Zeichen ("12:34")
}
const int ZEIT_X = 2, ZEIT_B = 340, ZEIT_MITTE_Y = 151;
static lv_obj_t *lbl_zeit;

// Enthaltene Zeichen: 0-9 : - A U S
static void zeigeZiffern(const char* text, uint32_t farbe) {
  const lv_font_t *f = (strlen(text) >= 5) ? &schrift_zeit_mittel : &schrift_zeit_gross;
  lv_obj_set_style_text_font(lbl_zeit, f, 0);
  lv_obj_set_y(lbl_zeit, ZEIT_MITTE_Y - f->line_height / 2);
  textFarbe(lbl_zeit, farbe);
  lv_label_set_text(lbl_zeit, text);
}

static void erstelleLayout() {
  banner = neueBox(scr, 0, 0, SCREEN_W, 58, 0);
  lbl_status = neuesLabel(banner, &lv_font_montserrat_36);
  lv_obj_align(lbl_status, LV_ALIGN_LEFT_MID, 10, 0);
  lbl_modus = neuesLabel(banner, &lv_font_montserrat_20);
  lv_obj_align(lbl_modus, LV_ALIGN_TOP_RIGHT, -10, 6);
  lbl_schritt_info = neuesLabel(banner, &lv_font_montserrat_18);
  lv_obj_align(lbl_schritt_info, LV_ALIGN_BOTTOM_RIGHT, -10, -6);

  lbl_zeit_titel = neuesLabel(scr, &lv_font_montserrat_18);
  lv_obj_set_pos(lbl_zeit_titel, 10, 66);
  lv_obj_set_width(lbl_zeit_titel, 316);
  lv_obj_set_style_text_align(lbl_zeit_titel, LV_TEXT_ALIGN_CENTER, 0);
  lbl_zeit = neuesLabel(scr, &schrift_zeit_gross);
  lv_obj_set_x(lbl_zeit, ZEIT_X);
  lv_obj_set_width(lbl_zeit, ZEIT_B);
  lv_obj_set_style_text_align(lbl_zeit, LV_TEXT_ALIGN_CENTER, 0);

  // Rechte Spalte: Richtung und Tempo
  lbl_pfeil = neuesLabel(scr, &lv_font_montserrat_48);
  lv_obj_set_pos(lbl_pfeil, 342, 62);
  lv_obj_set_width(lbl_pfeil, 136);
  lv_obj_set_style_text_align(lbl_pfeil, LV_TEXT_ALIGN_CENTER, 0);
  lbl_richtung = neuesLabel(scr, &lv_font_montserrat_24);
  lv_obj_set_pos(lbl_richtung, 342, 112);
  lv_obj_set_width(lbl_richtung, 136);
  lv_obj_set_style_text_align(lbl_richtung, LV_TEXT_ALIGN_CENTER, 0);
  lbl_tempo = neuesLabel(scr, &lv_font_montserrat_48);
  lv_obj_set_pos(lbl_tempo, 342, 142);
  lv_obj_set_width(lbl_tempo, 136);
  lv_obj_set_style_text_align(lbl_tempo, LV_TEXT_ALIGN_CENTER, 0);
  bar_tempo = lv_bar_create(scr);
  lv_obj_set_pos(bar_tempo, 353, 198);
  lv_obj_set_size(bar_tempo, 114, 10);
  lv_bar_set_range(bar_tempo, 0, 100);

  for (int i = 0; i < STRAHL_FELDER; i++) {
    strahl[i] = neueBox(scr, 6, 216, 10, 38, 5);
    strahl_lbl[i] = neuesLabel(strahl[i], &lv_font_montserrat_16);
    lv_obj_center(strahl_lbl[i]);
  }

  lbl_davor = neuesLabel(scr, &lv_font_montserrat_16);
  lv_obj_set_pos(lbl_davor, 6, 226);
  lv_obj_set_width(lbl_davor, 34);
  lv_obj_set_style_text_align(lbl_davor, LV_TEXT_ALIGN_CENTER, 0);
  lbl_danach = neuesLabel(scr, &lv_font_montserrat_16);
  lv_obj_set_pos(lbl_danach, 440, 226);
  lv_obj_set_width(lbl_danach, 34);
  lv_obj_set_style_text_align(lbl_danach, LV_TEXT_ALIGN_CENTER, 0);

  lbl_hinweis = neuesLabel(scr, &lv_font_montserrat_18);
  lv_obj_set_pos(lbl_hinweis, 8, 258);
  lbl_sensor_temp = neuesLabel(scr, &lv_font_montserrat_18);
  lv_obj_set_pos(lbl_sensor_temp, 340, 258);
  lbl_sensor_hum = neuesLabel(scr, &lv_font_montserrat_18);
  lv_obj_align(lbl_sensor_hum, LV_ALIGN_TOP_RIGHT, -8, 258);

  erstelleInfoUndSetup(60);
  erstelleSoftkeys();
}

// Schwarze oder weisse Schrift, je nach Helligkeit des Hintergrunds
static uint32_t lesbarAuf(uint32_t bg) {
  uint32_t y = (((bg >> 16) & 0xFF) * 299 + ((bg >> 8) & 0xFF) * 587 + (bg & 0xFF) * 114) / 1000;
  return (y > 140) ? 0x000000 : 0xFFFFFF;
}

static void setzeBanner(const char* text, uint32_t bg, uint32_t txt) {
  flaeche(banner, bg);
  lv_label_set_text(lbl_status, text);
  textFarbe(lbl_status, txt);
  textFarbe(lbl_modus, txt);
  textFarbe(lbl_schritt_info, txt);
}

static void statusBanner(const char* text, uint32_t bg) { setzeBanner(text, bg, lesbarAuf(bg)); }

static void setzeRechts(int dir, int tempo, const char* ersatz) {
  lv_label_set_text(lbl_pfeil, (dir == 1) ? LV_SYMBOL_RIGHT : (dir == -1) ? LV_SYMBOL_LEFT : LV_SYMBOL_PAUSE);
  lv_label_set_text(lbl_richtung, (dir == 1) ? "RECHTS" : (dir == -1) ? "LINKS" : ersatz);
  lv_label_set_text_fmt(lbl_tempo, "%d%%", tempo);
  lv_bar_set_value(bar_tempo, tempo, LV_ANIM_OFF);
}

// Ein Feld im Zeitstrahl. art: 0 = offen, 1 = aktiv, 2 = erledigt
static void strahlFeld(int i, int x, int w, const char* text, int art, uint32_t aktivFarbe) {
  sichtbar(strahl[i], true);
  lv_obj_set_x(strahl[i], x);
  lv_obj_set_width(strahl[i], w);
  uint32_t bg = (art == 1) ? aktivFarbe : (art == 2) ? aktFarben.arcBg : aktFarben.cardBg;
  flaeche(strahl[i], bg);
  lv_obj_set_style_border_color(strahl[i], lv_color_hex(aktFarben.cardBorder), 0);
  lv_obj_set_style_border_width(strahl[i], (art == 0) ? 1 : 0, 0);
  textFarbe(strahl_lbl[i], (art == 1) ? lesbarAuf(bg) : (art == 2) ? aktFarben.textMuted : aktFarben.textMain);
  lv_label_set_text(strahl_lbl[i], text);
}

// Ein Kaestchen fuer Phase nr (ab 0) eines Automatik-Programms
static void phasenFeld(const AnzeigeDaten &d, int feld, int nr, int x, int w) {
  const AnzeigePhase &p = d.phasen[nr];
  char text[12];
  if (p.richtung == 0) snprintf(text, sizeof(text), LV_SYMBOL_PAUSE);
  else snprintf(text, sizeof(text), "%s %d", (p.richtung == 1) ? LV_SYMBOL_RIGHT : LV_SYMBOL_LEFT, p.tempo);
  int art = 0;
  if (d.zustand != Z_BEREIT) art = (nr + 1 < d.phaseNr) ? 2 : (nr + 1 == d.phaseNr) ? 1 : 0;
  uint32_t farbe = (d.zustand == Z_PAUSE) ? aktFarben.arcPause : (p.tempo == 0) ? aktFarben.arcStop : aktFarben.arcRun;
  strahlFeld(feld, x, w, text, art, farbe);
}

// Automatik: bis STRAHL_ALLE Phasen alle zeigen (Breite nach Dauer),
//            darueber ein mitlaufendes Fenster mit gleich breiten Kaestchen.
// Handbetrieb: Tempo-Stufen gleich breit.
static void zeichneStrahl(const AnzeigeDaten &d) {
  for (int i = 0; i < STRAHL_FELDER; i++) sichtbar(strahl[i], false);
  sichtbar(lbl_davor, false);
  sichtbar(lbl_danach, false);
  char text[12];
  const int gesamtBreite = 468, luecke = 4;

  if (d.zustand == Z_BEREIT || d.zustand == Z_LAEUFT || d.zustand == Z_PAUSE) {
    int n = min(d.phasenAnzahl, ANZEIGE_MAX_PHASEN);
    if (n <= 0 || d.gesamtSek == 0) return;

    if (n <= STRAHL_ALLE) {
      const int minBreite = 52;   // Platz fuer Pfeil und "100"
      int frei = gesamtBreite - (n - 1) * luecke - n * minBreite;
      if (frei < 0) frei = 0;
      unsigned long bisher = 0;
      int x = 6;
      for (int i = 0; i < n; i++) {
        int von = (int)(frei * bisher / d.gesamtSek);
        bisher += d.phasen[i].sek;
        int w = minBreite + (int)(frei * bisher / d.gesamtSek) - von;   // ohne Rundungsluecke
        phasenFeld(d, i, i, x, w);
        x += w + luecke;
      }
    } else {
      const int zaehlerB = 34;
      const int w = (gesamtBreite - 2 * (zaehlerB + luecke) - (STRAHL_FENSTER - 1) * luecke) / STRAHL_FENSTER;
      int aktuell = (d.zustand == Z_BEREIT) ? 0 : d.phaseNr - 1;
      int erste = constrain(aktuell - (STRAHL_PLATZ - 1), 0, n - STRAHL_FENSTER);
      for (int i = 0; i < STRAHL_FENSTER; i++)
        phasenFeld(d, i, erste + i, 6 + zaehlerB + luecke + i * (w + luecke), w);

      int danach = n - erste - STRAHL_FENSTER;
      textFarbe(lbl_davor, aktFarben.textMuted);
      textFarbe(lbl_danach, aktFarben.textMuted);
      lv_label_set_text_fmt(lbl_davor, "+%d", erste);
      lv_label_set_text_fmt(lbl_danach, "+%d", danach);
      sichtbar(lbl_davor, erste > 0);
      sichtbar(lbl_danach, danach > 0);
    }
  } else if (d.zustand == Z_HAND_VORWAHL || d.zustand == Z_HAND_LAEUFT) {
    int n = d.stufenAnzahl;
    if (n <= 0) return;
    int w = (gesamtBreite - (n - 1) * luecke) / n;
    for (int i = 0; i < n; i++) {
      snprintf(text, sizeof(text), "%d%%", d.stufen[i]);
      int art = (d.zustand == Z_HAND_LAEUFT && d.stufen[i] == d.tempo) ? 1 : 0;
      strahlFeld(i, 6 + i * (w + luecke), w, text, art, aktFarben.arcRun);
      if (d.zustand == Z_HAND_LAEUFT && d.stufen[i] == d.wunschTempo) {   // gewaehlte Stufe umranden
        lv_obj_set_style_border_color(strahl[i], lv_color_hex(aktFarben.arcPause), 0);
        lv_obj_set_style_border_width(strahl[i], 4, 0);
      }
    }
  } else if (d.zustand == Z_AUSLAUF) {
    int w = d.auslaufDauerSek ? (int)(gesamtBreite * (d.auslaufDauerSek - min(d.restSek, d.auslaufDauerSek)) / d.auslaufDauerSek) : gesamtBreite;
    strahlFeld(0, 6, gesamtBreite, "", 2, aktFarben.arcStop);
    if (w > 0) strahlFeld(1, 6, w, "", 1, aktFarben.arcStop);
  }
}

static void zeichneLayout(const AnzeigeDaten &d) {
  char zeit[16], ges[16];

  lv_label_set_text(lbl_modus, d.titel);
  textFarbe(lbl_zeit_titel, aktFarben.textMuted);
  textFarbe(lbl_pfeil, aktFarben.textRichtung);
  textFarbe(lbl_richtung, aktFarben.textRichtung);
  textFarbe(lbl_tempo, aktFarben.textMain);
  textFarbe(lbl_hinweis, aktFarben.textMain);
  lv_obj_set_style_bg_color(bar_tempo, lv_color_hex(aktFarben.arcBg), LV_PART_MAIN);
  lv_obj_set_style_bg_color(bar_tempo, lv_color_hex(aktFarben.arcRun), LV_PART_INDICATOR);
  lv_label_set_text(lbl_hinweis, "");

  bool betrieb = (d.zustand != Z_INFO && d.zustand != Z_SETUP);
  lv_obj_t *teile[] = { lbl_zeit_titel, lbl_zeit, lbl_pfeil, lbl_richtung, lbl_tempo, bar_tempo, lbl_hinweis };
  for (int i = 0; i < 7; i++) sichtbar(teile[i], betrieb);
  zeichneStrahl(d);

  switch (d.zustand) {
    case Z_INFO:
      setzeBanner("PROG-INFO", aktFarben.headerBg, aktFarben.headerText);
      lv_label_set_text_fmt(lbl_schritt_info, "v%s  S.%d/%d", d.version, d.infoSeite, d.infoSeiten);
      break;

    case Z_SETUP:
      setzeBanner(d.setupOffen ? "EINSTELLEN" : "SETUP", aktFarben.headerBg, aktFarben.headerText);
      lv_label_set_text_fmt(lbl_schritt_info, "v%s", d.version);
      break;

    case Z_AUSLAUF:
      statusBanner("AUSLAUF", aktFarben.statusStop);
      lv_label_set_text(lbl_schritt_info, "Bitte warten");
      lv_label_set_text(lbl_zeit_titel, "BEREIT IN");
      zeitText(zeit, sizeof(zeit), d.restSek);
      zeigeZiffern(zeit, aktFarben.textMain);
      setzeRechts(0, 0, "STOPP");
      lv_label_set_text(lbl_hinweis, "Trommel laeuft aus");
      break;

    case Z_HAND_MENUE:
      setzeBanner("MANUELL", aktFarben.headerBg, aktFarben.headerText);
      lv_label_set_text_fmt(lbl_schritt_info, "v%s", d.version);
      lv_label_set_text(lbl_zeit_titel, "TIMER");
      zeigeZiffern("--:--", aktFarben.textMuted);
      setzeRechts(0, d.startTempo, "HAND");
      lv_label_set_text(lbl_hinweis, "Optional mit Timer");
      break;

    case Z_HAND_VORWAHL:
      statusBanner("VORWAHL", aktFarben.statusReady);
      lv_label_set_text(lbl_schritt_info, "Richtung und Timer");
      lv_label_set_text(lbl_zeit_titel, "TIMER");
      if (d.timerSek > 0) zeitText(zeit, sizeof(zeit), d.timerSek);
      else snprintf(zeit, sizeof(zeit), "AUS");
      zeigeZiffern(zeit, aktFarben.textMain);
      setzeRechts(d.richtung, d.startTempo, "");
      lv_label_set_text(lbl_hinweis, "Gelb lang: Timer");
      break;

    case Z_HAND_LAEUFT:
      statusBanner("LAEUFT", aktFarben.statusRun);
      lv_label_set_text(lbl_schritt_info, "Handbetrieb");
      lv_label_set_text(lbl_zeit_titel, d.mitTimer ? "RESTZEIT" : "LAUFZEIT");
      zeitText(zeit, sizeof(zeit), d.restSek);
      zeigeZiffern(zeit, aktFarben.textMain);
      setzeRechts(d.richtung, d.tempo, "");
      if (d.wunschTempo >= 0) lv_label_set_text_fmt(lbl_hinweis, "Tempo %d%% in %lus", d.wunschTempo, d.wunschSek);
      break;

    case Z_BEREIT:
      statusBanner("BEREIT", aktFarben.statusReady);
      lv_label_set_text_fmt(lbl_schritt_info, "%d Phasen", d.phasenAnzahl);
      lv_label_set_text(lbl_zeit_titel, "GESAMTDAUER");
      zeitText(zeit, sizeof(zeit), d.gesamtSek);
      zeigeZiffern(zeit, aktFarben.textMain);
      setzeRechts(d.phasen[0].richtung, d.phasen[0].tempo, "");
      zeitText(ges, sizeof(ges), d.phasen[0].sek);
      lv_label_set_text_fmt(lbl_hinweis, "Phase 1: %s", ges);
      break;

    case Z_LAEUFT:
    case Z_PAUSE:
      if (d.zustand == Z_PAUSE) statusBanner("PAUSIERT", aktFarben.statusPause);
      else if (d.tempo == 0)    statusBanner("AUSLAUF", aktFarben.statusStop);
      else                      statusBanner("LAEUFT", aktFarben.statusRun);
      lv_label_set_text_fmt(lbl_schritt_info, "Phase %d/%d", d.phaseNr, d.phasenAnzahl);
      lv_label_set_text(lbl_zeit_titel, "RESTZEIT");
      zeitText(zeit, sizeof(zeit), d.gesamtRestSek);
      zeigeZiffern(zeit, aktFarben.textMain);
      if (d.zustand == Z_PAUSE) setzeRechts(0, 0, "PAUSE");
      else setzeRechts(d.richtung, d.tempo, "WENDE");
      zeitText(ges, sizeof(ges), d.restSek);
      lv_label_set_text_fmt(lbl_hinweis, "Phase: %s", ges);
      break;
  }
}

// =====================================================================
// OEFFENTLICHE FUNKTIONEN
// =====================================================================
void anzeigeInit(const char* version) {
  lcd.init();
  lcd.setRotation(DISPLAY_DREHUNG);

  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });

  lv_display_t *disp = lv_display_create(SCREEN_W, SCREEN_H);
  lv_display_set_flush_cb(disp, my_disp_flush);
  lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

  scr = lv_screen_active();
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  aktFarben = KONZEPT_1;
  erstelleLayout();
  erstelleSplashScreen(version);
}

void anzeigeSplashAus() {
  lv_obj_add_flag(splash_panel, LV_OBJ_FLAG_HIDDEN);
  lv_obj_invalidate(scr);
}

void anzeigeAktualisieren(const AnzeigeDaten &d) {
  static AnzeigeDaten letzte;
  static bool erstesMal = true;
  if (!erstesMal && memcmp(&d, &letzte, sizeof(AnzeigeDaten)) == 0) return;
  erstesMal = false;
  memcpy(&letzte, &d, sizeof(AnzeigeDaten));

  aktFarben = (d.farbKonzept == 1) ? KONZEPT_1 : KONZEPT_2;
  flaeche(scr, aktFarben.bg);
  zeichneLayout(d);
  zeichneInfoUndSetup(d);
  zeichneSensorTexte(d);
  softkeysFuerZustand(d);
}

void anzeigeLaufen() {
  lv_timer_handler();
}

#endif
