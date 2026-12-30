# Verkabelung

Stand 30.12.2026. Mit Steckkabeln an H1 ausprobiert. Der feste Aufbau mit Widerständen und BNC-Buchsen ist geplant und noch nicht gebaut.

## Material

- 3 Steckkabel mit Metallstift an einem Ende (Jumper-Kabel oder Dupont-Kabel, „male“), 10 bis 20 cm
- 2 Widerstände 220 Ω, 1/4 W
- etwas Litze, Schrumpfschlauch

## Anschluss

Blick von hinten auf das offene Display, USB links. H1 ist die schwarze Buchse mit 2 × 4 Löchern, alle drei Signale liegen in der **linken** Reihe.

![Rückseite des Displays mit den drei Kabeln an H1](../bilder/anschluss-gesamt.jpg)

So stecken die drei Kabel in H1:

![Nahaufnahme von H1: GND, GPIO40 und GPIO2 in der linken Reihe](../bilder/anschluss-nah.jpg)

Beides sind 3D-Bilder, nach einem Foto der Platine V1.3 gebaut. Kleinteile sind vereinfacht. So sieht die echte Platine aus:

![Foto der Platine V1.3](../bilder/board-rueckseite.jpg)

| H1, linke Reihe | über | Klemme | weiter an |
| --- | --- | --- | --- |
| 1. von oben, GND | direkt | Schwarz | Lötfahne beider BNC-Buchsen |
| 2. von oben, GPIO40 | 220 Ω | Gelb (CH1) | Mittelstift BNC CH1 |
| 3. von oben, GPIO2 | 220 Ω | Grün (CH2) | Mittelstift BNC CH2 |

**Nicht belegen:** Rechts unten an H1 liegen 5 V. Kommt ein Signalkabel dorthin und an Masse, ist das ein Kurzschluss.

## Reihenfolge

1. Klemmen und BNC-Buchsen festschrauben, erst danach löten. Sonst passt die Mutter nicht mehr über das Kabel.
2. Vom Steckkabel das nicht benötigte Ende abschneiden und abisolieren. Der Metallstift bleibt dran und steckt später in H1. An H1 selbst wird nichts gelötet, so lässt sich das Display wieder ausbauen.
3. Schrumpfschlauch aufschieben. Widerstand an das Kabel für CH1 und CH2 löten, das andere Ende an die Klemme.
4. Von der Klemme mit kurzer Litze weiter zur BNC-Buchse.
5. Kurz löten, der Kunststoff der Klemmen wird sonst weich.
6. Vor dem Einschalten mit dem Multimeter prüfen: kein Durchgang zwischen Gelb, Grün und Schwarz.
7. Stecker in H1 stecken und gegen Herausrutschen sichern, zum Beispiel mit einem kleinen Tropfen Heißkleber.

## Warum 220 Ω

Bei einem versehentlichen Kurzschluss fließen höchstens 3,3 V ÷ 220 Ω = 15 mA statt eines unbegrenzten Stroms aus dem Pin. Die Messung ändert sich kaum: An 1 MΩ Eingangswiderstand fehlen 0,02 % der Spannung. Mit etwa 150 pF für Kabel und Eingang werden die Flanken rechnerisch rund 70 ns lang. Das fällt nur beim Rechteck-Test nahe 1 MHz auf. Vor einer fremden Spannung am Ausgang schützt der Widerstand nicht.

Klemme und BNC-Buchse eines Kanals sind verbunden. Es reicht, eine davon zu benutzen.
