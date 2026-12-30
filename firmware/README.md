# Oszi-Trainer (Arbeitstitel), Firmware 0.3.1

Übungsgerät fürs Oszilloskop auf dem Guition ESP32-4848S040. Es gibt 3,3-V-Signale auf zwei Kanälen aus, stellt Messaufgaben, sagt die passenden Einstellungen am Oszilloskop an und prüft die eingegebenen Messwerte.

Stand 30.12.2026: 0.3.1 ist auf dem Board (Platine V1.3) aufgespielt. Am Oszilloskop gemessen und richtig: Rechteck-Test 1 kHz auf beiden Kanälen, „Periodisches Signal“ (leicht und mittel), „Burst“ und „Frequenzteiler“ (leicht). **Die übrigen Lektionen sind nur am PC geprüft.** Bilder: `../bilder/oberflaeche.png`.

## Anschluss

| Tastkopf | Buchsenleiste H1, linke Reihe |
| --- | --- |
| Masse beider Tastköpfe | GND (1. von oben) |
| CH1 | GPIO40 (2. von oben) |
| CH2 | GPIO2 (3. von oben) |

Blickrichtung und alle Stecker: `../doku/board-4848S040/anschluesse.md`. Nur Oszilloskop-Tastköpfe anschließen, keine Last. Ohne Schutzwiderstände die Ausgänge nicht kurzschließen. Fester Aufbau mit Widerständen: `../doku/verkabelung.md`.

## Aufspielen

Ohne Bauen, im Browser: https://pfrkgit.github.io/oszi-trainer. Zum Selbstbauen weiter hier.

Braucht Windows und [ESP-IDF 6.1](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/get-started/index.html). Den Ordner von ESP-IDF einmal in die Datei `esp-idf-pfad.txt` neben `flashen.ps1` schreiben, mit `-Idf` angeben oder in der Umgebungsvariable `IDF_PATH` haben. Unter Linux und macOS geht `idf.py build flash` (nicht ausprobiert).

Board per USB anschließen, dann in PowerShell in diesem Ordner:

```powershell
powershell -ExecutionPolicy Bypass -File .\flashen.ps1 -Sichern -Monitor
```

- `-Sichern` speichert vorher den ganzen Flash (16 MB) nach `sicherung\`. Nur beim ersten Mal nötig, damit die Firmware ab Werk erhalten bleibt.
- `-Monitor` zeigt danach die Meldungen des Boards, Ende mit Strg+T, dann X. Erwartet: `Bereit. CH1 = GPIO40, CH2 = GPIO2`.
- Der Anschluss wird am Namen „CH340“ erkannt, sonst `-Port COM5` angeben.
- Startet das Flashen nicht: BOOT halten, RST kurz drücken, BOOT loslassen, neu versuchen.

Werksfirmware zurückspielen, in einer ESP-IDF-Umgebung:

```powershell
python -m esptool --chip esp32s3 --port COM5 write-flash 0 sicherung\flash-DATUM.bin
```

## Bedienung

1. Stufe (Leicht, Mittel, Schwer) und Lektion wählen, oder „Zufall“. Das Signal startet sofort. Die Stufe ändert das Signal (krummere Werte, bei manchen Lektionen auch kürzere Zeiten oder längere Folgen), nicht die Liste und nicht die Hilfen.
2. **Aufgabe**: was anzuschließen und zu messen ist.
   Farben unter „Einstellen“ und „Bild“: Gelb = CH1, Grün = CH2 (wie am Hantek DSO2D15), Orange = Triggerlinien, Weiß = ohne Bedeutung. Der Trigger hat die Farbe seines Kanals.
3. **Einstellen**: Zeitbasis, Trigger, Modus, Holdoff, Triggerlage, Nulllinie, je für Überblick und Detail. Detail ist dasselbe Signal mit schnellerer Zeitbasis, damit die gesuchte Größe groß im Bild steht.
4. **Bild**: so soll der Schirm aussehen.
5. **Prüfen**: Wert antippen und eingeben. Einheit umschaltbar (µs/ms, Hz/kHz). Sind alle drei Werte ohne „Lösung zeigen“ richtig, wird die Stufe in der Liste grün.

Knopf oben rechts: neues Signal derselben Lektion. Zurück zur Liste schaltet beide Ausgänge auf LOW.

### Einstellungen (Zahnrad oben rechts)

- **Profile**: bis zu 6, Name bis 12 Zeichen. Antippen wählt das Profil. Die Knöpfe unten gelten für das gewählte: Umbenennen, Zurücksetzen (nur der Fortschritt), Löschen (das letzte Profil bleibt immer).
- **Rechteck-Test**: gleiches Rechteck auf CH1 und CH2, 10 Hz bis 1 MHz in Schritten 1-2-5, 25, 50 oder 75 % HIGH. Nennt Periodendauer, HIGH-Zeit und die Einstellungen am Oszilloskop. Auch zum Abgleich des Tastkopfs. Zurück schaltet beide Ausgänge auf LOW.
- **Messkabel** (ab 0.3.0): Klemmen, Tastkopf 1× oder 10×. Ändert nur die Hinweise in den Aufgaben und beim Rechteck-Test, nicht das Signal. Gilt für das Gerät.
- **Helligkeit**: 5 bis 100 %.
- **Display ausschalten**: nie, nach 5, 15 oder 30 Minuten ohne Berührung. Das Signal läuft weiter. Die Berührung zum Wecken löst nichts aus.
- **Hilfen zeigen**: aus blendet „Einstellen“ und „Bild“ in den Aufgaben aus, zum Üben ohne Vorgabe. Gilt je Profil.
- **Geräteinfo**: Firmware, Chiptemperatur, gefundene I2C-Bausteine. Die Chiptemperatur ist nicht die Raumtemperatur. Das Board hat keinen Temperatur- oder Feuchtesensor.
- **Alles zurücksetzen**: löscht alle Profile und Einstellungen, mit Rückfrage.

Alles liegt im Flash (NVS) und bleibt ohne Strom und beim Aufspielen einer neuen Version mit `flashen.ps1` erhalten. Der Fortschritt aus 0.1.0 wird beim ersten Start zu „Profil 1“.

Startet das Gerät nicht mehr bis zum Menü, lässt sich der Speicher auch per USB löschen (Bereich `nvs`), in einer ESP-IDF-Umgebung, Port anpassen. Nicht ausprobiert:

```powershell
python -m esptool --chip esp32s3 --port COM5 erase-region 0x9000 0x6000
```

## Prüfen am PC

Braucht die Visual Studio Build Tools 2022.

```powershell
powershell -ExecutionPolicy Bypass -File .\test\test.ps1
```

```powershell
powershell -ExecutionPolicy Bypass -File .\test\bilder.ps1
```

- `test.ps1`: 20.700 zufällige Aufgaben. Misst jeden Lösungswert unabhängig am Signal nach, spielt den Trigger mit Holdoff durch und prüft, ob die Folge in den RMT-Speicher passt. Dazu Profile und Einstellungen samt Neustart und Übernahme aus 0.1.0 und 0.2.0.
- `bilder.ps1`: startet die echte Oberfläche am PC, bedient alle 23 Lektionen in 3 Stufen und das Zahnrad-Menü, meldet zu lange Texte, legt Bilder in `test\bau\bilder\` ab. Braucht `managed_components\`, also vorher einmal bauen.

## Herkunft und Lizenz

| Teil | Quelle |
| --- | --- |
| `main/scopebuddy_lessons.c`, `.h` | [HeadlessScopeBuddy](https://github.com/TerenceKill/HeadlessScopeBuddy) `8ffea9d`, abgeleitet von [ScopeBuddy](https://github.com/johannesboernsen/ScopeBuddy), Copyright (c) 2026 Johannes Börnsen. ScopeBuddy Community License 1.0, Text in `lizenzen/` |
| Startsequenz in `main/board.c` | [Arduino_GFX](https://github.com/moononournation/Arduino_GFX), `st7701_type9_init_operations`, BSD-Lizenz, Text in `lizenzen/` |
| Aufbau von `main/board.c` | angelehnt an [ScopeBuddy 7 Port](https://github.com/timbrauer0711/ScopeBuddy-7-Port) `dfae3ad` |
| `main/schrift/` | Montserrat und Font Awesome 5 (OFL 1.1), DejaVu Sans (eigene Lizenz), aus LVGL 9.6.1. Texte in `lizenzen/` |
| Rest | neu geschrieben. Aus dem ScopeBuddy-Ordner `peripheral/` (Material von Elecrow ohne Lizenz) ist nichts übernommen |

Änderungen an den Lektionen gegenüber HeadlessScopeBuddy (29. und 30.12.2026): Pins; Manchester jetzt nach IEEE 802.3 (dort stand IEEE, erzeugt wurde die umgekehrte Zuordnung); I2C ohne Einbrüche auf SDA zwischen zwei 1-Bits und mit 12 statt 2 Takten Pause, damit der Trigger einrastet; zwei Erklärungstexte gekürzt.
