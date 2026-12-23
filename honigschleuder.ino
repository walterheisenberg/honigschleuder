// =====================================================================
// Honigschleuder Steuerung - Display UI
// Version: 0.9.0 (Display 480x320, Darstellung in eigene h-Datei ausgelagert)
// =====================================================================

#include <Arduino.h>
#include <Preferences.h>
#include <DHT.h>          // Bibliothek "DHT sensor library" (Adafruit)

// Anzeige waehlen: 1 = gewohnte Aufteilung, 2 = Fernanzeige
#define ANZEIGE_VARIANTE 1

// Eigene Dateien einbinden
#if ANZEIGE_VARIANTE == 1
  #include "anzeige_variante1.h"   // komplette Darstellung inkl. Display-Treiber
#else
  #include "anzeige_variante2.h"
#endif
#include "programme.h"

#define FW_VERSION "0.9.0"

// --- TASTER PINS ---
const int PIN_BTN_PROG  = 4;  // Gelb: Programm / Auswahl / Tempo
const int PIN_BTN_START = 5;  // Gruen: Start / Pause / Untermenue / Seite Runter
const int PIN_BTN_STOPP = 6;  // Rot:  Stopp / Zurueck / Seite Hoch

// --- BUZZER (passiver Piezo gegen GND) ---
const int PIN_BUZZER = 7;

// --- Temperatur-/Feuchtesensor DHT22 (Datenleitung) ---
const int PIN_DHT = 15;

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
bool setupUntermenue = false;
int setupZeile = 0;
bool tonTaste = true;             // Ton beim Tastendruck
bool tonEnde  = true;             // Ton am Programmende / Timer-Ende
bool sensorAktiv = false;         // DHT22 vorhanden: Temperatur und Feuchte anzeigen

// Programm-Info Scroll-Position (Seitenweise: 8 Zeilen pro Seite)
const int INFO_SEITEN_ZEILEN = ANZEIGE_INFO_ZEILEN;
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
// Anzeige in der Fusszeile, nur wenn in SETUP "DHT22 Sensor: JA".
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

// =====================================================================
// ANZEIGE: Programmzustand in AnzeigeDaten uebertragen
// Gezeichnet wird ausschliesslich in anzeige_varianteX.h
// =====================================================================
void aktualisiereUI() {
  static AnzeigeDaten d;
  memset(&d, 0, sizeof(d));

  d.titel = modusNamen[ausgewaehlterModus];
  d.version = FW_VERSION;
  d.farbKonzept = farbKonzept;
  d.tonTaste = tonTaste;
  d.tonEnde = tonEnde;
  d.sensorAktiv = sensorAktiv;
  if (sensorAktiv) {
    d.sensorGueltig = sensorGueltig;
    d.temperatur = sensorGueltig ? sensorTemp : 0;
    d.feuchte = sensorGueltig ? sensorFeuchte : 0;
  }
  d.feuchteWarnung = LUFTFEUCHTE_WARNUNG_PROZENT;
  d.wunschTempo = -1;
  d.startTempo = manuellStufen[0];
  d.stufenAnzahl = min(ANZAHL_STUFEN, ANZEIGE_MAX_STUFEN);
  for (int i = 0; i < d.stufenAnzahl; i++) d.stufen[i] = manuellStufen[i];
  d.auslaufDauerSek = AUSLAUF_ANZEIGE_SEK;

  // --- PROG-INFO ---
  if (ausgewaehlterModus == MODUS_INFO) {
    d.zustand = Z_INFO;
    baueProgrammInfoText(infoPuffer, sizeof(infoPuffer));
    d.infoText = infoPuffer;
    d.infoSeiten = max(1, (infoGesamtZeilen + INFO_SEITEN_ZEILEN - 1) / INFO_SEITEN_ZEILEN);
    d.infoSeite = min(d.infoSeiten, (infoScrollZeile / INFO_SEITEN_ZEILEN) + 1);
    d.infoKannRunter = infoScrollZeile < max(0, infoGesamtZeilen - INFO_SEITEN_ZEILEN);
    d.infoKannHoch = infoScrollZeile > 0;
  }
  // --- SETUP ---
  else if (ausgewaehlterModus == MODUS_SETUP) {
    d.zustand = Z_SETUP;
    d.setupOffen = setupUntermenue;
    d.setupZeile = setupZeile;
  }
  // --- AUSLAUF nach Stopp ---
  else if (auslaufAktiv) {
    d.zustand = Z_AUSLAUF;
    long ms = (long)(auslaufEnde - millis());
    d.restSek = (ms > 0) ? ((unsigned long)ms + 999) / 1000 : 0;
  }
  // --- MANUELL ---
  else if (ausgewaehlterModus == MODUS_MANUELL) {
    if (!manuellUntermenue) {
      d.zustand = Z_HAND_MENUE;
    } else if (manuellAktivRichtung == 0) {
      d.zustand = Z_HAND_VORWAHL;
      d.richtung = manuellVorwahlRichtung;
      d.timerSek = manuellTimerSekunden[manuellTimerIdx];
    } else {
      d.zustand = Z_HAND_LAEUFT;
      d.richtung = manuellAktivRichtung;
      d.tempo = manuellStufen[manuellStufenIndex];
      d.mitTimer = manuellMitTimer;
      if (manuellMitTimer) {
        long ms = (long)(manuellTimerEnde - millis());
        d.restSek = (ms > 0) ? ((unsigned long)ms + 999) / 1000 : 0;
      } else {
        d.restSek = (millis() - manuellStartMillis) / 1000;   // ohne Timer: Laufzeit hochzaehlen
      }
      if (manuellWunschIdx >= 0) {
        long ms = (long)(manuellWunschEnde - millis());
        d.wunschTempo = manuellStufen[manuellWunschIdx];
        d.wunschSek = (ms > 0) ? ((unsigned long)ms + 999) / 1000 : 0;
      }
    }
  }
  // --- AUTOMATIK ---
  else {
    d.phasenAnzahl = min(schrittAnzahl[ausgewaehlterModus], ANZEIGE_MAX_PHASEN);
    for (int i = 0; i < d.phasenAnzahl; i++) {
      d.phasen[i].tempo = programme[ausgewaehlterModus][i].drehzahl;
      d.phasen[i].richtung = programme[ausgewaehlterModus][i].richtung;
      d.phasen[i].sek = programme[ausgewaehlterModus][i].dauerSek;
    }
    d.gesamtSek = berechneGesamtDauerSek(ausgewaehlterModus);

    if (!laeuft) {
      d.zustand = Z_BEREIT;
    } else {
      if (!phaseGueltig()) return;   // Schutz vor Zugriff ausserhalb der Programm-Arrays
      Schritt s = programme[ausgewaehlterModus][aktuellerSchritt];
      unsigned long vergangen = (millis() - schrittStartMillis) / 1000;
      d.zustand = pausiert ? Z_PAUSE : Z_LAEUFT;
      d.restSek = pausiert ? pauseRestSek : ((s.dauerSek > vergangen) ? (s.dauerSek - vergangen) : 0);
      d.gesamtRestSek = berechneGesamtRestSek(ausgewaehlterModus, aktuellerSchritt, d.restSek);
      d.phaseNr = aktuellerSchritt + 1;
      d.tempo = pausiert ? 0 : s.drehzahl;
      d.richtung = s.richtung;
    }
  }

  anzeigeAktualisieren(d);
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

  anzeigeInit(FW_VERSION);
  aktualisiereUI();
  splashStartMillis = millis();
}

void loop() {
  if (splashAktiv) {
    if (millis() - splashStartMillis >= 2000) {
      splashAktiv = false;
      anzeigeSplashAus();
    }
    anzeigeLaufen();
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
  }

  anzeigeLaufen();
  delay(5);
}
