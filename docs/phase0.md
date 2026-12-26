# Bericht zu Phase 0: Machbarkeit

Stand: 23.12.2026

## Ergebnis

**Der Ansatz trägt, auch auf Amiga und Atari ST.** Alle sieben Versionen entstehen mit einem Befehl aus demselben Spielkern und rechnen gleich. Bildrate und Speicher liegen auf allen alten Geräten innerhalb der Ziele.

**Empfehlung: Phase 1 beginnen und alle sieben Versionen behalten.** Die Ausweichpläne für den Atari ST (kleinerer Ausschnitt, feldweises Verschieben) sind derzeit nicht nötig.

Zwei Einschränkungen: Alle Messwerte stammen aus Emulatoren, nicht von echten Geräten. Außerdem ist der Atari ST knapp. Mit Zügen, Wirtschaft und fertiger Grafik wird dort zuerst sichtbar, wenn etwas zu langsam ist.

## Abnahme nach Spezifikation, Abschnitt 14

| Punkt | Stand | Nachweis |
|---|---|---|
| Ein Befehl baut jede Version, Einrichtung im README | erfüllt | `./bauen.sh alle` |
| Verschiebbare Karte auf macOS, Windows, Linux AMD64, Linux ARM64 | macOS erfüllt, sonst teilweise | Windows (in Wine) und Linux nur ohne sichtbares Fenster: Verschieben per Test geprüft, Bild Punkt für Punkt gleich wie auf dem Mac |
| Amiga 500, 1 MB, mindestens 25 Bilder/s | erfüllt | 29 bis 50 |
| Dieselbe Datei auf dem Amiga 1200 | erfüllt | 50 |
| Kurztest AGA mit 256 Farben, Ziel 25 Bilder/s | erfüllt | 29 bis 50 |
| Atari ST, 1 MB, mindestens 10 Bilder/s | erfüllt | 12,8 bis 14,3 |
| Mauszeiger auf allen Plattformen | macOS, Amiga und Atari ST erfüllt, sonst teilweise | Windows und Linux: Zeiger im erzeugten Bild, aber nicht mit echter Maus bewegt. Atari ST: nur die Auswertung der Mausdaten geprüft |
| Umlaute, Deutsch und Englisch umschaltbar | erfüllt | Tests auf allen sieben Versionen |
| 10.000 Ticks, überall dieselbe Prüfsumme | erfüllt | `FC67F570` auf allen sieben Versionen |
| `.adf` und `.st` entstehen automatisch | erfüllt | `bau/fertig/` |
| Speicher gemessen und verglichen | erfüllt | siehe unten |

Zum vollständigen Abschluss fehlt damit ein kurzer Start auf einem echten Windows und einem echten Linux.

## Bildrate

| Gerät (im Emulator) | Ziel | langsamster Fall | üblicher Fall |
|---|---|---|---|
| Amiga 500, OCS, 32 Farben | 25 | 29 | 50 |
| Amiga 1200, dieselbe Datei | 25 | 50 | 50 |
| Amiga 1200, AGA, 256 Farben | 25 | 29 | 50 |
| Atari ST, 16 Farben | 10 | 12,8 | 14 |

Langsamster Fall ist schnelles schräges Verschieben um 16 Punkte je Bild. Alle Einzelwerte: [amiga.md](amiga.md) und [atari.md](atari.md).

## Speicher

Angaben in KB, in Klammern das Budget aus Abschnitt 9 der Spezifikation.

| Bereich | Amiga OCS | Amiga AGA | Atari ST |
|---|---|---|---|
| Karte und Testsimulation | 146 (184) | 146 (184) | 146 (184) |
| Programm, Texte in beiden Sprachen, Schrift | 17 (240) | 17 (240) | 19 (240) |
| Bildschirm und Testkacheln | 78 (220) | 124 (400) | 73 (164) |
| Ton | noch nicht vorhanden (60) | noch nicht vorhanden (100) | noch nicht vorhanden (20) |
| **Bisher belegt** | **241 (704)** | **287 (924)** | **238 (608)** |

Das Budget bleibt unverändert. Die niedrigen Werte beweisen noch nichts über das fertige Spiel, denn Spielregeln, Grafik und Ton fehlen. Der Atari ST hat neben dem Messprogramm noch rund 577 KB frei.

## Rechenzeit der Simulation

Hier zusätzlich gemessen, weil Phase 1 darauf aufbaut. Bei normaler Geschwindigkeit laufen 10 Ticks pro Sekunde, für jeden Tick stehen also 100 ms bereit.

| Gerät (im Emulator) | je Tick | Anteil an der Rechenzeit |
|---|---|---|
| Amiga 500 | 12,0 ms | 12 % |
| Amiga 1200, OCS-Version | 4,9 ms | 5 % |
| Amiga 1200, AGA-Version | 10,6 ms | 11 % |
| Atari ST | 10,5 ms | 10 % |

Mittelwerte über 500 Ticks. Die Testsimulation bewegt 64 einfache Läufer und ist kein Maß für echte Züge und Wirtschaft.

Auf dem Amiga 1200 dauert dieselbe Rechnung mit 256 Farben gut doppelt so lang. Vermutlich bremst die Anzeige: Sie holt ihre Daten aus demselben Speicher und nutzt die schnellere Übertragungsart von AGA noch nicht. Das ist ein Ansatzpunkt für Phase 5b, aber noch nicht erprobt.

## Was in Phase 0 aufgefallen ist

- **Der frühe Test auf alten Geräten hat sich gelohnt.** Der Atari ST deckte eine falsche Annahme des Kerns über die Lage von Daten im Speicher auf. Am Desktop fiel das nicht auf.
- **Emulatoren können täuschen.** FS-UAE gab dem Amiga heimlich zusätzlichen schnellen Speicher. Die Messung sperrt ihn jetzt, sonst wären die Werte zu gut.
- **Karte erzeugen dauert auf dem Amiga 500 9 Sekunden.** Das Spiel braucht dafür eine Anzeige.

## Empfehlungen für Phase 1

1. **Grenze für die Rechenzeit festlegen: höchstens 20 ms je Tick im Mittel auf dem Atari ST.** Rechnerisch bleiben beim Verschieben dann im langsamsten Fall gut 10 Bilder pro Sekunde. Karte und Simulation zusammen sind noch nicht gemessen. Die Zeit je Tick sollte `./bauen.sh` ab Phase 1 prüfen.
2. **Zugtempo vom Kalender trennen.** Ein Tick sind 6 Stunden, ein Feld ist etwa 1 km. Ein Zug mit 30 km/h käme in einem Tick 180 Felder weit, also fast über die ganze Karte. Züge brauchen deshalb einen eigenen, frei gewählten Maßstab. Entschieden am 23.12.2026, siehe Spezifikation, Abschnitt 7.
3. **Bei jeder Änderung am Kern weiter alle sieben Versionen vergleichen.** Das dauert etwa eine halbe Minute.

Für später vorgemerkt:

- Phase 4: Bildrate auf dem Atari ST mit fertiger Grafik neu messen. Jede zusätzliche verschiedene Kachel im Bild kostet dort geschätzt 0,3 ms.
- Phase 5a: Hinweis statt stillem Ende bei einem Schwarzweiß-Monitor am Atari ST.
- Phase 5b: Hinweis beim Start der AGA-Version auf einem Amiga ohne AGA.
- Phase 6: Die Mac-Version braucht bisher das SDL3 von Homebrew und läuft so nicht auf fremden Macs.

## Nicht geprüft

- Echte Geräte: Amiga 1200, NanoMig, MiSTeryNano
- Echtes Kickstart und TOS. Verwendet wurden die freien Ersatzsysteme AROS und EmuTOS.
- Echtes Windows und echtes Linux mit sichtbarem Fenster
- Amiga mit NTSC, Atari STE, TT und Falcon

## Offene Entscheidungen

| Frage | Wann nötig |
|---|---|
| Übertragungsweg zum Amiga 1200 | vor dem ersten Test dort |
| Kickstart 1.3 aus legaler Quelle | vor dem Test mit NanoMig |
| Lizenz: GPL oder MIT | vor einer Veröffentlichung |

Das Projekt bleibt vorerst nur lokal auf dem Mac (entschieden am 23.12.2026).
