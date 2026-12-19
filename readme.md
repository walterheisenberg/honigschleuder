# Automatische Honigschleuder-Steuerung (ESP32-S3 & LVGL 9)

Moderne, gut ablesbare Benutzeroberfläche und Ablaufsteuerung für eine **Selbstwende-Honigschleuder** auf Basis eines **ESP32-S3** und eines **320×240 ILI9341-Farbdisplays** (LVGL 9) – entwickelt für die **Imkerei Lindlein**.

Aktuelle Version: **`v0.4.5`** (siehe [`CHANGELOG.md`](CHANGELOG.md))

---

## Funktionsumfang

* **3 Automatik-Programme:**
  * `1: SCHONEND` – Für empfindliche oder frisch entdeckelte, volle Waben.
  * `2: STANDARD` – Ausgewogener Standard-Schleuderablauf mit automatischem Seitenwechsel.
  * `3: ZAEH / STARK` – Höhere Drehzahl und längere Laufzeiten für zähflüssigen Honig.
* **Manueller Modus (`4: MANUELL`) mit eigenem Untermenü:**
  * Vorwahl der Drehrichtung (**Rechts** / **Links**) im Stand.
  * Sanfter Start bei **30 %** und stufenweises Hochschalten (`30 %` → `45 %` → `60 %` → `75 %` → `90 %` → `100 %`).
* **Programm-Übersicht (`5: PROG-INFO`):**
  * Seitenweise blätterbare Übersicht aller hinterlegten Schleuderprogramme inklusive Gesamtdauer, Phasen, Drehzahlen und Softwareversion.
* **Kontraststarke Fernablesbarkeit:**
  * Großer Drehzahl-Tacho (`Arc`), extra große `48px`-Restzeitanzeige, Phasen-Restzeit unter dem Tacho, große Richtungspfeile und farbige Softkey-Anzeigen am unteren Bildschirmrand.
  * Zwei umschaltbare Farbkonzepte in `farben.h` (**Tageslicht / E-Ink** und **Industrie-Ampel**).
* **Startbildschirm (Splash-Screen):**
  * Automatisch im Speicher generierte Honigwaben-Grafik mit Imkerei-Logo und ausgelesener Firmware-Version.

---

## Hardware & Pin-Belegung (ESP32-S3)

### Display (ILI9341, 320×240, Hardware-SPI)

| Display-Pin | ESP32-S3 GPIO | Beschreibung |
| :--- | :---: | :--- |
| `VCC` / `LED` | `3V3` | Stromversorgung & Hintergrundbeleuchtung |
| `GND` | `GND` | Masse |
| `CS` | `GPIO 10` | SPI Chip Select |
| `RST` | `GPIO 9` | Display Reset |
| `D/C` | `GPIO 8` | Data / Command |
| `MOSI` | `GPIO 11` | SPI Daten (MOSI) |
| `SCK` | `GPIO 12` | SPI Takt (SCK) |
| `MISO` | `GPIO 13` | SPI Daten (MISO) |

### Bedientaster (`INPUT_PULLUP`, schalten gegen `GND`)

| Taster | Farbe | ESP32-S3 GPIO | Funktion |
| :--- | :---: | :---: | :--- |
| **Taster 1** | **Gelb** | `GPIO 4` | Programm wählen / Richtung vorwählen / Tempo erhöhen |
| **Taster 2** | **Grün** | `GPIO 5` | Start / Pause / Weiter / Untermenü öffnen / Seite runter |
| **Taster 3** | **Rot** | `GPIO 6` | Sofort-Stopp / Abbruch / Zurück / Seite hoch |

---

## Projektstruktur

```text
honigschleuder/
├── honigschleuder_v0.4.5.ino   # Hauptprogramm (UI-Aufbau, Taster-Logik, Ablaufsteuerung)
├── programme.h                 # Schleuderprogramme (Phasen, Drehzahlen, Zeiten) & Hand-Stufen
├── farben.h                    # Farbkonzepte (Konzept 1: Tageslicht, Konzept 2: Industrie-Ampel)
├── lv_conf.h                   # Optimierte LVGL-9-Konfiguration (Schriften & aktive Widgets)
├── diagram.json                # Wokwi-Schaltplan für Simulation
├── CHANGELOG.md                # Versionshistorie
└── README.md                   # Projektdokumentation
```

*(Hinweis: Im Sketch-Ordner darf sich immer nur **eine** `.ino`-Datei befinden.)*

---

## Bedienung im Überblick

### 1. Hauptmenü (Automatik-Programme `1` bis `3`)
* **Gelb (`PROGRAMM`):** Wechselt zwischen den Programmen (`1: SCHONEND` → `2: STANDARD` → `3: ZAEH / STARK` → `4: MANUELL` → `5: PROG-INFO`).
* **Grün (`START`):** Startet das gewählte Programm. Während des Laufs schaltet **Grün** zwischen `PAUSE` und `WEITER` um.
* **Rot (`STOPP`):** Stoppt das laufende Programm sofort und setzt es zurück.

### 2. Manueller Betrieb (`4: MANUELL`)
* **Grün (`OEFFNEN`):** Öffnet das manuelle Untermenü.
* **Gelb (`RICHTUNG`):** Wählt im Stand zwischen **RECHTS** und **LINKS**.
* **Grün (`START`):** Startet die Schleuder in der gewählten Richtung mit **30 %** Drehzahl.
* **Gelb (`TEMPO +`):** Erhöht während des Laufs die Geschwindigkeit stufenweise bis **100 %**.
* **Rot (`STOPP` / `ZURUECK`):** Hält den Motor an; ein zweiter Druck verlässt das Untermenü.

### 3. Programm-Info (`5: PROG-INFO`)
* **Grün (`↓ SEITE`) / Rot (`↑ SEITE`):** Blättert seitenweise durch alle hinterlegten Phasen und Zeiten.
* **Gelb (`WEITER`):** Springt zurück zu `1: SCHONEND`.

---

## Kompilieren & Lokal Testen (Linux / Arduino CLI)

### Benötigte Bibliotheken installieren
```bash
arduino-cli core install esp32:esp32
arduino-cli lib install "lvgl" "Adafruit GFX Library" "Adafruit ILI9341"
```

### Firmware lokal kompilieren
```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 \
  --build-property "compiler.cpp.extra_flags=-I." \
  --build-property "compiler.c.extra_flags=-I." \
  --output-dir ./build .
```

### In Wokwi testen (ohne Cloud-Timeout)
1. Wokwi-Projekt mit der `diagram.json` im Browser öffnen.
2. Im Editor **`F1`** drücken und **„Upload Firmware and Start Simulation…“** wählen.
3. Die lokal erstellte Datei `build/honigschleuder_v0.4.5.ino.bin` auswählen.

---

## Anpassungen

* **Eigene Schleuderzeiten & Drehzahlen:** In `programme.h` die Arrays `prog1[]`, `prog2[]` und `prog3[]` anpassen (`{ Drehzahl_Prozent, Richtung, Dauer_Sekunden }`).
* **Farbschema wechseln:** In `farben.h` die Variable `int farbKonzept = 1;` auf `1` (helles Tageslicht-Design) oder `2` (dunkles Ampel-Design) setzen.
