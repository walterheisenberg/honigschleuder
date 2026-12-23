// =====================================================================
// Datei: programme.h
// Alle Schleuderprogramme, Phasen und Geschwindigkeitsstufen
// =====================================================================

#ifndef PROGRAMME_H
#define PROGRAMME_H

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
const Schritt* programme[] = { prog1, prog2, prog3 };
const int schrittAnzahl[]  = { 6, 6, 6 };
const int ANZAHL_AUTO_PROG = 3;

// Menue-Namen (0..2 = Automatik, 3 = Manuell, 4 = Programm-Info, 5 = Setup)
const char* modusNamen[]   = {
  "1: SCHONEND",
  "2: STANDARD",
  "3: ZAEH / STARK",
  "4: MANUELL",
  "5: PROG-INFO",
  "6: SETUP"
};
const int ANZAHL_MODI      = 6;
const int MODUS_MANUELL    = 3;
const int MODUS_INFO       = 4;
const int MODUS_SETUP      = 5;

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
