# Ausweichgleise

Stand: 26.12.2026. Zusätzliche Aufgabe, vor Aufgabe 4 von Phase 5b.

## Was sich ändert

Bisher war eine Ausweichstelle nur ein Signal auf der Strecke, und Züge fuhren dort auf demselben Feld aneinander vorbei. Jetzt braucht sie ein echtes zweites Gleis mit einer Weiche an jedem Ende.

- Beide Gleise sind von Weiche zu Weiche mindestens 4 Felder lang, das längere höchstens doppelt so lang wie das kürzere. Ein Ende darf auch ein Bahnhof sein.
- Ein Klick auf eine Weiche setzt die Signale an beiden Enden.
- Züge fahren immer rechts (siehe „Nachtrag: Rechts fahren“). Ist das rechte Gleis besetzt, warten sie am Signal davor.
- Solange Signale stehen, lässt sich keines der beiden Gleise abreißen.
- Ein Signal kostet 250 statt 1500 Taler. Mit dem zweiten Gleis kostet eine kurze Ausweichstelle in der Ebene rund 2400 Taler, vorher 1500. Dazu kommt der Unterhalt des Gleises.
- Alte Spielstände lassen sich laden. Vorhandene Ausweichstellen auf einfachem Gleis wirken dort weiter, neue gibt es so nicht mehr.

## Was es bringt

Auf der Beispielstrecke, je Zug vier Wagen: Ein Zug kommt im Jahr 12-mal an, zwei Züge ohne Ausweichstelle zusammen auch 12-mal, mit Ausweichstelle 22-mal.

## Gegner und Balancing

Gegner bauen jetzt etwa alle 16 Felder ein Ausweichgleis, vorher war es ein Signal alle 12. Mit 12 gewann der Spieler an der Börse seltener. Gegen drei schwere Gegner, je 120 Zufallskarten:

| Strategie | vorher gewonnen | jetzt gewonnen |
|---|---|---|
| Netz | 120 | 120 |
| Fracht | 104 | 107 |
| Börse | 101 | 103 |

Auf der Karte von Rhein und Ruhr gewinnt jede Strategie alle 12 Partien. Im Szenario erreichen sie gegen schwere Gegner im Mittel 100, 89 und 81 von 100 Punkten (24 Partien), in Phase 4 waren es 100, 89 und 83 (36 Partien).

## Gemessen auf dem Atari ST (Emulator)

| Millisekunden je Tick, erlaubt sind 20 | vorher | jetzt |
|---|---|---|
| Simulation | 18,0 | 18,0 |
| mit Wegsuche in jedem Tick | 19,9 | 19,9 |
| mit planenden Gegnern | 19,2 | 19,2 |
| einmalig nach einem Umbau | 270 | 530 |

Die erste Fassung brauchte 21,5 ms mit Wegsuche. Das Spiel merkt sich jetzt, wo eine Weiche in der Liste steht, statt sie jedes Mal zu suchen. Die Spielwelt belegt 222,7 von 224 KB.

Nach einem Umbau suchen alle Züge ihren Weg neu. Im Prüfnetz mit 64 Zügen steht das Spiel dabei einmal gut eine halbe Sekunde, weil es dort jetzt mehr Weichen gibt. In kleineren Netzen geht es schneller.

## Geprüft

- Alle sieben Versionen rechnen gleich, auch über 50 Spieljahre.
- Der Dauerlauf spielt das Szenario auf Atari ST (Farbe und Schwarzweiß) und Amiga 500 fehlerfrei bis 1914. Baut ein Gegner, steht das Spiel dort höchstens 0,8 und 1,0 Sekunden. In Phase 5a waren es 1,0 und 1,2, in einem anderen Spielverlauf.
- Vier Spielstände von vorher lassen sich laden.

## Nachtrag: Rechts fahren

Beim Spielen fiel auf, dass Züge an Ausweichstellen noch durch einander hindurchfuhren. Die Ursache: Belegt war immer nur das Gleis vor der Lok. Die Wagen hingen noch über die Weiche in die Strecke, während der Gegenzug schon losfuhr.

Jetzt gilt:

- In einer Ausweichstelle nimmt jeder Zug das in Fahrtrichtung rechte Gleis.
- An der Weiche fährt er erst los, wenn der letzte Wagen des anderen vorbei ist.
- Er fährt nur los, wenn er im nächsten Gleis einer Ausweichstelle ganz Platz hat: 4 Felder für 4 Wagen, 5 für 6, 6 für 8.
- Er sieht alle zwei Tage nach, beim sechsten Mal fährt er trotzdem. Sonst könnten sich zu lange Züge gegenseitig für immer aussperren.
- Gezeichnet wird ein Zug ein Stück hinter seiner Stelle im Spiel, damit er vor der Weiche wartet und nicht darauf.
- Gegner bauen 6 statt 4 Felder lang, neben schrägen Strecken 5.

Gezählt auf einer Strecke mit drei Ausweichstellen und fünf Zügen in zehn Jahren: Bei passender Länge gab es je nach Aufbau 0 bis 5 kurze Überdeckungen, vorher 370 bis 563.

Das kostet Durchsatz. Auf dieser Strecke kommen 8 bis 17 % weniger Züge an. Je 120 Zufallskarten gegen drei schwere Gegner:

| Strategie | vorher gewonnen | jetzt gewonnen | Testkarten (mindestens 3 von 4) |
|---|---|---|---|
| Netz | 120 | 120 | 4 |
| Fracht | 107 | 86 | 4 |
| Börse | 103 | 95 | 4 |

Auf der Karte von Rhein und Ruhr gewinnen sie 12, 10 und 12 von 12 Partien, auf den Testkarten 4, 3 und 4. Im Szenario erreichen sie im Mittel 100, 82 und 76 von 100 Punkten (24 Partien). Der rechnende Spieler baut dafür alle 10 statt 12 Felder eine Ausweichstelle.

Der einfache rechnende Einsteiger ist gegen einen leichten Gegner 1880 in 7 von 12 Partien vorn, vorher in 9. Sein Firmenwert ist im Mittel rund 28 % kleiner. Er baut seine Ausweichstellen noch wie vorher.

Alle sieben Versionen rechnen über 50 Spieljahre gleich, und der Dauerlauf bis 1914 ist auf Atari ST (Farbe und Schwarzweiß) und Amiga 500 fehlerfrei. Vier ältere Spielstände lassen sich laden (geprüft an Kopien).

Auf dem Atari ST brauchte die erste Fassung 31 ms je Tick. Jetzt sind es wieder 18,0, mit Wegsuche 19,9 und mit Gegnern 19,3. Nach einem Umbau steht das Spiel im Prüfnetz einmal 0,64 statt 0,53 Sekunden.

Nicht gelöst:

- Ist eine Ausweichstelle kürzer als der Zug, überdecken sich Züge dort weiterhin, und es geht langsamer voran. Das betrifft auch Spielstände mit kurzen Ausweichstellen und langen Zügen.
- An Bahnhöfen stehen Züge weiter übereinander, dort gibt es nur ein Gleis.
- In sehr engen Netzen mit vielen Weichen kommen Überdeckungen noch vor.

## Grenzen

- Zweigt mitten in einem der beiden Gleise ein weiteres ab, erkennt das Spiel es nicht mehr als Ausweichgleis. Die Signale bleiben, aber ausgewichen wird dort nicht.
- Das Netz hat höchstens 384 Weichen, Bahnhöfe und Signale, für alle Firmen zusammen. Eine Ausweichstelle braucht davon zwei statt bisher einen Platz.
- Auf echten Geräten ist nichts geprüft.
