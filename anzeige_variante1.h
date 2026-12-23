// =====================================================================
// Datei: anzeige_variante1.h
// Anzeige Honigschleuder fuer 480x320 - VORSCHLAG 1: Gewohnte Aufteilung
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
#if !LV_FONT_MONTSERRAT_28
  #error "lv_conf.h: LV_FONT_MONTSERRAT_28 auf 1 setzen"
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
// LAYOUT VORSCHLAG 1: gewohnte Aufteilung (Tacho links, Kacheln rechts)
// =====================================================================
static lv_obj_t *header, *lbl_modus, *lbl_schritt_info;
static lv_obj_t *arc_speed, *lbl_speed, *lbl_speed_sub, *lbl_gauge_phasezeit;
static lv_obj_t *card_status, *lbl_status, *lbl_pfeil, *lbl_richtung;
static lv_obj_t *card_zeit, *lbl_zeit_titel, *lbl_zeit, *lbl_unterzeile;
static lv_obj_t *bar_progress;

static void erstelleLayout() {
  // Kopfzeile
  header = neueBox(scr, 0, 0, SCREEN_W, 44, 0);
  lbl_modus = neuesLabel(header, &lv_font_montserrat_28);
  lv_obj_align(lbl_modus, LV_ALIGN_LEFT_MID, 10, 0);
  lbl_schritt_info = neuesLabel(header, &lv_font_montserrat_20);
  lv_obj_align(lbl_schritt_info, LV_ALIGN_RIGHT_MID, -10, 0);

  // Tacho links, Phasenzeit darunter
  arc_speed = lv_arc_create(scr);
  lv_obj_set_pos(arc_speed, 20, 51);
  lv_obj_set_size(arc_speed, 184, 184);
  lv_arc_set_rotation(arc_speed, 135);
  lv_arc_set_bg_angles(arc_speed, 0, 270);
  lv_arc_set_range(arc_speed, 0, 100);
  lv_obj_remove_style(arc_speed, NULL, LV_PART_KNOB);
  lv_obj_remove_flag(arc_speed, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc_speed, 20, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc_speed, 20, LV_PART_INDICATOR);
  lbl_speed = neuesLabel(arc_speed, &lv_font_montserrat_48);
  lv_obj_align(lbl_speed, LV_ALIGN_CENTER, 0, -4);
  lbl_speed_sub = neuesLabel(arc_speed, &lv_font_montserrat_16);
  lv_label_set_text(lbl_speed_sub, "TEMPO");
  lv_obj_align(lbl_speed_sub, LV_ALIGN_CENTER, 0, 36);

  lbl_gauge_phasezeit = neuesLabel(scr, &lv_font_montserrat_20);
  lv_obj_set_pos(lbl_gauge_phasezeit, 4, 232);
  lv_obj_set_width(lbl_gauge_phasezeit, 216);
  lv_obj_set_style_text_align(lbl_gauge_phasezeit, LV_TEXT_ALIGN_CENTER, 0);

  // Kachel 1: Status und Richtung
  card_status = neueBox(scr, 226, 51, 248, 82, 10);
  lbl_status = neuesLabel(card_status, &lv_font_montserrat_20);
  lv_obj_align(lbl_status, LV_ALIGN_TOP_LEFT, 10, 6);
  lbl_pfeil = neuesLabel(card_status, &lv_font_montserrat_36);
  lv_obj_align(lbl_pfeil, LV_ALIGN_BOTTOM_LEFT, 10, -2);
  lbl_richtung = neuesLabel(card_status, &lv_font_montserrat_28);

  // Kachel 2: grosse Zeit
  card_zeit = neueBox(scr, 226, 139, 248, 116, 10);
  lv_obj_set_style_border_width(card_zeit, 1, 0);
  lbl_zeit_titel = neuesLabel(card_zeit, &lv_font_montserrat_16);
  lv_obj_align(lbl_zeit_titel, LV_ALIGN_TOP_MID, 0, 6);
  lbl_zeit = neuesLabel(card_zeit, &lv_font_montserrat_48);
  lv_obj_align(lbl_zeit, LV_ALIGN_CENTER, 0, 0);
  lbl_unterzeile = neuesLabel(card_zeit, &lv_font_montserrat_18);
  lv_obj_align(lbl_unterzeile, LV_ALIGN_BOTTOM_MID, 0, -6);

  erstelleInfoUndSetup(52);

  // Fortschrittsbalken und Sensorwerte
  bar_progress = lv_bar_create(scr);
  lv_obj_set_pos(bar_progress, 6, 262);
  lv_obj_set_size(bar_progress, 468, 12);
  lv_bar_set_range(bar_progress, 0, 100);

  lbl_sensor_temp = neuesLabel(scr, &lv_font_montserrat_16);
  lv_obj_set_pos(lbl_sensor_temp, 350, 259);
  lbl_sensor_hum = neuesLabel(scr, &lv_font_montserrat_16);
  lv_obj_align(lbl_sensor_hum, LV_ALIGN_TOP_RIGHT, -6, 259);

  erstelleSoftkeys();
}

static void setzeStatus(const char* text, uint32_t farbe, bool hervorheben) {
  lv_label_set_text(lbl_status, text);
  textFarbe(lbl_status, farbe);
  lv_obj_set_style_border_color(card_status, lv_color_hex(hervorheben ? farbe : aktFarben.cardBorder), 0);
  lv_obj_set_style_border_width(card_status, hervorheben ? 3 : 1, 0);
}

static void setzeRichtung(int dir, const char* ersatzText) {
  textFarbe(lbl_pfeil, aktFarben.textRichtung);
  textFarbe(lbl_richtung, aktFarben.textRichtung);
  lv_label_set_text(lbl_pfeil, (dir == 1) ? LV_SYMBOL_RIGHT : (dir == -1) ? LV_SYMBOL_LEFT : "");
  lv_label_set_text(lbl_richtung, (dir == 1) ? "RECHTS" : (dir == -1) ? "LINKS" : ersatzText);
  lv_obj_align(lbl_richtung, LV_ALIGN_BOTTOM_LEFT, (dir != 0) ? 56 : 10, -6);
}

static void setzeTacho(int wert, const char* text, uint32_t farbe) {
  lv_arc_set_value(arc_speed, wert);
  lv_label_set_text(lbl_speed, text);
  lv_obj_set_style_arc_color(arc_speed, lv_color_hex(farbe), LV_PART_INDICATOR);
}

static void setzeBalken(int prozent, uint32_t farbe) {
  lv_bar_set_value(bar_progress, constrain(prozent, 0, 100), LV_ANIM_OFF);
  lv_obj_set_style_bg_color(bar_progress, lv_color_hex(farbe), LV_PART_INDICATOR);
}

static void zeichneLayout(const AnzeigeDaten &d) {
  char zeit[16], ges[16], proz[8];

  flaeche(header, aktFarben.headerBg);
  textFarbe(lbl_modus, aktFarben.headerText);
  textFarbe(lbl_schritt_info, aktFarben.headerText);
  lv_label_set_text(lbl_modus, d.titel);
  lv_obj_set_style_arc_color(arc_speed, lv_color_hex(aktFarben.arcBg), LV_PART_MAIN);
  textFarbe(lbl_speed, aktFarben.textMain);
  textFarbe(lbl_speed_sub, aktFarben.textMuted);
  textFarbe(lbl_gauge_phasezeit, aktFarben.textMain);
  flaeche(card_status, aktFarben.cardBg);
  flaeche(card_zeit, aktFarben.cardBg);
  lv_obj_set_style_border_color(card_zeit, lv_color_hex(aktFarben.cardBorder), 0);
  textFarbe(lbl_zeit_titel, aktFarben.textMuted);
  textFarbe(lbl_zeit, aktFarben.textMain);
  textFarbe(lbl_unterzeile, aktFarben.textMuted);
  lv_obj_set_style_bg_color(bar_progress, lv_color_hex(aktFarben.arcBg), LV_PART_MAIN);
  lv_obj_set_width(bar_progress, d.sensorAktiv ? 334 : 468);

  bool betrieb = (d.zustand != Z_INFO && d.zustand != Z_SETUP);
  lv_obj_t *teile[] = { arc_speed, lbl_gauge_phasezeit, card_status, card_zeit, bar_progress };
  for (int i = 0; i < 5; i++) sichtbar(teile[i], betrieb);
  sichtbar(lbl_speed_sub, d.zustand != Z_PAUSE);
  lv_label_set_text(lbl_gauge_phasezeit, "");
  snprintf(proz, sizeof(proz), "%d%%", d.tempo);

  switch (d.zustand) {
    case Z_INFO:
      lv_label_set_text_fmt(lbl_schritt_info, "v%s  S.%d/%d", d.version, d.infoSeite, d.infoSeiten);
      break;

    case Z_SETUP:
      if (d.setupOffen) lv_label_set_text(lbl_schritt_info, "EINSTELLEN");
      else lv_label_set_text_fmt(lbl_schritt_info, "v%s", d.version);
      break;

    case Z_AUSLAUF:
      lv_label_set_text(lbl_schritt_info, "STOPP");
      setzeTacho(0, "0%", aktFarben.arcStop);
      setzeStatus("AUSLAUF", aktFarben.statusStop, true);
      setzeRichtung(0, "Laeuft aus");
      lv_label_set_text(lbl_zeit_titel, "BEREIT IN");
      lv_label_set_text_fmt(lbl_zeit, "%lu s", d.restSek);
      lv_label_set_text(lbl_unterzeile, "Bitte warten");
      setzeBalken(d.auslaufDauerSek ? 100 - (int)(d.restSek * 100 / d.auslaufDauerSek) : 100, aktFarben.arcStop);
      break;

    case Z_HAND_MENUE:
      lv_label_set_text_fmt(lbl_schritt_info, "v%s", d.version);
      setzeTacho(0, "HAND", aktFarben.arcRun);
      setzeStatus("BETRIEBSART", aktFarben.statusReady, false);
      setzeRichtung(0, "Manuell");
      lv_label_set_text(lbl_zeit_titel, "STARTTEMPO");
      lv_label_set_text_fmt(lbl_zeit, "%d%%", d.startTempo);
      lv_label_set_text(lbl_unterzeile, "Optional mit Timer");
      setzeBalken(0, aktFarben.arcRun);
      break;

    case Z_HAND_VORWAHL:
      lv_label_set_text(lbl_schritt_info, "VORWAHL");
      lv_label_set_text(lbl_gauge_phasezeit, "Gelb lang: Timer");
      snprintf(proz, sizeof(proz), "%d%%", d.startTempo);
      setzeTacho(0, proz, aktFarben.arcRun);
      setzeStatus("RICHTUNG", aktFarben.statusReady, false);
      setzeRichtung(d.richtung, "");
      lv_label_set_text(lbl_zeit_titel, "TIMER");
      if (d.timerSek > 0) { zeitText(zeit, sizeof(zeit), d.timerSek); lv_label_set_text(lbl_zeit, zeit); }
      else lv_label_set_text(lbl_zeit, "AUS");
      lv_label_set_text_fmt(lbl_unterzeile, "Start mit %d%%", d.startTempo);
      setzeBalken(0, aktFarben.arcRun);
      break;

    case Z_HAND_LAEUFT:
      lv_label_set_text(lbl_schritt_info, "HAND");
      setzeTacho(d.tempo, proz, aktFarben.arcRun);
      setzeStatus("LAEUFT", aktFarben.statusRun, true);
      setzeRichtung(d.richtung, "");
      if (d.wunschTempo >= 0) lv_label_set_text_fmt(lbl_gauge_phasezeit, "Tempo %d%% in %lus", d.wunschTempo, d.wunschSek);
      lv_label_set_text(lbl_zeit_titel, d.mitTimer ? "RESTZEIT" : "LAUFZEIT");
      zeitText(zeit, sizeof(zeit), d.restSek);
      lv_label_set_text(lbl_zeit, zeit);
      lv_label_set_text_fmt(lbl_unterzeile, "Tempo: %d%%", d.tempo);
      setzeBalken(d.tempo, aktFarben.arcRun);
      break;

    case Z_BEREIT:
      lv_label_set_text_fmt(lbl_schritt_info, "%d Phasen", d.phasenAnzahl);
      zeitText(zeit, sizeof(zeit), d.phasen[0].sek);
      lv_label_set_text_fmt(lbl_gauge_phasezeit, "Phase 1: %s", zeit);
      setzeTacho(0, "0%", aktFarben.arcRun);
      setzeStatus("STATUS", aktFarben.statusReady, false);
      setzeRichtung(0, "BEREIT");
      lv_label_set_text(lbl_zeit_titel, "GESAMTDAUER");
      zeitText(ges, sizeof(ges), d.gesamtSek);
      lv_label_set_text(lbl_zeit, ges);
      lv_label_set_text_fmt(lbl_unterzeile, "%d Phasen", d.phasenAnzahl);
      setzeBalken(0, aktFarben.arcRun);
      break;

    case Z_LAEUFT:
    case Z_PAUSE: {
      lv_label_set_text_fmt(lbl_schritt_info, "Phase %d/%d", d.phaseNr, d.phasenAnzahl);
      zeitText(zeit, sizeof(zeit), d.restSek);
      lv_label_set_text_fmt(lbl_gauge_phasezeit, "Phase: %s", zeit);
      lv_label_set_text(lbl_zeit_titel, "RESTZEIT");
      zeitText(zeit, sizeof(zeit), d.gesamtRestSek);
      lv_label_set_text(lbl_zeit, zeit);
      zeitText(ges, sizeof(ges), d.gesamtSek);
      lv_label_set_text_fmt(lbl_unterzeile, "Gesamt: %s", ges);
      int fortschritt = d.gesamtSek ? (int)((d.gesamtSek - d.gesamtRestSek) * 100 / d.gesamtSek) : 0;
      if (d.zustand == Z_PAUSE) {
        setzeTacho(0, "PAUSE", aktFarben.arcPause);
        setzeStatus("PAUSIERT", aktFarben.statusPause, true);
        setzeRichtung(0, "Angehalten");
        setzeBalken(fortschritt, aktFarben.arcPause);
      } else {
        bool auslauf = (d.tempo == 0);
        setzeTacho(d.tempo, proz, auslauf ? aktFarben.arcStop : aktFarben.arcRun);
        setzeStatus(auslauf ? "AUSLAUF" : "LAEUFT", auslauf ? aktFarben.statusStop : aktFarben.statusRun, true);
        setzeRichtung(d.richtung, "WENDE-PAUSE");
        setzeBalken(fortschritt, auslauf ? aktFarben.arcStop : aktFarben.arcRun);
      }
      break;
    }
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
