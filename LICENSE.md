# Lizenz

**Required Notice: Based on ScopeBuddy by Johannes Börnsen — https://github.com/johannesboernsen/ScopeBuddy**

Oszi-Trainer ist eine geänderte Fassung und keine offizielle ScopeBuddy-Version. Johannes Börnsen unterstützt oder empfiehlt dieses Projekt nicht.

Das ganze Projekt, auch die eigenen Teile (Oberfläche, Einstellhilfe, Gehäuse, Anleitungen, Bilder), steht unter der **[ScopeBuddy Community License 1.0](firmware/lizenzen/LicenseRef-ScopeBuddy-Community-1.0.txt)**, ausgenommen die fremden Teile unten.

- Copyright (c) 2026 Johannes Börnsen (ScopeBuddy)
- Copyright (c) 2026 pfrk (Änderungen und neue Teile, 29. und 30.12.2026)

Die Lizenz ist keine Open-Source-Lizenz im Sinn der Open Source Initiative. Kurz gefasst, maßgeblich ist der Lizenztext:

- Nutzen, ändern und weitergeben ist erlaubt.
- Wer eine geänderte Fassung veröffentlicht, braucht einen eigenen Namen, muss den Quelltext unter derselben Lizenz beilegen und den Hinweis oben übernehmen.
- Geräte und Bausätze dürfen höchstens zu den reinen Kosten abgegeben werden. Für einen Verkauf mit Gewinn braucht es eine eigene Lizenz von Johannes Börnsen.

## Woher die Teile kommen

| Teil | Quelle und Lizenz |
| --- | --- |
| `firmware/main/scopebuddy_lessons.c`, `.h` | [HeadlessScopeBuddy](https://github.com/TerenceKill/HeadlessScopeBuddy) (`8ffea9d`), abgeleitet von ScopeBuddy. ScopeBuddy Community License 1.0 |
| Aufbau von `firmware/main/board.c` | angelehnt an [ScopeBuddy 7 Port](https://github.com/timbrauer0711/ScopeBuddy-7-Port) (`dfae3ad`). ScopeBuddy Community License 1.0 |
| Startsequenz und Zeiten in `firmware/main/board.c` | [Arduino_GFX](https://github.com/moononournation/Arduino_GFX), [BSD-Lizenz](firmware/lizenzen/Arduino_GFX-BSD.txt) |
| `firmware/main/schrift/`: Buchstaben | [Montserrat](https://github.com/JulietaUla/Montserrat), Copyright The Montserrat Project Authors, [SIL OFL 1.1](firmware/lizenzen/OFL-1.1.txt) |
| `firmware/main/schrift/`: Symbole | [Font Awesome 5 Free](https://fontawesome.com), Copyright Fonticons, Inc., [SIL OFL 1.1](firmware/lizenzen/OFL-1.1.txt) |
| `firmware/main/schrift/`: griechische und mathematische Zeichen | [DejaVu Sans](https://dejavu-fonts.github.io), [DejaVu-Lizenz](firmware/lizenzen/DejaVu.txt) |

Was an den Lektionen geändert wurde, steht in [firmware/README.md](firmware/README.md#herkunft-und-lizenz). Material von Elecrow aus dem ScopeBuddy-Projekt ist nicht enthalten.

LVGL und die Komponenten von Espressif liegen nicht als Quelltext in diesem Projekt. Sie werden beim Bauen geladen und behalten ihre eigenen Lizenzen. Für die fertige Firmware in `docs/firmware/` stehen alle Lizenztexte in [docs/lizenzen/lizenzen.txt](docs/lizenzen/lizenzen.txt).

`docs/esp-web-tools/` ist [ESP Web Tools](https://github.com/esphome/esp-web-tools) 10.5.2, unverändert, [Apache License 2.0](docs/esp-web-tools/LICENSE.txt).
