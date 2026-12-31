# Pultgehäuse

![Vorderseite, 3D-Render](../bilder/render-vorn.jpg)

![Rückseite, 3D-Render](../bilder/render-hinten.jpg)

> **Stand 31.12.2026.** Das Gehäuse ist einmal ohne Stützen gedruckt, das Display passt genau. An den Seitenwänden sind deutliche waagerechte Rillen zu sehen, vermutlich durch unterschiedlich lange Schichtzeiten. Die Bodenplatte passt, Polklemmen und BNC-Buchsen sind eingebaut. Das BNC-Loch hat 9,5 mm, passend zu Buchsen mit gemessenen 9,3 mm Gewinde. Belastungstests gibt es nicht. Bitte vor dem Nachbau selbst prüfen.

| Datei | Inhalt |
| --- | --- |
| `probestueck-bambu-h2d.3mf` | zuerst drucken: Displaytasche, Klemmen- und BNC-Loch, etwa 10 g |
| `oszi-trainer-bambu-h2d.3mf` | Gehäuse und Bodenplatte, fertig angeordnet für Bambu Lab H2D, etwa 140 g |
| `gehaeuse.stl`, `bodenplatte.stl` | für andere Drucker |
| `gehaeuse.step`, `bodenplatte.step` | zum Weiterbearbeiten im CAD |
| `quelle/` | Quelltext des Modells (Partdown aus Claude „3D Builds“) mit allen Maßen als Parameter |

## Druck

PETG, Düse 0,4 mm, 3 Wände, 15 % Füllung, laut Prüfung am Modell ohne Stützen. 100 × 141 × 91 mm ohne Füße.

## Teile

- Guition ESP32-4848S040 ohne die hintere Dose, der graue Rahmen bleibt dran
- 3 Polklemmen für 4-mm-Stecker, gelb, schwarz, grün, Lochdurchmesser 7,8 mm
- 2 BNC-Einbaubuchsen mit Lötfahne, Gewinde 9,3 mm, Kragen 12,4 mm, Mutter 12,5 mm
- 2 Schrauben 2,2 × 6,5 mm fürs Display, 2 Schrauben M3 × 12 für die Bodenplatte
- 4 Gummifüße 10 × 3 mm
- Verkabelung: [../doku/verkabelung.md](../doku/verkabelung.md)

Das Display wird von hinten mit den zwei kleinen Schrauben gehalten. Vor dem Festziehen prüfen, dass sie nicht an die Platine stoßen.
