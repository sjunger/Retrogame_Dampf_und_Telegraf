# Phase 5b, Aufgabe 1: Machbarkeit mit 256 Farben auf dem Amiga 1200

Stand: 26.12.2026

## Ergebnis

**256 Farben sind auf dem Amiga 1200 ohne Fast-RAM machbar.** Die Probe mit dem ganzen Spiel läuft damit fast genauso schnell wie mit 32 Farben. Sie zeichnet alle Fenster, lässt Züge fahren, speichert auf Diskette und lädt wieder.

| Festgelegt | Gemessen | |
|---|---|---|
| nahe Karte verschieben: mindestens 10 Bilder je Sekunde | 10,5 bis 14,7 | erreicht, aber knapp |
| vierfache Geschwindigkeit: mindestens 10 Bilder je Sekunde | 17,3 bei stehender Karte | erreicht |

Alles ist im Emulator gemessen, mit dem freien Ersatz für das Kickstart (AROS). **Auf einem echten Amiga 1200 ist noch nichts geprüft.**

Zwei Einschränkungen:

- **Beim Verschieben gibt es kaum Reserve.** Mit doppelter Geschwindigkeit sind es schon nur 8,5 Bilder je Sekunde. Vierfach beim Verschieben ist nicht gemessen, es wird noch langsamer sein. Im Bedienungstest der OCS-Version war Verschieben außerdem langsamer als in der Probe (7,7 Bilder je Sekunde an der langsamsten Stelle, mit 32 Farben auf dem Amiga 1200). Aufgabe 2 muss das mit dem echten Spiel nachmessen.
- **Mittlere und weite Karte** liegen beim schrägen Verschieben unter 10 (7,6 und 6,7). Das ist mit 32 Farben kaum anders (8,6 und 6,7), die Festlegung gilt nur für die nahe Karte.

## Tempo

Verschoben wird um 16 Punkte je Bild, schräg ist der schwerste Fall. „Volles Netz“ heißt 64 Züge, mehr erlaubt das Spiel nicht. Beide Spalten sind auf demselben nachgestellten Amiga 1200 gemessen.

| Bilder je Sekunde | 256 Farben | 32 Farben |
|---|---|---|
| Rhein und Ruhr am Anfang, waagerecht, Pause | 14,7 | 15,2 |
| Rhein und Ruhr am Anfang, schräg, einfach | 11,3 | 11,3 |
| volles Netz, nah, steht, einfach | 38,1 | 37,5 |
| volles Netz, nah, steht, doppelt | 35,7 | 34,2 |
| volles Netz, nah, steht, vierfach | 17,3 | 15,9 |
| volles Netz, nah, waagerecht, einfach | 12,1 | 12,9 |
| volles Netz, nah, schräg, Pause | 13,0 | 13,4 |
| volles Netz, nah, schräg, einfach | 10,5 | 10,6 |
| volles Netz, nah, schräg, doppelt | 8,5 | 8,6 |
| volles Netz, mittel, steht, einfach | 31,2 | 24,5 |
| volles Netz, mittel, schräg, einfach | 7,6 | 8,6 |
| volles Netz, weit, steht, einfach | 19,6 | 19,4 |
| volles Netz, weit, schräg, einfach | 6,7 | 6,7 |

| Weitere Zeiten | 256 Farben | 32 Farben |
|---|---|---|
| Fenster zeichnen | 0,08 bis 0,13 s | 0,07 bis 0,11 s |
| Zoomen | 0,5 bis 0,6 s | 0,5 s |
| Spielregeln je Tick, mit Oberfläche | 13 ms | 14 ms |
| Speichern auf Diskette | 13 s | 14 s |
| Laden von Diskette | 8 s | 8 s |

**Warum 256 Farben kaum bremsen:** Der Grafikchip des Amiga 1200 holt das Bild in größeren Stücken und lässt dem Prozessor dadurch mehr Zeit. Dazu ist die neue Fassung für den schnelleren Prozessor übersetzt, die mit 32 Farben noch für den des Amiga 500.

**Wohin die Zeit geht,** nahe Karte schräg mit Zügen, rund 90 ms je Bild: etwa 31 ms kostet das Kopieren der Karte, etwa 27 ms das Zeichnen neuer Felder am Rand, etwa 9 ms Leisten und Fenster. Der Rest sind vor allem die Spielregeln.

## Speicher

| Byte | 256 Farben | 32 Farben |
|---|---|---|
| Bildspeicher | 435.632 | 242.432 |
| frei neben der Probe | 669.528 | 949.096 |
| davon bräuchte die Karte „Auslastung“ | 524.546 | 524.546 |
| bleibt mit Auslastung | 144.982 | 424.550 |

- **Alle vier Karten-Overlays passen.** Danach bleiben rund 140 KB für die größere Grafik.
- **Das Titelbild** (80 KB) braucht keinen eigenen Platz: Es wird wie bisher in den Bildspeicher geladen, bevor das Spiel beginnt.
- Wie viel ein echtes Kickstart 3.x belegt, ist nicht gemessen.

## Diskette

Eine Probediskette mit einem Programm von 420.000 Byte, dem Titelbild und beiden Sprachen belegt 547 von 880 KB. Daneben passen **6 späte Spielstände** zu je 52 KB. Die Programmgröße ist geschätzt: Die Probe hat jetzt 401.024 Byte, darin beide Sprachen und Messcode, aber noch die einfachere Grafik.

## Vorschlag für den Bildaufbau

1. **Aufbau der OCS-Version beibehalten,** mit 8 Bitplanes und den 157 Farben des Desktops. Er ist erprobt und schnell genug.
2. **Vierfache Geschwindigkeit anbieten.**
3. **Reserve, falls Aufgabe 2 oder 3 unter 10 Bilder je Sekunde fällt:** die Karte durch den Grafikchip verschieben lassen, statt sie in jedes Bild zu kopieren. Das spart höchstens die 31 ms für das Kopieren. Es ist aufwendiger und nicht erprobt. Weniger Farben auf der Karte wären der zweite Ausweg.
4. **Gelände aus Bausteinen zusammensetzen,** wie auf dem Amiga 500. Der Desktop zeichnet fast jedes Feld etwas anders. Fertig gespeichert wären das allein für die Felder ohne Fluss rund 1 bis 1,8 MB, so viel Speicher ist nicht da. Das Gelände wird dem Desktop deshalb ähnlich sehen, aber nicht Punkt für Punkt gleich.

## Prüfen

Im Emulator, zusammen mit Atari ST und Amiga 500. Die Werte stehen danach in `bau/probe/a1200-aga.txt`:

```bash
./bauen.sh probe
```

**Auf dem echten Amiga 1200:** Die Diskette dafür ist `bau/probe/probe-aga.adf`. Sie startet von selbst, misst zwei bis drei Minuten und schreibt die Werte als `PROBE.TXT` auf die Diskette. Die Diskette darf nicht schreibgeschützt sein. Nur für den Amiga 1200: Auf einem Amiga 500 stürzt sie ab, den Hinweis dafür baut erst Aufgabe 2.

Die Probe prüft auch, ob das Bild an den vier Ecken und in der Mitte richtig ankommt. In `PROBE.TXT` muss „Anzeige: in Ordnung“ und am Ende „Alles in Ordnung“ stehen.

## Nicht geprüft

- echter Amiga 1200 und echtes Kickstart 3.x
- wie die Farben auf einem Monitor oder Fernseher aussehen
- Tempo mit der größeren Grafik aus Aufgabe 3 und 4
- Tempo der Overlays
