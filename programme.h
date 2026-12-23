// =====================================================================
// Datei: programme.h
// Alle Schleuderprogramme, Phasen und Geschwindigkeitsstufen
// =====================================================================

#ifndef PROGRAMME_H
#define PROGRAMME_H

// Anzahl der Eintraege eines Arrays (wird vom Compiler gezaehlt)
#define ANZAHL_EINTRAEGE(a) (sizeof(a) / sizeof((a)[0]))

struct Schritt {
  int drehzahl;             // 0 bis 100 %
  int richtung;             // 0 = Pause/Auslauf, 1 = Rechts, -1 = Links
  unsigned long dauerSek;   // Dauer in Sekunden
};

// Programm 1: Schonend (fuer empfindliche / volle Waben)
const Schritt prog1[] = {
  { 30,  1, 5 },
  {  0,  0, 5 },
  { 35, -1, 5 },
  { 60, -1, 6 },
  {  0,  0, 5 },
  { 65,  1, 6 }
};

// Programm 2: Standard Selbstwende
const Schritt prog2[] = {
  { 35,  1, 5 },
  {  0,  0, 5 },
  { 40, -1, 5 },
  { 80, -1, 6 },
  {  0,  0, 5 },
  { 80,  1, 6 }
};

// Programm 3: Zaehfluessiger Honig
const Schritt prog3[] = {
  { 40,  1, 5 },
  {  0,  0, 5 },
  { 45, -1, 5 },
  { 90, -1, 8 },
  {  0,  0, 5 },
  { 90,  1, 8 }
};

// Zusammenfassung der Automatik-Programme
// Neues Programm: oben als progN[] anlegen und hier in BEIDE Listen eintragen
// sowie in modusNamen[] einen Namen ergaenzen. Die Anzahl der Phasen wird
// automatisch gezaehlt, Fehler meldet der Compiler (static_assert).
const Schritt* programme[] = { prog1, prog2, prog3 };
const int schrittAnzahl[]  = { (int)ANZAHL_EINTRAEGE(prog1), (int)ANZAHL_EINTRAEGE(prog2), (int)ANZAHL_EINTRAEGE(prog3) };
const int ANZAHL_AUTO_PROG = (int)ANZAHL_EINTRAEGE(programme);
static_assert(ANZAHL_EINTRAEGE(schrittAnzahl) == ANZAHL_EINTRAEGE(programme),
              "programme.h: schrittAnzahl[] und programme[] muessen gleich viele Eintraege haben");

// Menue-Namen (0..2 = Automatik, 3 = Manuell, 4 = Programm-Info, 5 = Setup)
const char* modusNamen[]   = {
  "1: SCHONEND",
  "2: STANDARD",
  "3: ZAEH / STARK",
  "4: MANUELL",
  "5: PROG-INFO",
  "6: SETUP"
};
const int ANZAHL_MODI      = (int)ANZAHL_EINTRAEGE(modusNamen);
const int MODUS_MANUELL    = ANZAHL_AUTO_PROG;     // direkt nach den Automatik-Programmen
const int MODUS_INFO       = MODUS_MANUELL + 1;
const int MODUS_SETUP      = MODUS_INFO + 1;
static_assert(ANZAHL_MODI == MODUS_SETUP + 1,
              "programme.h: modusNamen[] passt nicht zu den Programmen (Automatik + Manuell + Info + Setup)");

// =====================================================================
// MANUELLER MODUS - hier einstellbar
// =====================================================================

// Geschwindigkeitsstufen in Prozent (startet bei der ersten Stufe).
// Werte einfach aendern, ergaenzen oder entfernen - die Anzahl wird automatisch gezaehlt.
const int manuellStufen[]  = { 30, 45, 60, 75, 90, 100 };
const int ANZAHL_STUFEN    = sizeof(manuellStufen) / sizeof(manuellStufen[0]);

// Laufzeit-Timer zur Vorwahl in SEKUNDEN (0 = AUS, kein Zeitlimit).
// Ein langer Druck auf Gelb im Untermenue schaltet der Reihe nach durch diese Werte.
const int manuellTimerSekunden[] = { 0, 120, 180, 300 };
const int ANZAHL_TIMER           = sizeof(manuellTimerSekunden) / sizeof(manuellTimerSekunden[0]);

// Wartezeit in SEKUNDEN, bevor ein "Tempo +" tatsaechlich uebernommen wird.
// Jeder weitere Druck auf Gelb startet diese Wartezeit neu.
const int MANUELL_TEMPO_WARTEZEIT_SEK = 3;

// =====================================================================
// TASTER
// =====================================================================
// Entprellzeit in MILLISEKUNDEN. Nach jedem Druck und jedem Loslassen wird
// ein neuer Druck erst nach dieser Zeit akzeptiert. Kleiner = reagiert
// schneller beim Tippen, groesser = unempfindlicher gegen prellende Taster.
// Typisch sind 30 bis 50 ms.
const unsigned long ENTPRELL_MS = 50;

// =====================================================================
// SENSOR (DHT22: Temperatur und Luftfeuchte im Schleuderraum)
// =====================================================================
// Ab dieser relativen Luftfeuchte (in %, "ab ... aufwaerts") wird die
// Anzeige der Feuchte gelb. Verglichen wird der angezeigte, gerundete Wert.
const int LUFTFEUCHTE_WARNUNG_PROZENT = 60;

// Abstand der Messungen in MILLISEKUNDEN. Der DHT22 braucht mindestens 2 s.
const unsigned long SENSOR_INTERVALL_MS = 3000;
static_assert(SENSOR_INTERVALL_MS >= 2000, "programme.h: SENSOR_INTERVALL_MS muss mindestens 2000 ms betragen (DHT22)");

// =====================================================================
// MOTOR-RAMPE (gilt fuer alle Betriebsarten)
// =====================================================================
// Die Drehzahl aendert sich in Schritten von RAMPE_SCHRITT_PROZENT alle
// RAMPE_INTERVALL_MS Millisekunden. Vorgabe: 5 % alle 200 ms = 25 % pro
// Sekunde, also 0 -> 100 % in 4 Sekunden.
const int RAMPE_SCHRITT_PROZENT = 5;
const unsigned long RAMPE_INTERVALL_MS = 200;

// Beim Bremsen auf Stillstand wird der Motor unter dieser Drehzahl (in %)
// abgeschaltet, die Trommel laeuft dann von selbst aus.
const int MOTOR_ABSCHALT_SCHWELLE_PROZENT = 30;

// Nach einem Stopp (Programmende, Timer-Ende, Abbruch) zeigt das Display
// so viele SEKUNDEN lang AUSLAUF, danach BEREIT mit Ton. Tasten sind gesperrt.
const int AUSLAUF_ANZEIGE_SEK = 5;


#endif
