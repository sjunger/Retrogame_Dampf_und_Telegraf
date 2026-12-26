# Grafik (Phase 4, Aufgabe 6 und 7)

Die Karte am Desktop im Stil „Modellbahn“. Alles zeichnet das Programm selbst, es gibt keine Bilddateien und keine fremden Vorlagen.

| Stufe | Punkte je Feld | Was zu sehen ist |
|---|---|---|
| nah | 16 | einzelne Bäume, Häuser, Betriebe, Schwellen, Lok und Wagen mit Fracht |
| mittel | 8 | dasselbe vereinfacht |
| weit | 4 | Häuser als kleine Tupfer, Gleise und Züge als Striche |

![Nahe Stufe](grafik/nah.png)

![Mittlere Stufe](grafik/mittel.png)

![Weite Stufe](grafik/weit.png)

## Städte wachsen

Die Zahl der Häuser folgt der Einwohnerzahl: etwa 7 bei 1.800 Einwohnern, 30 bei 50.000 und höchstens 110. Neue Häuser kommen außen dazu, innen entstehen in größeren Städten mehrstöckige. Gleise, Bahnhöfe und Flüsse bleiben frei. Die Lage der Häuser ist nur Bild, sie hat keinen Einfluss auf das Spiel.

Köln mit achtfacher Einwohnerzahl, für das Bild gestellt:

![Große Stadt](grafik/koeln-gross.png)

## Woran man was erkennt

- **Bahnhof:** Dach in der Farbe der Firma, Bahnsteige am Gleis.
- **Ausweichstelle:** doppeltes Gleis mit Signal, in der mittleren Stufe ein kleines helles Quadrat.
- **Fremde Gleise:** Schienen in der Farbe der Firma. Die eigenen sind dunkel.
- **Lok:** Führerstand in der Farbe der Firma. Dampf nur während der Fahrt.
- **Wagen:** Farbe der Fracht, leere sind braun.
- **Overlays:** Landschaft und Städte werden blass, Gleise und Züge bleiben kräftig.

## Fenster, Loks und Zeitung

Leisten und Titel sind aus Holz, die Fenster aus Papier. Knöpfe, Tabellen und Klickflächen liegen, wo sie vorher waren.

![Zugfenster](grafik/zugfenster.png)

Unter dem Zugfenster steht der Zug mit seiner Lok und seinen Wagen, beladen oder leer. Beim Kauf erscheint die Lok, auf deren Zeile die Maus zeigt.

![Kauf](grafik/kauf.png)

Die zehn Bauarten mit ihren Achsfolgen (oben, von Wupper bis P 8), darunter die Wagen beladen und leer:

![Loks](grafik/loks.png)

Achsfolgen und Reihenfolge entsprechen `docs/phase4-quellen.md`. Größe, Aufbauten und Farben sind vereinfacht und ohne Vorlage gezeichnet, sie sind keine maßstäblichen Nachbildungen.

Die Zeitung hat einen Kopf und ein Bild zur Lage: eine neue Lok, einen fahrenden Zug, den Gleisbau oder eine stillstehende Fabrik.

![Zeitung](grafik/zeitung.png)

![Titelbild](grafik/titelbild.png)

Auf Amiga und Atari ST fehlt der Platz für diese großen Bilder, dort stehen kleinere in den Fenstern. Alles Wichtige steht auch als Text da.

## Noch nicht fertig

- Alle Loks sehen auf der Karte gleich aus, ihre eigenen Bilder zeigen die Fenster.
- Hintergrund und Wagen ändern sich nicht mit der Epoche.
- Amiga OCS und Atari ST haben eine eigene Fassung von Karte und Fenstern, siehe [phase5a.md](phase5a.md). Der Amiga 1200 mit 256 Farben zeigt fast dasselbe wie der Desktop, siehe [phase5b.md](phase5b.md).
