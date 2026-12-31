# Oszi-Trainer

![Der Oszi-Trainer im gedruckten Gehäuse neben einem Hantek DSO2D15](bilder/trainer-am-hantek.jpg)

Ein Übungsgerät fürs Oszilloskop auf einem 4-Zoll-Touchdisplay mit ESP32-S3 (Guition ESP32-4848S040). Es gibt Signale auf zwei Kanälen aus, stellt dazu Messaufgaben, nennt die passenden Einstellungen am Oszilloskop und prüft die eingegebenen Messwerte.

> Based on ScopeBuddy by Johannes Börnsen — https://github.com/johannesboernsen/ScopeBuddy

Dies ist eine eigenständige Abwandlung und keine offizielle ScopeBuddy-Version. Den Code und das 3D-Modell hat eine KI (Claude) nach meinen Vorgaben geschrieben, ausprobiert und gemessen habe ich am echten Gerät.

*English summary: [below](#english).*

| 3D-Modell von vorn | von hinten |
| --- | --- |
| ![Gehäuse von vorn, 3D-Render](bilder/render-vorn.jpg) | ![Gehäuse von hinten, 3D-Render](bilder/render-hinten.jpg) |

## Was es kann

- 23 Lektionen in drei Stufen: Frequenz, Tastgrad, Pulsbreiten, Burst, Servosignal, Frequenzteiler, UART, I²C, SPI, Manchester und mehr
- **Einstellhilfe:** nennt Zeitbasis, Trigger, Holdoff und Nulllinie und zeigt, wie das Bild auf dem Oszilloskop aussehen soll
- Messwerte eingeben und prüfen lassen, bis zu 6 Profile merken sich den Fortschritt
- Rechteck-Test von 10 Hz bis 1 MHz
- Bedienung nur über Touch, Oberfläche auf Deutsch

![Oberfläche](bilder/oberflaeche.png)

## Stand

Firmware 0.3.1 vom 30.12.2026.

| Teil | Stand |
| --- | --- |
| Display, Touch, Bedienung | läuft auf Platine V1.3 |
| Am Oszilloskop gemessen und richtig | Rechteck 1 kHz auf beiden Kanälen, „Periodisches Signal“ (leicht, mittel), „Burst“ (leicht), „Frequenzteiler“ (leicht) |
| Übrige Lektionen | nur am PC geprüft, noch nicht gemessen |
| Gehäuse | gedruckt, das Display passt genau. An den Seitenwänden sind deutliche Rillen zu sehen. Bodenplatte, Polklemmen, BNC-Buchsen und Verkabelung sind eingebaut, beide Kanäle kommen am Oszilloskop an |

![Messung am Oszilloskop: Frequenzteiler, 1000 Hz und 500 Hz](bilder/messung-frequenzteiler.jpg)

## Nachbauen

1. **Board:** Guition ESP32-4848S040 (ESP32-S3, 16 MB Flash, 8 MB PSRAM, 480 × 480). Geprüft ist nur Platine V1.3.
2. **Firmware:** im Browser installieren: **https://pfrkgit.github.io/oszi-trainer** (Chrome oder Edge am PC). Selbst bauen: [firmware/README.md](firmware/README.md).
3. **Anschluss:** [doku/verkabelung.md](doku/verkabelung.md). Zum Ausprobieren reichen drei Steckkabel.
4. **Gehäuse:** Druckdateien und Teileliste in [gehaeuse/](gehaeuse/README.md).

| Signal | Pin an Buchse H1 |
| --- | --- |
| CH1 (gelb) | GPIO40 |
| CH2 (grün) | GPIO2 |
| Masse | GND |

![Stiftleiste an Buchse H1 auf der Rückseite des Displays, 3D-Render](bilder/anschluss-nah.jpg)

Die Ausgänge liefern 3,3 V. Nur Messgeräte anschließen, keine Last und keine fremde Spannung.

## Nur am Display interessiert?

Wer das ESP32-4848S040 mit ESP-IDF 6.1 und LVGL 9.6 zum Laufen bringen will, braucht nur diese Dateien:

- [firmware/main/board.c](firmware/main/board.c): Startsequenz des ST7701, RGB-Bus, Touch GT911, Hintergrundlicht, LVGL
- [firmware/main/include/pins.h](firmware/main/include/pins.h): alle Pins
- [firmware/sdkconfig.defaults](firmware/sdkconfig.defaults) und [firmware/main/idf_component.yml](firmware/main/idf_component.yml): Einstellungen und Komponenten
- [doku/board-4848S040/anschluesse.md](doku/board-4848S040/anschluesse.md): Stecker, Bestückung und Fallen der Platine

## English

Oszi-Trainer is an oscilloscope practice device for the Guition ESP32-4848S040 (ESP32-S3, 4", 480 × 480). It outputs 3.3 V test signals on two channels, sets measuring tasks, suggests scope settings and checks your readings. The user interface and documentation are in German. It is a modified version based on ScopeBuddy, not an official release. Install it from your browser (Chrome or Edge) at https://pfrkgit.github.io/oszi-trainer.

If you only need the display running on ESP-IDF 6.1 with LVGL 9.6, look at `firmware/main/board.c` (ST7701 init sequence, RGB timing, GT911 touch, backlight) and `firmware/main/include/pins.h`:

| Function | GPIO |
| --- | --- |
| LCD SPI CS / SCK / SDA | 39 / 48 / 47 |
| LCD PCLK / DE / VSYNC / HSYNC | 21 / 18 / 17 / 16 |
| LCD B0–B4 | 4, 5, 6, 7, 15 |
| LCD G0–G5 | 8, 20, 3, 46, 9, 10 |
| LCD R0–R4 | 11, 12, 13, 14, 0 |
| Backlight | 38 |
| Touch SDA / SCL | 19 / 45 |
| Free on header H1 | 40, 2, 1 |

The pixel clock is 12 MHz. Tested on board revision V1.3 only.

## Lizenz

Der Quelltext ist offen einsehbar und darf privat, in Schule, Verein und Lehre genutzt, geändert und weitergegeben werden. **Geräte und Bausätze dürfen nicht mit Gewinn verkauft werden.** Es gilt die ScopeBuddy Community License 1.0, Einzelheiten und fremde Teile stehen in [LICENSE.md](LICENSE.md).
