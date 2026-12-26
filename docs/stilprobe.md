# Stilprobe: drei Entwürfe für die Grafik

**Gewählt ist B, die Modellbahn.** So sieht sie im Spiel aus: `docs/grafik.md`.

Dreimal derselbe Ausschnitt zwischen Essen, Dortmund und Hagen, in der nahen Zoomstufe und in der Auflösung des Desktops (640 × 360, hier doppelt vergrößert). Gelände, Flüsse und Lage der Städte sind die echte Spielkarte. Gleise, Zug und Häuser sind für das Bild gestellt.

Zum Vergleich ein kleiner Ausschnitt, dreifach vergrößert:

![Vergleich](stilprobe/vergleich.png)

## A: Landkarte

![Landkarte](stilprobe/a-landkarte.png)

Wie eine gedruckte Karte des 19. Jahrhunderts: Papier, Tinte, Höhenlinien, die Lok als Kupferstich.

- **Stärke:** sehr ruhig. Städte, Gleise und Karten-Overlays heben sich gut ab.
- **Schwäche:** wenig Leben. Dass Städte wachsen, sieht man nur an mehr Kästchen.

## B: Modellbahn

![Modellbahn](stilprobe/b-modellbahn.png)

Eine Landschaft von schräg oben, mit Licht, Schatten, einzelnen Bäumen und Häusern.

- **Stärke:** am lebendigsten. Wachsende Städte, Betriebe und Loks lassen sich am besten zeigen.
- **Schwäche:** am meisten Arbeit, vor allem später bei der Umsetzung auf 16 Farben für den Atari ST. Viele Einzelheiten machen Wald und Hügel unruhiger.

## C: Plakat

![Plakat](stilprobe/c-plakat.png)

Wie ein Reiseplakat um 1900: große Flächen, kräftige Farben, dunkle Umrisse.

- **Stärke:** eigenständig und am leichtesten auf Amiga OCS und Atari ST zu bringen.
- **Schwäche:** Der ockerfarbene Boden liegt nah an der Firmenfarbe Orange, eine der beiden müsste sich ändern. Die kräftigen Farben könnten bei langen Partien ermüden.

## In Zahlen

| | Farben im Bild | Verschiedene Geländekacheln (von 840 Feldern) |
|---|---|---|
| A Landkarte | 16 | 481 |
| B Modellbahn | 56 | 369 |
| C Plakat | 16 | 170 |

Der Desktop erlaubt 256 Farben. Auf dem Atari ST sind höchstens 48 verschiedene Kacheln gleichzeitig im Bild möglich. Keiner der Entwürfe passt dort ohne Vereinfachung, C ist am nächsten dran. Diese Umsetzung gehört zu Phase 5a.

## Noch nicht gezeigt

Die mittlere und die weite Zoomstufe, die Farben der Gegner, Overlays und Städte um 1914. Sie entstehen in Aufgabe 6 und 7 im gewählten Stil. Entwürfe lassen sich auch mischen, zum Beispiel die Karte aus B mit dem Lokbild aus A.

## Bilder neu erzeugen

```bash
python3 werkzeuge/stilprobe/stilprobe.py
```

Alle Zeichnungen entstehen in diesem Programm, es gibt keine fremden Vorlagen.
