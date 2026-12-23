# Changelog – Honigschleuder Steuerung (ESP32-S3 & LVGL 9)

Alle wichtigen Änderungen an der Benutzeroberfläche und Steuerungslogik der automatischen Honigschleuder.


---

## [v0.9.2] – Aktuell
### Geändert
- **Zeitstrahl (Variante 2):** Bis 8 Phasen sind alle sichtbar. Ab 9 Phasen läuft ein Fenster mit 6 Kästchen mit, die aktuelle Phase bleibt auf dem 3. Kästchen. Seitlich steht, wie viele Phasen nicht sichtbar sind.

### Behoben
- Bei mehr als 12 Phasen wurde „Phase 13/12“ angezeigt. Jetzt werden bis zu 64 Phasen verarbeitet (beide Varianten).

---

## [v0.9.1]
### Geändert
- **Variante 2:** Die eckigen 7-Segment-Ziffern sind durch Montserrat ersetzt (140 px, ab `10:00` 112 px). Alle Ziffern sind gleich breit, damit die Zeit nicht springt.
- **Neue Dateien:** `schrift_zeit_gross.c` und `schrift_zeit_mittel.c` gehören in den Sketch-Ordner.

---

## [v0.9.0]
### Geändert
- **Display 480×320** (ST7796S oder ILI9488) statt ILI9341 320×240. Treiberbibliothek ist jetzt **LovyanGFX**.
- **Darstellung ausgelagert:** Der gesamte Grafik- und Displaycode steht in `anzeige_variante1.h` bzw. `anzeige_variante2.h`. Das Hauptprogramm übergibt nur noch die Struktur `AnzeigeDaten`. Auswahl über `ANZEIGE_VARIANTE` in `honigschleuder.ino`.
- **Zwei Layouts:** Variante 1 mit gewohnter Aufteilung, Variante 2 als Fernanzeige mit großen Ziffern, farbigem Statusbalken und Phasen-Zeitstrahl.

### Hinweis
- In `lv_conf.h` werden zusätzliche Montserrat-Schriften benötigt (16, 18, 20, 24, 28, 36, 48 je nach Variante). Fehlt eine, meldet der Compiler sie.
- Der Wokwi-Schaltplan passt noch zum 320×240-Display.

---

## [v0.8.0]
### Hinzugefügt
- **Temperatur- und Luftfeuchte-Anzeige (DHT22):** Rechts in der Fußzeile, neben dem Fortschrittsbalken, erscheinen Temperatur und relative Luftfeuchte (`22.5°C  48%`) in kleiner, gedämpfter Schrift. Der Fortschrittsbalken wird dafür um 82 px kürzer. Die Anzeige bleibt in allen Menüs sichtbar. Der DHT22 hängt mit der Datenleitung an **GPIO 15**.
- **Gelbe Warnfarbe bei hoher Feuchte:** Ab einer Luftfeuchte von 60 % aufwärts wird der Feuchtewert gelb (Konzept Tageslicht: Bernstein). Verglichen wird der angezeigte, gerundete Wert. Die Schwelle steht in `programme.h` (`LUFTFEUCHTE_WARNUNG_PROZENT`).
- **Neue Einstellung `DHT22 Sensor: JA/NEIN` in `6: SETUP`:** Bei `NEIN` wird nichts gelesen und nichts angezeigt, der Fortschrittsbalken hat wieder die volle Breite wie bisher. Die Einstellung wird dauerhaft gespeichert, Vorgabe ist `NEIN`.
- **Messintervall einstellbar:** `SENSOR_INTERVALL_MS` in `programme.h` (Vorgabe 3000 ms, der DHT22 braucht mindestens 2000 ms, das prüft der Compiler).
- **Robust bei Lesefehlern:** Einzelne Fehler werden übergangen, erst drei Fehler in Folge ersetzen die Anzeige durch `--.-°C  --%`. Nach dem ersten gültigen Wert erscheint sie wieder.

### Geändert
- **`6: SETUP` mit vier Zeilen:** Die Zeilen sind dafür etwas flacher (34 statt 42 px).
- **Wokwi-Schaltplan (`diagramm.json`):** Neuer DHT22 (Datenleitung an GPIO 15). Bauteile und Leitungen sind neu angeordnet, damit keine Leitung Display, Taster, Buzzer oder DHT22 verdeckt.

### Hinweis
- **Benötigte Bibliothek:** `DHT sensor library` von Adafruit (dazu `Adafruit Unified Sensor`). In Wokwi in `libraries.txt` ergänzen.

---

## [v0.7.6]
### Hinzugefügt
- **Fehlerschutz für `programme.h` (zur Compile-Zeit):** Die Phasenzahl der Programme (`schrittAnzahl[]`), die Anzahl der Programme (`ANZAHL_AUTO_PROG`) und die Anzahl der Menüpunkte (`ANZAHL_MODI`) werden jetzt vom Compiler gezählt statt von Hand eingetragen. `MODUS_MANUELL`, `MODUS_INFO` und `MODUS_SETUP` folgen automatisch der Zahl der Programme. Passen `programme[]`, `schrittAnzahl[]` und `modusNamen[]` nicht zusammen, bricht das Übersetzen mit einer verständlichen Meldung ab (`static_assert`), statt zur Laufzeit außerhalb der Arrays zu lesen.
- **Schutz vor ungültigen Zuständen (zur Laufzeit):** `phaseGueltig()` prüft Modus und Phase vor jedem Zugriff auf `programme[]` (Ablaufsteuerung, Anzeige, Motor-Vorgabe). Bei einem ungültigen Zustand stoppt die Steuerung sicher mit Auslauf, statt falsche Werte zu lesen.
- **Motor-Vorgabe abgesichert:** `motorSetze()` schaltet den Antrieb ab, wenn eine Drehzahl ohne gültige Richtung angegeben wird (z. B. Tippfehler in einem Programm). Ungültige Richtungswerte werden auf ±1 normiert.

### Hinweis
- Beim Ergänzen eines Programms in `programme.h` genügt es, `progN[]` anzulegen, es in `programme[]` und `schrittAnzahl[]` einzutragen und in `modusNamen[]` einen Namen zu ergänzen. Die Phasenzahl wird nicht mehr von Hand gezählt.

---

## [v0.7.5]
### Geändert
- **Entprellzeit 50 ms statt 150 ms:** Mit 150 ms wurde bei normalem Tipp-Tempo nur der erste Druck erkannt, weil die Sperre auch nach dem Loslassen gilt (seit v0.5.1). Besonders `TEMPO +` fühlte sich dadurch träge an. Jetzt werden bis etwa 6 Tipps pro Sekunde zuverlässig erkannt, auch bei prellenden Tastern (bis 20 ms).
- **Einstellbar in `programme.h`:** Die Konstante `ENTPRELL_MS` steht jetzt dort (Abschnitt `TASTER`), typisch sind 30 bis 50 ms. Prellen die Taster an der echten Hardware stärker, kann der Wert dort erhöht werden.

### Test
- Rechner-Simulation mit der echten `tasterLesen()`-Funktion: bei Prellen bis 20 ms und je 80 ms Druck und Pause werden alle 10 Tipps erkannt, keine Doppelauslösung in 500 Läufen pro Muster. Langer Druck mit Prellen beim Loslassen: 0 Fehlauslösungen in 5.000 Läufen.

---

## [v0.7.4]
### Behoben
- **Pause und Weiter im Automatikbetrieb:** Beim Fortsetzen ging bisher der Sekundenbruchteil der laufenden Phase verloren (die Restzeit wurde nur in ganzen Sekunden gespeichert). Jede Pause verlängerte die Phase um bis zu knapp 1 s. Jetzt wird beim Pausieren nur der Zeitpunkt gemerkt (`pauseStartMillis`) und beim Fortsetzen die Pausendauer auf die Startzeit der Phase aufgeschlagen. Das ist exakt und überlaufsicher. `pauseRestSek` dient nur noch der Anzeige.
- **Phasenwechsel ohne Drift:** Die nächste Phase beginnt zum exakten Ende der vorherigen (`schrittStartMillis += Dauer`) statt zum Zeitpunkt des nächsten `loop()`-Durchlaufs.

### Test
- 2.000 Programmläufe mit zufälligen Pausen (0 bis 11 pro Lauf, auch direkt vor dem Überlauf von `millis()`): Abweichung der Programmdauer von Soll plus Pausen vorher bis zu 8,05 s, jetzt 0 ms.

---

## [v0.7.3]
### Geändert (intern, keine Funktionsänderung)
- **`5: PROG-INFO` ohne `String`:** Die Zeilen der Programmübersicht werden einzeln per `snprintf` in einen festen Puffer (`infoPuffer`, 384 Byte) geschrieben. Es gibt keine dynamische Speicherverwaltung mehr, damit auch keine Heap-Fragmentierung auf dem ESP32. Die Ausgabe ist zeichengleich zur bisherigen. Die frühere Begrenzung auf 45 Zeilen entfällt, die Zeilenzahl wird berechnet.
- **Lauf-Ende zentral in `beendeLauf(regulaer)`:** Programmende, Timer-Ende und Abbruch mit Rot rufen nur noch diese eine Funktion auf. Sie setzt alle Laufzustände zurück (Lauf, Pause, Handbetrieb, Timer, Tempo-Wunsch) und startet den Auslauf mit dem passenden Ton. Die Variablen `fertigMeldung` und `auslaufRegulaer` sowie die Zustandserkennung für den Stopp in `loop()` entfallen. Es kann dadurch kein falscher Ton nach dem Auslauf mehr entstehen.
- **Rot im Stand ohne Wirkung:** Rot löst nur noch dann einen Abbruch und Auslauf aus, wenn tatsächlich ein Lauf aktiv ist.

---

## [v0.7.2]
### Geändert (intern, keine Funktionsänderung)
- **Tastenlogik zusammengefasst:** Die dreimal fast gleich geschriebene Tasterabfrage ist durch eine gemeinsame `Taster`-Struktur und die Funktion `tasterLesen()` ersetzt. Sie erkennt Druck, Loslassen und gehaltene Taste und entprellt (150 ms) sowohl beim Drücken als auch beim Loslassen. Die Konstante `ENTPRELL_MS` steht an einer Stelle.
- **Eine Funktion pro Taster:** `behandleRot()`, `behandleGelb()` und `behandleGruen()` enthalten die jeweilige Bedienlogik, `pruefeTaster()` liest nur noch ein und ruft sie auf. Die Bedienung bleibt unverändert.

---

## [v0.7.1]
### Hinzugefügt
- **Ton beim Start:** Aufsteigender Doppelton, sobald ein Programm oder der Handbetrieb startet (ersetzt dabei den Tastenklick).
- **Ton bei Beginn des Auslaufs:** Nach regulärem Ende (Programm oder Timer) ein fallender Doppelton.
- **Ton bei Tempo-Übernahme:** Doppelklick, sobald der 3-Sekunden-Countdown abgelaufen ist und die neue Drehzahl übernommen wird.

### Geändert
- **Abbruch mit Rot:** Sofort ein langer, tiefer Ton (statt des Klicks). Bei `BEREIT` ertönt danach **immer 3× Piepen**, auch nach einem Abbruch.
- **Zuordnung zu den Einstellungen:** `Ton Tastendruck` steuert Klick, Start-Doppelton und Doppelklick bei Tempo-Übernahme. `Ton Programmende` steuert den Ton bei Beginn des Auslaufs und das 3× Piepen bei `BEREIT`.
- **Tonhöhen an einer Stelle:** Die Frequenzen stehen als Konstanten (`TON_BEREIT_HZ`, `TON_START_TIEF_HZ`, `TON_START_HOCH_HZ`, `TON_ABBRUCH_HZ`) am Anfang des Buzzer-Blocks im Sketch.

---

## [v0.7.0]
### Hinzugefügt
- **Motor-Abschaltung beim Bremsen:** Beim Herunterfahren auf Stillstand wird der Motor unter **30 %** abgeschaltet, die Trommel läuft danach von selbst aus. Der Wert steht in `programme.h` (`MOTOR_ABSCHALT_SCHWELLE_PROZENT`). Tempo-Wechsel nach unten (z. B. 60 % → 45 %) sind davon nicht betroffen.
- **Anzeige `AUSLAUF` → `BEREIT`:** Nach jedem Stopp (Programmende, Timer-Ende, Abbruch mit Rot) zeigt das Display **5 s** lang `AUSLAUF` mit Countdown (`BEREIT IN 5 s`), danach den Bereit-Zustand und einen Ton. Während des Auslaufs sind alle Tasten gesperrt. Die Dauer steht in `programme.h` (`AUSLAUF_ANZEIGE_SEK`).
- **Ton bei `BEREIT`:** Nach regulärem Ende (Programm oder Timer) 3× Piepsen, nach Abbruch mit Rot ein langer, tieferer Ton. Beides gehört zur Einstellung `Ton Programmende` in `6: SETUP`.

### Geändert
- **Auslaufphasen auf 5 s:** Die Wende-Pausen (0 %) in allen drei Automatikprogrammen dauern jetzt 5 s statt 3 s. Die Gesamtlaufzeiten und die Anzeige in `5: PROG-INFO` ändern sich entsprechend.
- **Kein `FERTIG!`-Bildschirm mehr:** Er wird durch den Ablauf `AUSLAUF` → `BEREIT` ersetzt. Das 3× Piepsen kommt jetzt erst am Ende des Auslaufs statt sofort beim Stopp.

---

## [v0.6.0]
### Hinzugefügt
- **Zentrale Motorsteuerung (`motorSetze()`):** Die Ablaufsteuerung (Automatikprogramme, Handbetrieb, Pause, Stopp, Timer-Ende) gibt nur noch Soll-Drehzahl und -Richtung vor. Die Ansteuerung der echten Hardware (PWM für die Drehzahl, Ausgang für die Richtung) kommt später an eine einzige Stelle, in `motorHardwareSetze()`; bisher ist sie ein Platzhalter.
- **Rampe für Anlauf, Tempo-Wechsel und Auslauf:** Die Drehzahl folgt der Vorgabe in Schritten von **5 % alle 200 ms** (0 → 100 % in 4 s). Das gilt für Start, Tempo-Wechsel, Pause/Weiter, Timer-Ende und Stopp durch Rot. Schrittgröße und Intervall stehen in `programme.h` (`RAMPE_SCHRITT_PROZENT`, `RAMPE_INTERVALL_MS`).
- **Richtungswechsel nur im Stillstand:** Bei einer neuen Drehrichtung fährt die Trommel zuerst auf 0 % herunter, schaltet dann um und läuft wieder hoch.

### Hinweis
- Die Phasenzeiten der Automatikprogramme laufen weiterhin nach der Uhr. Ist ein Auslauf (0 %) kürzer als die Rampe (z. B. 90 % → 0 % braucht 3,6 s bei 3 s Auslaufphase), beginnt die nächste Phase, bevor die Trommel steht. Die neue Richtung wird dann erst im Stillstand übernommen.

---

## [v0.5.2]
### Geändert
- **Handbetrieb ohne Stufen-/Phasenanzeige:** Die Anzeige `STUFE 1/6` (bzw. `Stufe 1/6 30%` in der kleinen Zeile) ist entfallen, da sie wie ein Phasenzähler wirkte. Stattdessen zeigt die große Kachel ohne Timer die **Laufzeit** (hochzählend, `LAUFZEIT 0:42`) und mit Timer wie bisher die **Restzeit**. Die kleine Zeile zeigt nur noch `Tempo: 45%`.

---

## [v0.5.1]
### Geändert
- **Tempo-Countdown im Handbetrieb:** Ein Druck auf Gelb (`TEMPO +`) erhöht die Drehzahl nicht mehr sofort. Stattdessen läuft ein **3-Sekunden-Countdown** (`Tempo 45% in 3s` unter dem Tacho), danach wird die Wunschstufe übernommen. Jeder weitere Gelb-Druck setzt die nächste Stufe und startet den Countdown **neu**; so lassen sich mehrere Stufen auf einmal überspringen. Der Umlauf von 100 % auf 30 % bleibt erhalten, läuft aber über denselben Countdown.
- **Grün = `ABBRUCH` während des Countdowns:** Verwirft die Wunschstufe, die Drehzahl bleibt unverändert.
- **Werte in Sekunden und Prozent in `programme.h`:** Timer-Laufzeiten (`manuellTimerSekunden[]`, vorher Minuten), Tempo-Stufen (`manuellStufen[]`) und die Wartezeit (`MANUELL_TEMPO_WARTEZEIT_SEK`) lassen sich dort einfach ändern. Die Anzahl der Einträge wird automatisch gezählt. Die Anzeige des Timers erfolgt als `M:SS`.

### Behoben
- **Langer Gelb-Druck im Lauf:** Das Weiterschalten des Timers ist nur noch in der Vorwahl möglich, nicht mehr bei laufender Schleuder. Ein beim Start noch gehaltenes Gelb löst danach nichts mehr aus.
- **Prellen beim Loslassen:** Bei allen drei Tastern (Gelb, Grün, Rot) wird die Entprellzeit auch beim Loslassen neu gestartet. Ein Nachprellen nach langem Drücken zählt nicht mehr als neuer Tastendruck.

---

## [v0.5.0]
### Hinzugefügt
- **Akustischer Signalgeber (passiver Piezo-Buzzer an GPIO 7):** Kurzer Klick bei jedem Tastendruck und **3× Piepsen** am Programmende (`FERTIG!`) sowie beim Ablauf des Timers im Handbetrieb. Die Ausgabe läuft nicht-blockierend über eine kleine Ton-Warteschlange, die Anzeige und die Tasterabfrage bleiben dadurch flüssig.
- **Neuer Menüpunkt `6: SETUP`:** Einstellungen direkt am Gerät, ohne neu zu flashen:
  - **Farbkonzept** (Tageslicht / Ampel) wird sofort live umgeschaltet.
  - **Ton Tastendruck** Ein/Aus.
  - **Ton Programmende** Ein/Aus.
  - Bedienung: Grün öffnet, Gelb wechselt die Zeile, Grün ändert den Wert, Rot geht zurück.
  - Alle Einstellungen werden dauerhaft im Flash (`Preferences`) gespeichert und bleiben nach dem Ausschalten erhalten.
- **Timer im Handbetrieb (`4: MANUELL`):** Im Untermenü schaltet ein **langer Druck auf Gelb** (ca. 0,6 s) die Laufzeit durch (`AUS` → `2` → `3` → `5` min); ein kurzer Druck wechselt weiterhin die Richtung. Während des Laufs zeigt die große Kachel die Restzeit, nach Ablauf stoppt die Schleuder selbstständig, der Buzzer piept 3× und `FERTIG!` erscheint.

### Geändert
- **Anzeige bei abgelaufenem Handbetrieb-Timer:** Eigene Softkeys (`RICHTUNG` / `NEU` / `ZURUECK`) und Statustext `Timer um`.
- **Intern:** Die Ansicht wird über `setzeAnsicht()` umgeschaltet (Betrieb / Programm-Info / Setup), neue Konstanten `MODUS_SETUP`, `manuellTimerMinuten[]` und `ANZAHL_TIMER` in `programme.h`.

---

## [v0.4.6.1]
### Geändert & Verbessert
- **Kompakte 12px-Schrift in `5: PROG-INFO`:** Die Schriftgröße in der Programmübersicht wurde auf `LV_FONT_MONTSERRAT_12` reduziert und die Zeilenaufteilung (8 Zeilen pro Seite) so angepasst, dass jeweils ein komplettes Programm inklusive aller Phasen vollständig auf eine Seite passt.

---

## [v0.4.6]
### Geändert & Bereinigt
- **„TEMPO“-Label bei Pause ausgeblendet:** Während der Pause wird das kleine Label `TEMPO` unter dem Schriftzug `PAUSE` im Tacho ausgeblendet und beim Fortsetzen wieder eingeblendet.
- **Sauberer Header in der Programmauswahl:** In der Auswahlansicht wird oben rechts nur noch die ausgeschriebene Phasenanzahl (`6 Phasen`) ohne angehängte Versionsnummer angezeigt.

---

## [v0.4.5]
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
