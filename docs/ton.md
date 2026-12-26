# Ton (Phase 4, Aufgabe 8)

Alle Geräusche und die Titelmelodie rechnet das Programm beim Start selbst aus. Es gibt keine Aufnahmen und kein fremdes Material, also auch keine Lizenzen zu beachten. Die Melodie ist für dieses Spiel geschrieben. Während des Spiels gibt es keine Musik, wie in der Spezifikation festgelegt.

## Was zu hören ist

| Geräusch | Wann |
|---|---|
| Klick | Knopf gedrückt |
| Hammer auf Stahl | Gleis gebaut |
| Holz und Glocke | Bahnhof oder Ausweichstelle gebaut |
| Schutt | Abgerissen oder Bau zurückgenommen |
| Zwei tiefe Töne | Das geht nicht |
| Telegraf | Leitung gebaut, Hinweis eingetroffen. Er morst „EB“ |
| Glocke | Aufgabe erledigt, Ende einer Etappe. Vor dem Telegrafen auch jeder Hinweis |
| Münzen | Zug oder Aktien gekauft oder verkauft, Anleihe aufgenommen oder zurückgezahlt |
| Zwei leise Münzen | Ein eigener Zug im Bild hat Geld verdient |
| Dampfpfeife | Ein eigener Zug im Bild fährt im Bahnhof ab |
| Auspuffschläge | Ein eigener Zug im Bild fährt, lauter in der Bildmitte, schneller bei höherem Tempo |
| Papier | Die Zeitung erscheint |
| Titelmelodie, 15 Sekunden | Startmenü. Sie endet, wenn ein Spiel beginnt |

Züge hört man nur in den beiden näheren Zoomstufen. Damit es bei vielen Zügen nicht lärmt, pfeift höchstens alle 5 Sekunden einer, und die Münzen eines Zuges klingen höchstens alle 2,5 Sekunden.

## Lautstärke

Fünf Stufen und aus, im Menü (`Esc`) mit Minus, Plus oder Klick auf die Balken. `M` schaltet den Ton jederzeit aus und wieder an. Die Einstellung bleibt nach dem Beenden erhalten, sie steht in `lautstaerke.txt` im Ordner der Spielstände. Ohne Tonausgabe läuft das Spiel normal, dann fehlt der Regler.

## Einzeln anhören

```bash
mkdir -p bau/klaenge
```

```bash
./bau/desktop/klangprobe bau/klaenge
```

```bash
open bau/klaenge
```

## Geprüft und nicht geprüft

Automatisch geprüft sind Länge, Pegel und sauberes Ende jedes Geräuschs, alle Lautstärkestufen, dass nichts übersteuert, und die Auslöser im Spiel. Die Tonhöhen von Pfeife und Melodie sind nachgemessen. Wie es klingt, kann nur ein Mensch beurteilen.

## Amiga OCS und Atari ST

Beide spielen dieselben Geräusche und dieselbe Melodie, klingen aber anders als der Desktop (Phase 5a, Aufgabe 8).

- **Amiga:** Kurze Aufnahmen, beim Bauen aus denselben Formeln gerechnet, zum Beispiel ein einzelner Hammerschlag. Drei davon nacheinander ergeben das Gleis. Rund 19 KB. Melodie und Pfeife entstehen aus einer einzigen wiederholten Schwingung.
- **Atari ST:** Der Soundchip kennt nur Rechtecktöne und Rauschen. Alles klingt deshalb nach Spielautomat, und es braucht kaum Speicher.
- Auf beiden pfeift höchstens alle 5 Sekunden ein Zug, wie am Desktop. Gleichzeitig ist nur ein Geräusch zu hören, dazu die Auspuffschläge. Pfeife, Telegraf, Glocke und Zeitung warten kurz, bis das vorige zu Ende ist, das übrige fällt aus.
- `M` und der Regler im Menü wirken wie am Desktop. Die Lautstärke wird aber nicht gemerkt, jeder Start beginnt mit Stufe 3.

Anhören am Mac, ohne Emulator:

```bash
mkdir -p bau/klaenge
```

```bash
./bau/desktop/altklang_amiga hoeren bau/klaenge
```

```bash
./bau/desktop/altklang_atari hoeren bau/klaenge
```

```bash
open bau/klaenge
```

Dabei rechnet der Mac den Tonchip des Geräts nach. Der Klang ist also nur ungefähr so wie auf dem echten Gerät.
