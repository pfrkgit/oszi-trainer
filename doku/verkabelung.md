# Verkabelung

Stand 31.12.2026. Mit Steckkabeln an H1 ausprobiert. Der feste Aufbau im Gehäuse mit Stiftleiste, 220-Ω-Widerständen, Polklemmen und BNC-Buchsen ist gebaut, beide Kanäle kommen am Oszilloskop an.

## Material

- 1 Stiftleiste, 4-polig, Raster 2,54 mm
- Litze 0,25 mm² (AWG 24), am besten mit Silikonisolierung, in Schwarz, Gelb und Grün, je 10 bis 20 cm. 0,14 mm² (AWG 26) geht auch
- 2 Widerstände 220 Ω, 1/4 W
- Schrumpfschlauch

Zum Ausprobieren reichen statt Stiftleiste und Litze 3 Steckkabel mit Metallstift (Jumper-Kabel, „male“). Der Querschnitt ist elektrisch unwichtig, es fließen höchstens 15 mA. 0,25 mm² ist nur haltbarer. Dicker als 0,34 mm² ist unpraktisch: zu steif, zieht an der Buchse.

## Anschluss

Blick von hinten auf das Display, USB links. Die Abdeckplatte bleibt drauf, H1 ragt durch eine Aussparung. H1 ist die schwarze Buchse mit 2 × 4 Löchern, alle drei Signale liegen in der **linken** Reihe.

![Rückseite des Displays mit Abdeckplatte, die Stiftleiste mit drei Kabeln steckt in H1](../bilder/anschluss-gesamt.jpg)

So kommt die Stiftleiste in H1. Einzelne Steckkabel gehören in dieselben Löcher:

![Nahaufnahme von H1: GND, GPIO40 und GPIO2 in der linken Reihe](../bilder/anschluss-nah.jpg)

Beides sind 3D-Bilder, nach Fotos von Platine V1.3 und Abdeckplatte gebaut und vereinfacht. So sieht die echte Platine unter der Abdeckplatte aus:

![Foto der Platine V1.3](../bilder/board-rueckseite.jpg)

| H1, linke Reihe | über | Klemme | weiter an |
| --- | --- | --- | --- |
| 1. von oben, GND | direkt | Schwarz | Lötfahne beider BNC-Buchsen |
| 2. von oben, GPIO40 | 220 Ω | Gelb (CH1) | Mittelstift BNC CH1 |
| 3. von oben, GPIO2 | 220 Ω | Grün (CH2) | Mittelstift BNC CH2 |

**Nicht belegen:** Rechts unten an H1 liegen 5 V. Kommt ein Signalkabel dorthin und an Masse, ist das ein Kurzschluss.

## Reihenfolge

1. Klemmen und BNC-Buchsen festschrauben, erst danach löten. Sonst passt die Mutter nicht mehr über das Kabel.
2. Stiftleiste zum Löten aus H1 herausnehmen und mit den langen Stiften in eine einzelne Buchsenleiste stecken. Die hält die Stifte gerade, wenn der Kunststoff warm wird. Schrumpfschlauch auf die Litze schieben, Litze und kurze Stifte verzinnen, anlöten: Schwarz an Stift 1, CH1 an Stift 2, CH2 an Stift 3. Stift 4 (GPIO1) bleibt frei. Das Ende bei Schwarz deutlich markieren. An H1 selbst wird nichts gelötet, so lässt sich das Display wieder ausbauen.
3. Schrumpfschlauch aufschieben. Widerstand an das Kabel für CH1 und CH2 löten, das andere Ende an die Klemme.
4. Von der Klemme mit kurzer Litze weiter zur BNC-Buchse.
5. Kurz löten, der Kunststoff der Klemmen wird sonst weich.
6. Vor dem Einschalten mit dem Multimeter prüfen: kein Durchgang zwischen Gelb, Grün und Schwarz.
7. Stiftleiste in die **linke** Reihe von H1 stecken, Schwarz oben. Verdreht in der rechten Reihe läge Schwarz an 5 V. Dann gegen Herausrutschen sichern, zum Beispiel mit einem kleinen Tropfen Heißkleber.

## Warum 220 Ω

Bei einem versehentlichen Kurzschluss fließen höchstens 3,3 V ÷ 220 Ω = 15 mA statt eines unbegrenzten Stroms aus dem Pin. Die Messung ändert sich kaum: An 1 MΩ Eingangswiderstand fehlen 0,02 % der Spannung. Mit etwa 150 pF für Kabel und Eingang werden die Flanken rechnerisch rund 70 ns lang. Das fällt nur beim Rechteck-Test nahe 1 MHz auf. Vor einer fremden Spannung am Ausgang schützt der Widerstand nicht.

Klemme und BNC-Buchse eines Kanals sind verbunden. Es reicht, eine davon zu benutzen.
