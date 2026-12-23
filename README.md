# Automatische Honigschleuder-Steuerung (ESP32-S3 & LVGL 9)

Moderne, gut ablesbare Benutzeroberfläche und Ablaufsteuerung für eine **Selbstwende-Honigschleuder** auf Basis eines **ESP32-S3** und eines **480×320-Farbdisplays (ST7796S oder ILI9488)** (LVGL 9) – entwickelt für die **Imkerei Lindlein**.

Aktuelle Version: **`v0.9.1`** (siehe [`changelog.md`](changelog.md))

---

## Funktionsumfang

* **3 Automatik-Programme:**
  * `1: SCHONEND` – Für empfindliche oder frisch entdeckelte, volle Waben.
  * `2: STANDARD` – Ausgewogener Standard-Schleuderablauf mit automatischem Seitenwechsel.
  * `3: ZAEH / STARK` – Höhere Drehzahl und längere Laufzeiten für zähflüssigen Honig.
* **Manueller Modus (`4: MANUELL`) mit eigenem Untermenü:**
  * Vorwahl der Drehrichtung (**Rechts** / **Links**) im Stand.
  * Optionaler **Timer** (Vorgabe: `AUS` / `2:00` / `3:00` / `5:00`), nach dessen Ablauf die Schleuder selbstständig stoppt.
  * Sanfter Start bei **30 %** und stufenweises Hochschalten (`30 %` → `45 %` → `60 %` → `75 %` → `90 %` → `100 %`), jeweils erst nach einem **3-Sekunden-Countdown**.
  * Laufzeiten (Sekunden), Prozentstufen und Countdown-Dauer stehen in `programme.h` und sind dort frei änderbar.
* **Motorsteuerung mit Rampe:**
  * Alle Drehzahl-Änderungen (Start, Tempo-Wechsel, Pause, Stopp, Timer-Ende) laufen als Rampe, Vorgabe **5 % alle 200 ms** (0 → 100 % in 4 s), einstellbar in `programme.h`.
  * Beim Bremsen auf Stillstand wird der Motor unter **30 %** abgeschaltet, die Trommel läuft aus (einstellbar in `programme.h`).
  * Ein Richtungswechsel erfolgt nur im Stillstand: erst auf 0 % herunterfahren, umschalten, wieder hochfahren.
  * Die Hardware-Ansteuerung (PWM und Richtung) ist als Platzhalter `motorHardwareSetze()` vorbereitet und noch nicht verdrahtet.
* **Programm-Übersicht (`5: PROG-INFO`):**
  * Seitenweise blätterbare Übersicht (1 komplettes Programm inklusive aller Phasen pro Seite) samt Gesamtlaufzeit und Softwareversion.
* **Einstellungen (`6: SETUP`):**
  * Farbkonzept (**Tageslicht** / **Ampel**) im Betrieb umschalten.
  * **Ton beim Tastendruck** und **Ton am Programmende** jeweils Ein/Aus.
  * Alle Einstellungen bleiben nach dem Ausschalten erhalten.
* **Akustischer Signalgeber (Piezo-Buzzer):**
  * Kurzer Klick bei jedem Tastendruck.
  * Nach jedem Stopp zeigt das Display 5 s lang `AUSLAUF`, danach `BEREIT` mit **3× Piepen** (immer, auch nach Abbruch mit Rot).
  * Weitere Signale: Start-Doppelton, Stopp-Ton (fallender Doppelton bzw. langer tiefer Ton bei Abbruch mit Rot) und Doppelklick bei Tempo-Übernahme.
* **Kontraststarke Fernablesbarkeit:**
  * Großer Drehzahl-Tacho (`Arc`), extra große `48px`-Restzeitanzeige, Phasen-Restzeit unter dem Tacho, große Richtungspfeile und farbige Softkey-Anzeigen am unteren Bildschirmrand.
  * Zwei umschaltbare Farbkonzepte in `farben.h` (**Tageslicht / E-Ink** und **Industrie-Ampel**), im Betrieb über `6: SETUP` wählbar.
* **Raumluft-Anzeige (DHT22, optional):**
  * Temperatur und relative Luftfeuchte rechts in der Fußzeile, in allen Menüs sichtbar.
  * Ab 60 % Luftfeuchte wird der Feuchtewert gelb (Schwelle in `programme.h` einstellbar).
  * Ein- und ausschaltbar in `6: SETUP` (`DHT22 Sensor: JA/NEIN`). Bei `NEIN` wird nichts angezeigt.
* **Startbildschirm (Splash-Screen):**
  * Automatisch im Speicher generierte Honigwaben-Grafik mit Imkerei-Logo und ausgelesener Firmware-Version.

---

## Hardware & Pin-Belegung (ESP32-S3)

### Display (ST7796S oder ILI9488, 480×320, Hardware-SPI)

Benötigte Bibliothek: **LovyanGFX**. Der Controller wird oben in `anzeige_varianteX.h` mit `DISPLAY_ST7796` gewählt.

| Display-Pin | ESP32-S3 GPIO | Beschreibung |
| :--- | :---: | :--- |
| VCC / LED | 3V3 | Stromversorgung & Hintergrundbeleuchtung (fest, nicht regelbar) |
| GND | GND | Masse |
| CS | GPIO 10 | SPI Chip Select |
| RST | GPIO 9 | Display Reset |
| D/C | GPIO 8 | Data / Command |
| MOSI | GPIO 11 | SPI Daten (MOSI) |
| SCK | GPIO 12 | SPI Takt (SCK) |
| MISO | GPIO 13 | SPI Daten (MISO) |

### Bedientaster (INPUT_PULLUP, schalten gegen GND)

| Taster | Farbe | ESP32-S3 GPIO | Funktion |
| :--- | :--- | :---: | :--- |
| Taster 1 | Gelb | GPIO 4 | Programm wählen / Richtung vorwählen / Tempo erhöhen / Setup-Zeile wechseln |
| Taster 2 | Grün | GPIO 5 | Start / Pause / Weiter / Untermenü öffnen / Seite runter / Setup-Wert ändern |
| Taster 3 | Rot | GPIO 6 | Sofort-Stopp / Abbruch / Zurück / Seite hoch |

### Temperatur-/Feuchtesensor (optional)

| Bauteil | ESP32-S3 GPIO | Beschreibung |
| :--- | :---: | :--- |
| DHT22 (Datenleitung) | GPIO 15 | VCC an 3V3, GND an GND. Bei einem blanken DHT22 (ohne Platine) einen Pull-up von 10 kΩ zwischen Datenleitung und 3V3 vorsehen. |

Benötigte Bibliothek: **DHT sensor library** von Adafruit (dazu Adafruit Unified Sensor).

### Signalgeber

| Bauteil | ESP32-S3 GPIO | Beschreibung |
| :--- | :---: | :--- |
| Piezo-Buzzer (passiv) | GPIO 7 | Zwischen GPIO 7 und GND. Es muss ein **passiver** Piezo sein (Tonerzeugung per PWM). |

---

## Projektstruktur

```text
honigschleuder/
├── honigschleuder.ino   # Hauptprogramm (UI-Aufbau, Taster-Logik, Ablaufsteuerung, Buzzer, Setup)
├── programme.h          # Schleuderprogramme (Phasen, Drehzahlen, Zeiten), Hand-Stufen (%), Timer-Laufzeiten (s), Countdown (s), Entprellzeit, Sensor (Warnschwelle, Intervall), Motor-Rampe, Menünamen
├── anzeige_variante1.h  # Darstellung 480×320: gewohnte Aufteilung (inkl. Display-Treiber)
├── anzeige_variante2.h  # Darstellung 480×320: Fernanzeige mit Zeitstrahl
├── schrift_zeit_gross.c   # große Ziffern 140 px (Variante 2)
├── schrift_zeit_mittel.c  # große Ziffern 112 px (Variante 2)
├── farben.h             # Farbkonzepte (Konzept 1: Tageslicht, Konzept 2: Industrie-Ampel)
├── lv_conf.h            # Optimierte LVGL-9-Konfiguration (Schriften & aktive Widgets)
├── diagram.json         # Wokwi-Schaltplan für Simulation
├── changelog.md         # Versionshistorie
└── README.md            # Projektdokumentation
```

(Hinweis: Im Sketch-Ordner darf sich immer nur eine .ino-Datei befinden.)

---

## Bedienung im Überblick

### 1. Hauptmenü (Automatik-Programme 1 bis 3)

* **Gelb (PROGRAMM):** Wechselt zwischen den Menüpunkten (1: SCHONEND → 2: STANDARD → 3: ZAEH / STARK → 4: MANUELL → 5: PROG-INFO → 6: SETUP).
* **Grün (START):** Startet das gewählte Programm. Während des Laufs schaltet Grün zwischen PAUSE und WEITER um.
* **Rot (STOPP):** Stoppt das laufende Programm und setzt es zurück. Danach zeigt das Display 5 s `AUSLAUF` (Tasten gesperrt), dann `BEREIT`.

### 2. Manueller Betrieb (4: MANUELL)

* **Grün (OEFFNEN):** Öffnet das manuelle Untermenü.
* **Gelb (RICHTUNG):** Wählt im Stand zwischen RECHTS und LINKS (kurzer Druck).
* **Gelb lang (TIMER):** Ein langer Druck (ca. 0,6 s) schaltet den Timer durch (Vorgabe: `AUS` → `2:00` → `3:00` → `5:00`, einstellbar in `programme.h`). Der Hinweis `Gelb lang: Timer` steht unter dem Tacho.
* **Grün (START):** Startet die Schleuder in der gewählten Richtung mit 30 % Drehzahl. Die große Kachel zeigt mit gewähltem Timer die Restzeit (rückwärts), ohne Timer die Laufzeit (hochzählend); darunter steht das aktuelle Tempo in Prozent.
* **Gelb (TEMPO +):** Wählt während des Laufs die nächste Stufe. Die Drehzahl ändert sich erst nach einem **3-Sekunden-Countdown** (`Tempo 45% in 3s` unter dem Tacho). Jeder weitere Druck wählt die nächste Stufe und startet den Countdown neu. Nach 100 % folgt wieder 30 %.
* **Grün (ABBRUCH):** Verwirft während des Countdowns die gewählte Stufe, die Drehzahl bleibt unverändert.
* **Rot (STOPP / ZURUECK):** Hält den Motor an; ein zweiter Druck verlässt das Untermenü.
* **Timer abgelaufen:** Die Schleuder stoppt selbstständig, es folgt ein fallender Doppelton, `AUSLAUF` (5 s) und danach `BEREIT` mit 3× Piepen.

### 3. Programm-Info (5: PROG-INFO)

* **Grün (↓ SEITE) / Rot (↑ SEITE):** Blättert seitenweise (je 1 Programm pro Seite) durch alle hinterlegten Phasen und Zeiten.
* **Gelb (WEITER):** Wechselt zum nächsten Menüpunkt.

### 4. Einstellungen (6: SETUP)

* **Grün (OEFFNEN):** Öffnet die Einstellungen, die erste Zeile ist markiert.
* **Gelb (ZEILE):** Springt zur nächsten Zeile (Farbkonzept → Ton Tastendruck → Ton Programmende → DHT22 Sensor).
* **Grün (AENDERN):** Ändert den Wert der markierten Zeile. Das Farbkonzept wechselt sofort, alle Werte werden dauerhaft gespeichert.
* **Rot (ZURUECK):** Schließt die Einstellungen.

### 5. Töne

| Ereignis | Signal | Abschaltbar in SETUP |
| :--- | :--- | :--- |
| Tastendruck | Kurzer Klick | `Ton Tastendruck` |
| Start eines Programms oder des Handbetriebs | Aufsteigender Doppelton | `Ton Tastendruck` |
| Tempo übernommen (nach 3-s-Countdown) | Doppelklick | `Ton Tastendruck` |
| Beginn des Auslaufs nach regulärem Ende (Programm oder Timer) | Fallender Doppelton | `Ton Programmende` |
| Beginn des Auslaufs nach Abbruch mit Rot | Ein langer, tiefer Ton | `Ton Programmende` |
| `BEREIT` (nach 5 s Auslauf), immer | 3× Piepen | `Ton Programmende` |

Die Tonhöhen lassen sich im Sketch am Anfang des Buzzer-Blocks ändern (`TON_…_HZ`). Beim passiven Piezo klingen tiefe Töne leiser, am lautesten ist er bei etwa 2 bis 4 kHz.

--- | :--- | :--- |
| Tastendruck | Kurzer Klick | `Ton Tastendruck` |
| `BEREIT` nach regulärem Programmende (nach 5 s Auslauf) | 3× Piepsen | `Ton Programmende` |
| `BEREIT` nach Timer-Ende im Handbetrieb (nach 5 s Auslauf) | 3× Piepsen | `Ton Programmende` |
| `BEREIT` nach Abbruch mit Rot (nach 5 s Auslauf) | Ein langer Ton | `Ton Programmende` |

---

## Wokwi-Simulation

Hinweis: Ab v0.9.0 passt die Anzeige nicht mehr zum 320×240-Display im Schaltplan `diagramm.json`. Der Plan beschreibt den Stand v0.8.0.

Die mitgelieferte `diagramm.json` enthält Buzzer (Pin `1` an GND, Pin `2` an GPIO 7) und DHT22 (Datenleitung an GPIO 15). In Wokwi in `libraries.txt` die Zeile `DHT sensor library` ergänzen.
