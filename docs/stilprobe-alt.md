# Stilprobe: Modellbahn mit 32 und 16 Farben

Drei Entwürfe für Amiga OCS (32 Farben) und Atari ST (16 Farben), in deren echter Auflösung von 320 × 200 Punkten, hier doppelt vergrößert. Alle zeigen dieselben zwei Stellen der Spielkarte: Dortmund mit Wald und Fluss, Hagen mit Hügeln und Bergen. Die violette, auf dem Atari ST blaue Strecke gehört einem Gegner.

**Gewählt:** A gefällt am besten. B ist für Geräte im Auslieferungszustand mit wenig Speicher in Ordnung. Aufgabe 6 baut deshalb B für 1 MB. A ist für Geräte mit mehr Speicher vorgesehen, siehe Vorschlag.

Im Vergleich, von links nach rechts A, B, C:

![Amiga](stilprobe-alt/vergleich-amiga.png)

![Atari ST](stilprobe-alt/vergleich-atari.png)

## A: Getupft

Die Landschaft des Desktops. Fehlende Farben entstehen durch abwechselnde Punkte.

| Amiga | Atari ST |
|---|---|
| ![](stilprobe-alt/amiga-a-getupft.png) | ![](stilprobe-alt/atari-a-getupft.png) |
| ![](stilprobe-alt/amiga-a-getupft-berge.png) | ![](stilprobe-alt/atari-a-getupft-berge.png) |

- **Stärke:** dem Desktop am ähnlichsten, die abwechslungsreichste Landschaft.
- **Schwäche:** unruhig, vor allem auf dem Atari ST. Als fertige Kacheln braucht sie rund 1 MB, so viel wie das ganze Gerät hat. Sie wäre nur stark vereinfacht möglich.

## B: Ruhig

Neu gezeichnet: glatte Flächen, geschlossener Wald, gedämpfte Farben.

| Amiga | Atari ST |
|---|---|
| ![](stilprobe-alt/amiga-b-ruhig.png) | ![](stilprobe-alt/atari-b-ruhig.png) |
| ![](stilprobe-alt/amiga-b-ruhig-berge.png) | ![](stilprobe-alt/atari-b-ruhig-berge.png) |

- **Stärke:** Städte, Gleise und Züge heben sich am besten ab. Die Farben sind nah am Desktop. Kleinster Speicherbedarf.
- **Schwäche:** Wald und Hügel wiederholen sich sichtbar.

## C: Kräftig

Wie B, aber mit größeren Bäumen, dunklen Umrissen und satteren Farben.

| Amiga | Atari ST |
|---|---|
| ![](stilprobe-alt/amiga-c-kraeftig.png) | ![](stilprobe-alt/atari-c-kraeftig.png) |
| ![](stilprobe-alt/amiga-c-kraeftig-berge.png) | ![](stilprobe-alt/atari-c-kraeftig-berge.png) |

- **Stärke:** jede Einzelheit deutlich, wirkt am meisten wie ein Spiel seiner Zeit.
- **Schwäche:** Der Wald drängt sich vor, kleine Häuser und Gleise fallen weniger auf. Am weitesten weg vom Desktop.

## In Zahlen

| | Verschiedene Geländekacheln der ganzen Karte | Speicher Amiga | Speicher Atari ST |
|---|---|---|---|
| A Getupft | 8.783 und 8.175 | 1.372 KB | 1.021 KB |
| B Ruhig | 1.032 | 161 KB | 129 KB |
| C Kräftig | 1.348 | 210 KB | 168 KB |

Gezählt ist nur die nahe Stufe. Neben dem Testprogramm sind auf dem Amiga 500 rund 55 KB und auf dem Atari ST rund 165 KB frei. Auch B und C passen deshalb nicht als fertige Kacheln auf den Amiga. Aufgabe 6 muss sie aus Boden, Bäumen und Ufern zusammensetzen oder weiter vereinfachen. Wie schnell das geht, ist noch nicht gemessen. Das endgültige Bild kann deshalb etwas einfacher ausfallen als hier.

## Empfehlung vor der Wahl

B für beide Geräte: am besten lesbar, dem Desktop ähnlich und am ehesten schnell genug.

## Noch nicht gezeigt

- Mittlere und weite Stufe, Overlays und große Städte (Aufgabe 6)
- Fenster, Lokbilder, Zeitung und Titelbild (Aufgabe 7). Die Leisten sind hier noch die einfachen von heute.
- Die Paletten sind Entwürfe. Der Mauszeiger des Amiga braucht darin noch zwei feste Plätze.
- **Atari ST:** Die Farben der Gegner teilen sich Plätze mit anderen Dingen. Blaue Gleise liegen nah am Blau des Wassers. Das ist heute schon so und lässt sich mit 16 Farben nur verschieben, nicht ganz lösen.

## Bilder neu erzeugen

```bash
bau/desktop/stilprobe_alt docs/stilprobe-alt
```

Häuser, Gleise und Züge zeichnet dasselbe Programm wie am Desktop, das Gelände für B und C steht in `werkzeuge/stilprobe/stilprobe_alt.c`. Es gibt keine fremden Vorlagen. Die Bilder sind am Mac gerechnet, nicht auf den Geräten oder im Emulator aufgenommen.
