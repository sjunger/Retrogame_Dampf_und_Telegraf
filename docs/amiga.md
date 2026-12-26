# Messwerte Amiga (Phase 0, Aufgabe 6)

Diese Werte gelten für die leere Testkarte. Das ganze Spiel steht in [phase5a.md](phase5a.md).

Gemessen am 23.12.2026 in FS-UAE 3.2.35 mit dem freien Betriebssystem AROS statt Kickstart. Neu messen: `./bauen.sh amiga`. Die Ergebnisse stehen danach in `bau/amiga/messen-*/platte/messung.txt`.

## Bildrate

Ziel sind mindestens 25 Bilder pro Sekunde. In Klammern: Anteil der Rechenzeit je Bild, Mittel / Höchstwert.

| Verschieben, Punkte je Bild | Amiga 500, OCS | Amiga 1200, dieselbe Datei | Amiga 1200, AGA 256 Farben |
|---|---|---|---|
| waagerecht 4 | 50 (28 / 75 %) | 50 (10 / 21 %) | 50 (19 / 52 %) |
| senkrecht 4 | 50 (30 / 76 %) | 50 (10 / 23 %) | 50 (21 / 54 %) |
| schräg 4 | 50 (36 / 76 %) | 50 (14 / 38 %) | 50 (31 / 79 %) |
| schräg 8 | 50 (68 / 76 %) | 50 (27 / 38 %) | 50 (61 / 79 %) |
| schräg 16 | 29 (92 / 144 %) | 50 (38 / 60 %) | 29 (78 / 114 %) |

Die Pfeiltasten verschieben um 6 Punkte je Bild. Die Höchstwerte entstehen, wenn sich in der unteren Leiste der Text ändert.

## Speicher

| | OCS | AGA | Budget laut Spezifikation |
|---|---|---|---|
| Bildschirm, Testkacheln, Mauszeiger (Chip-RAM) | 80.060 Byte | 127.388 Byte | OCS 220 KB, AGA 400 KB für Grafik und Bildschirm |
| Programm mit Texten in beiden Sprachen und Schrift | 17 KB | 17 KB | 240 KB |
| Karte und Testsimulation | 146 KB | 146 KB | 184 KB |

Die Karte braucht keinen zweiten Bildschirmpuffer: Ein etwas größerer Ringpuffer wird nur an den Rändern nachgezeichnet. Fertige Grafik und Ton fehlen noch, die Werte sind deshalb kein Nachweis für das fertige Spiel.

Karte erzeugen: 9 Sekunden auf dem Amiga 500, 2,3 Sekunden auf dem Amiga 1200. Dafür braucht das Spiel später eine Anzeige.

## Wie gemessen wurde

- Amiga 500: 68000, 512 KB Chip-RAM und 512 KB Slow-RAM. Amiga 1200: 68EC020, 2 MB Chip-RAM, kein Fast-RAM.
- FS-UAE gibt AROS heimlich 1 MB schnelles RAM dazu, das es auf echten Geräten nicht gibt. `ramsperre` belegt es vor der Messung. Die Adressen in `messung.txt` zeigen, dass das Programm im Slow-RAM (A500, ab C00000) oder im Chip-RAM (A1200, unter 200000) liegt.
- Je Zeile 250 Bilder, gezählt gegen die Uhr des emulierten Amiga.

## Nicht geprüft

- Echte Geräte und echtes Kickstart (1.3, 3.x). AROS verhält sich ähnlich, aber nicht gleich. AROS nutzt das Zusatz-RAM auch selbst, der freie Speicher unter Kickstart kann deshalb abweichen.
- NTSC-Geräte. Das Bild ist für PAL gebaut (320 × 256).
