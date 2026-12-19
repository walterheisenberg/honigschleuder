# Changelog – Honigschleuder Steuerung (ESP32-S3 & LVGL 9)

Alle wichtigen Änderungen an der Benutzeroberfläche und Steuerungslogik der automatischen Honigschleuder.


---

## [v0.4.6.1] – Aktuell
### Geändert & Verbessert
- **Kompakte 12px-Schrift in `5: PROG-INFO`:** Die Schriftgröße in der Programmübersicht wurde auf `LV_FONT_MONTSERRAT_12` reduziert und die Zeilenaufteilung (8 Zeilen pro Seite) so angepasst, dass jeweils ein komplettes Programm inklusive aller Phasen vollständig auf eine Seite passt.

---

## [v0.4.6]
### Geändert & Bereinigt
- **„TEMPO“-Label bei Pause ausgeblendet:** Während der Pause wird das kleine Label `TEMPO` unter dem Schriftzug `PAUSE` im Tacho ausgeblendet und beim Fortsetzen wieder eingeblendet.
- **Sauberer Header in der Programmauswahl:** In der Auswahlansicht wird oben rechts nur noch die ausgeschriebene Phasenanzahl (`6 Phasen`) ohne angehängte Versionsnummer angezeigt.

---

## [v0.4.5] – Aktuell
### Behoben & Verbessert
- **Taster-Flankenerkennung (`HIGH -> LOW`):** Alle drei Hardware-Taster (Gelb, Grün, Rot) lösen Aktionen nur noch beim einmaligen Drücken aus und müssen vor einer erneuten Auslösung wieder losgelassen werden.
- **Pause-Funktion repariert:** Verhindert doppeltes Auslösen bei längerem Tastendruck (insbesondere in der Wokwi-Simulation), sodass `START` → `PAUSE` → `WEITER` zuverlässig umschaltet.

---

## [v0.4.4]
### Hinzugefügt & Geändert
- **Seitenweises Blättern in `5: PROG-INFO`:** Die Tasten **GRÜN (`↓ SEITE`)** und **ROT (`↑ SEITE`)** springen jeweils eine komplette Seite (7 Zeilen) vor oder zurück statt nur eine einzelne Zeile.
- **Versionsanzeige im Info-Menü:** Oben rechts wird die aktuelle Softwareversion zusammen mit der Seitenzahl angezeigt (`v0.4.4 S.1/4`), ergänzt durch eine Kopfzeile mit Imkereinamen und Version.
- **Bereinigte Programmauswahl:** In der Auswahlansicht (Stand) wird nur noch die Gesamtdauer groß (`48px`) angezeigt; die kleine Unterzeile `Gesamt: M:SS` erscheint ausschließlich während des laufenden oder pausierten Programms.

---

## [v0.4.3]
### Hinzugefügt
- **Startbildschirm (Splash-Screen):** Beim Einschalten erscheint für 2 Sekunden eine im Speicher generierte goldene Honigwaben-Grafik mit dem Titel **„Imkerei Lindlein“** und der automatisch aus `FW_VERSION` ausgelesenen Softwareversion.
- **Neuer Menüpunkt `5: PROG-INFO`:** Übersicht aller Automatikprogramme, Gesamtlaufzeiten und einzelnen Phasen (Richtung, Drehzahl, Dauer) hinter dem manuellen Modus.

### Geändert
- **Optimierte Zeitaufteilung:** Die rückwärts laufende **Gesamt-Restzeit** steht groß (`48px`) in der rechten Zeit-Kachel; die rückwärts laufende **Phasenzeit** steht kompakt (`14px`) direkt unter dem Drehzahl-Tacho.

---

## [v0.4.2]
### Hinzugefügt
- **Gesamt-Restzeit:** Anzeige der rückwärts laufenden Gesamtzeit des gewählten Automatikprogramms im Display.

---

## [v0.4.1]
### Behoben & Hinzugefügt
- **Farb-Korrektur (RGB565):** Der unnötige Byte-Swap (`lv_draw_sw_rgb565_swap`) wurde entfernt, wodurch Gelb, Grün, Rot und Blau exakt dargestellt werden und das Rendering schneller läuft.
- **Berechnung der Gesamt-Restzeit:** Dynamische Berechnung der verbleibenden Gesamtzeit über alle restlichen Phasen hinweg.

---

## [v0.4]
### Hinzugefügt
- **Karten-Layout (Cards):** Strukturierte Kacheln auf der rechten Bildschirmseite für Status/Richtung und Zeit mit abgerundeten Ecken und dynamischer Rahmenfarbe (Grün bei Lauf, Gelb bei Pause, Rot bei Auslauf).
- **Große Zeitanzeige (`48px`):** Aktivierung von `LV_FONT_MONTSERRAT_48` in `lv_conf.h` für maximale Lesbarkeit aus der Entfernung.
- **Farbige Softkey-Buttons:** Drei farbige Funktions-Buttons (Gelb, Grün, Rot) am unteren Bildschirmrand passend zu den Hardware-Tastern inklusive automatischem Ausgrauen inaktiver Tasten.

---

## [v0.3] – UI v3 & Modularisierung
### Hinzugefügt & Geändert
- **Modularer Aufbau:** Auslagerung der Konfigurationen in eigene Header-Dateien (`programme.h` für Programme & Stufen, `farben.h` für Farbkonzepte).
- **Untermenü für `4: MANUELL`:** Öffnen mit Grün, Vorwahl von `RECHTS` / `LINKS` mit Gelb, Start bei `30 %` mit Grün, stufenweises Hochschalten (`30 %` bis `100 %`) mit Gelb während des Laufs, Stopp/Zurück mit Rot.
- **Große Richtungspfeile & grauer Tacho-Ring:** Besserer Kontrast des grünen Fortschrittsbogens auf mittelgrauem Hintergrund sowie große Pfeilsymbole neben der Drehrichtung.

---

## [v0.2] – UI v2
### Hinzugefügt & Optimiert
- **Zwei umschaltbare Farbkonzepte:** Wechsel über `farbKonzept` zwischen *Konzept 1 (Tageslicht / E-Ink)* und *Konzept 2 (Industrie-Ampel)*.
- **Performance-Optimierung:** Umstellung auf Hardware-SPI (40 MHz), Vergrößerung des LVGL-Zeichenpuffers (`1/4` Bildschirmfläche) und Neuzeichnen nur bei tatsächlichen Wertänderungen.
- **Schlanke `lv_conf.h`:** Deaktivierung ungenutzter LVGL-Widgets und Vektor-Engines für deutlich kürzere Kompilierzeiten.

---

## [v0.1] – Erster Prototyp
### Hinzugefügt
- **Portierung auf ESP32-S3 & LVGL 9:** Umbau des ursprünglichen Arduino-Nano-Sketches (128×64 OLED) auf ein 320×240 ILI9341-Farbdisplay mit rundem Drehzahl-Tacho (Arc), Fortschrittsbalken und 3-Taster-Steuerung für Wokwi.
