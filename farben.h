#ifndef FARBEN_H
#define FARBEN_H

#include <Arduino.h>

// =====================================================================
// FARBKONZEPT UMSCHALTEN (Version v0.4):
//   1 = Tageslicht / E-Ink (Heller Hintergrund, maximaler Kontrast)
//   2 = Industrie-Ampel    (Dunkler Hintergrund, leuchtende Ampelfarben)
// =====================================================================
int farbKonzept = 1;

// --- FARB-STRUKTUR ---
struct FarbSchema {
  uint32_t bg;
  uint32_t cardBg;
  uint32_t cardBorder;
  uint32_t headerBg;
  uint32_t headerText;
  uint32_t arcBg;
  uint32_t arcRun;
  uint32_t arcPause;
  uint32_t arcStop;
  uint32_t textMain;
  uint32_t textMuted;
  uint32_t textRichtung;
  uint32_t statusRun;
  uint32_t statusPause;
  uint32_t statusStop;
  uint32_t statusReady;
};

// Konzept 1: Tageslicht / E-Ink
const FarbSchema KONZEPT_1 = {
  0xF1F5F9, // bg: Helles Schiefer-Weiss
  0xFFFFFF, // cardBg: Reinweiss fuer Kacheln
  0xCBD5E1, // cardBorder: Feiner grauer Kachelrahmen
  0x0F172A, // headerBg: Tiefes Anthrazit-Schwarz
  0xFFFFFF, // headerText: Weiss
  0x9CA3AF, // arcBg: Deutliches Mittelgrau
  0x16A34A, // arcRun: Kraeftiges Signal-Gruen
  0xD97706, // arcPause: Bernstein/Orange
  0xDC2626, // arcStop: Signalrot
  0x0F172A, // textMain: Tiefschwarz
  0x475569, // textMuted: Kachel-Ueberschriften
  0x0369A1, // textRichtung: Dunkelblau
  0x15803D, // statusRun: Dunkelgruen
  0xB45309, // statusPause: Dunkelorange
  0xB91C1C, // statusStop: Signalrot
  0x334155  // statusReady: Anthrazit
};

// Konzept 2: Industrie-Ampel
const FarbSchema KONZEPT_2 = {
  0x090D16, // bg: Tiefes Nachtblau-Schwarz
  0x141B29, // cardBg: Dunkle Kachelflaeche
  0x2A364F, // cardBorder: Dezenter Kachelrahmen
  0xFACC15, // headerBg: Signalgelb
  0x000000, // headerText: Schwarz
  0x475569, // arcBg: Sichtbares Mittelgrau
  0x22C55E, // arcRun: Leuchtendes Signal-Gruen
  0xFACC15, // arcPause: Signalgelb
  0xEF4444, // arcStop: Leuchtendes Rot
  0xFFFFFF, // textMain: Reinweiss
  0x94A3B8, // textMuted: Kachel-Ueberschriften
  0x38BDF8, // textRichtung: Helles Cyan
  0x4ADE80, // statusRun: Hellgruen
  0xFACC15, // statusPause: Gelb
  0xEF4444, // statusStop: Rot
  0xCBD5E1  // statusReady: Hellgrau
};

#endif
