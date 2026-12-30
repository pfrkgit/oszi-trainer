# Anschlüsse ESP32-4848S040, Platine V1.3

Stand 29.12.2026. Abgelesen an Fotos eines Boards (Aufdruck V1.3 und 2642) und am Schaltplan, nicht mit dem Multimeter gemessen. GND, GPIO40 und GPIO2 sind am Oszilloskop bestätigt (30.12.2026).

Blickrichtung: von hinten in das offene Gerät, Aufdruck „ESP32-4848S040“ lesbar, USB links. Pins von oben nach unten.

## H1, schwarze Buchsenleiste 2 × 4

| linke Reihe | rechte Reihe |
| --- | --- |
| GND (Pin 1) | GND (Pin 2) |
| GPIO40, relay1 (Pin 3) | RXD, GPIO44 (Pin 4) |
| GPIO2, relay2 (Pin 5) | TXD, GPIO43 (Pin 6) |
| GPIO1, relay3 (Pin 7) | 5 V (Pin 8) |

Die rechte Reihe und GND links sind auf der Platine beschriftet. Die drei GPIOs links stammen aus dem Schaltplan.

## Weiße Stecker, Raster 1,25 mm

| Stecker | Pins von oben nach unten | Zweck |
| --- | --- | --- |
| P1, rechts oben | GND, RX (GPIO44), TX (GPIO43), +5 V | Strom und serielle Schnittstelle |
| P6 „BAT“, rechts unten | B−, B+ | Li-Ion-Zelle, geladen über IP5306 |
| P7 „speak“, links | beide Lautsprecherpole | Verstärker, hier nicht mit dem ESP verbunden |

**Achtung Akku:** Auf Platine V1.0 sind B− und B+ andersherum beschriftet. Immer nach dem Aufdruck der eigenen Platine gehen und vor dem Anstecken messen: B− hat Durchgang zu GND.

**Sensoren:** keine. Weder im Schaltplan noch auf dem Foto der V1.3 gibt es einen Temperatur- oder Feuchtesensor. Nur der ESP32-S3 misst seine eigene Chiptemperatur.

**Laden:** über USB-C. Laut Schaltplan geht das 5-V-Netz (USB-C, P1, H1) auf VIN des IP5306, der lädt die Zelle an P6 und versorgt daraus das Board (VOUT-BAT). SW1 liegt am Eingang KEY des IP5306. Seine LED-Ausgänge sind nicht angeschlossen und keine Leitung geht zum ESP32: Es gibt keine Ladeanzeige, und die Firmware kann den Akkustand nicht lesen. Ladestrom, Verhalten von SW1 und Umschalten beim Abziehen von USB sind nicht geprüft.

TX und RX sind an P1, H1 und am USB-Chip CH340C dieselben Leitungen.

## Widerstände auf diesem Board

- R25, R26, R27 bestückt (0 Ω): GPIO40, 2 und 1 liegen an H1. Kein Umbau nötig.
- R21, R22, R23 leer: Der Audioverstärker bekommt kein Signal.
- D1 ist ein 0-Ω-Widerstand statt der Diode im Schaltplan: USB und 5-V-Netz sind direkt verbunden, also nie zwei 5-V-Quellen gleichzeitig.
- R6 und R7: 0 Ω. TX und RX gehen ohne Schutzwiderstand an P1.

## Weitere Punkte

- Testpunkte: S3 = 3,3 V, S4 = GND, S1 = Ausgang des IP5306 (VOUT-BAT), S2 = GND. H1 und P1 führen keine 3,3 V.
- P2 (unbestückt): RXD, TXD, GPIO9, RST, GND, 3,3 V. GPIO9 ist vom Display belegt.
- SD-Steckplatz: GPIO42 (CS), 47 (MOSI), 48 (CLK), 41 (MISO). 47 und 48 braucht auch das Display beim Start.
- Tasten BOOT und RST sitzen innen oben, SW1 neben USB gehört zum Akku-Chip.
- Modul: SparkleIoT ESP32-S3, N16R8 (16 MB Flash, 8 MB PSRAM), externe Antenne im Gehäuserand.
- Front mit Gehäuse 86,5 × 86,5 × 13,6 mm.

## Quellen

- Foto V1.3: `../../bilder/board-rueckseite.jpg`
- Schaltplan (Platinenversion nicht angegeben): https://github.com/ha5dzs/Guition-ESP32-4848S040-platformio/tree/HEAD/docs
- Datenblatt, Pinliste, Maße: https://github.com/NorthernMan54/ESP32-4848S040
- Foto V1.0: https://homeding.github.io/boards/esp32s3/panel-4848S040.htm
- Original des Herstellers (nicht geladen): http://pan.jczn1688.com/pd/1/ESP32%20module/4.0inch_ESP32-4848S040.zip
