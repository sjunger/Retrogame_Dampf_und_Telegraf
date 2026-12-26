# Phase 5a, Aufgabe 1: Machbarkeit auf Amiga 500 und Atari ST

Stand: 25.12.2026

## Ergebnis

**Das ganze Spiel ist auf beiden Geräten machbar, mit Abstrichen.** Eine Probe mit allen Regeln, allen Fenstern und fahrenden Zügen läuft durch, speichert auf Diskette und lädt wieder. Der Mac liest diese Spielstände mit derselben Prüfsumme.

| | Atari ST | Amiga 500 | Amiga 1200 (OCS-Version) |
|---|---|---|---|
| Bilder je Sekunde, nahe Karte steht, einfach | 23 | 19 | 40 |
| dasselbe, doppelt | 9 | **4** | 35 |
| Speichern auf Diskette | 14 s | 30 s | 13 s |
| Laden von Diskette | 15 s | 22 s | 8 s |

Ziel sind 10 Bilder je Sekunde. Gerechnet wurde der schwerste Fall: 64 Züge, mehr erlaubt das Spiel nicht. Alles ist im Emulator gemessen, nicht auf echten Geräten.

**Zu knapp sind drei Dinge,** Vorschläge dazu stehen unten:

- doppelte Geschwindigkeit bei vollem Netz auf dem Amiga 500
- schräges Verschieben der mittleren und weiten Karte auf beiden Geräten
- der Amiga 500 mit genau 1 MB, denn das konnte ich nur ausrechnen

## Tempo

Verschoben wird schräg um 16 Punkte je Bild, das ist der schwerste Fall. Züge fahren immer.

| Bilder je Sekunde | Atari ST | Amiga 500 | Amiga 1200 |
|---|---|---|---|
| nah, steht, einfach | 23,1 | 18,7 | 39,6 |
| nah, steht, doppelt | 9,3 | 3,7 | 35,4 |
| nah, steht, vierfach | 2,8 | 2,3 | 16,1 |
| nah, waagerecht, einfach | 15,2 | 8,9 | 35,9 |
| nah, schräg, Pause | 16,6 | 14,7 | 23,4 |
| nah, schräg, einfach | 10,7 | 6,4 | 18,3 |
| nah, schräg, doppelt | 4,6 | 3,1 | 14,2 |
| mittel, steht, einfach | 20,5 | 10,7 | 38,4 |
| mittel, schräg, einfach | 5,6 | 3,4 | 11,0 |
| weit, steht, einfach | 9,6 | 6,9 | 23,6 |
| weit, schräg, einfach | 3,4 | 2,1 | 6,3 |

Weitere Zeiten:

| | Atari ST | Amiga 500 | Amiga 1200 |
|---|---|---|---|
| Spielregeln je Tick | 18,1 ms | 18,2 ms | 7,5 ms |
| mit Oberfläche | 31,2 ms | 28,0 ms | 11,6 ms |
| Fenster zeichnen | 0,1 bis 0,2 s | 0,3 bis 0,45 s | 0,1 bis 0,15 s |
| Zoomen auf mittel | 0,6 s | 1,3 s | 0,5 s |
| Zoomen auf weit | 1,2 s | 2,4 s | 1,0 s |
| Neues Spiel anlegen | 1,0 s | 1,0 s | 0,3 s |

Vierfach bleibt wie festgelegt dem Desktop vorbehalten.

**Neuer Kartenaufbau auf dem Atari ST:** Die Karte steht fertig gezeichnet im Speicher und wird in jedes Bild kopiert. Damit entfällt die Grenze von 48 verschiedenen Kacheln, Gleise und Städte kosten beim Verschieben nichts extra. Dafür bewegt sich die Karte waagerecht in Schritten von 16 Punkten.

## Was schon schneller geworden ist

- **Atari ST, Tick mit Oberfläche:** von 63 auf 31 ms. Die Spuren der Züge werden ohne Division nachgeführt.
- **Atari ST, Fenster:** von rund 0,5 auf 0,2 s.
- **Spielstand rechnen auf dem Atari ST:** von 6,0 auf 2,7 s, durch eine größere Tabelle für die Prüfsumme (1 KB). Das Dateiformat ist unverändert.

Regeln und Prüfsummen des Spiels haben sich dadurch nicht geändert.

## Speicher

| Byte | Atari ST | Amiga 500 |
|---|---|---|
| Spielwelt | 226.940 | 226.940 |
| Oberfläche | 4.544 | 4.544 |
| Bild | 99.776 | 228.920, muss Chip-RAM sein |
| Programm mit allen Daten, ohne Bild | im freien Speicher schon abgezogen | 470.064, einschließlich Spielwelt |
| frei neben der Probe | 261.018 | rechnerisch rund 325.000, abzüglich Betriebssystem |

Beim Amiga 500 ist die letzte Zahl **nur gerechnet**. Das freie AROS im Emulator belegt selbst rund 310 KB, damit startet die Probe bei 1 MB nicht. Gemessen wurde deshalb mit 1,5 MB, der Zusatz ist gleich langsam.

- **Stapel:** höchstens 2.176 Byte. Der Amiga gibt Programmen oft nur 4 KB, die Probe nimmt sich 8 KB.
- **Overlays:** Die Auslastung braucht 524.546 Byte und fällt auf 1 MB weg. Angebot und Telegraf brauchen kaum Speicher. Die Nachfrage wird wie das Angebot gezeichnet und ginge aus Sicht des Speichers ebenfalls. Das Tempo der Overlays ist nicht gemessen.

## Diskette

- Ein später Spielstand hat rund 52 KB. Neben dem Programm passen geschätzt 8 auf eine Atari-Diskette (720 KB) und 10 auf eine Amiga-Diskette (880 KB).
- **Atari ST:** Dateien gehen, ohne die eigene Anzeige abzuschalten.
- **Amiga:** Das Betriebssystem wird für den Zugriff kurz eingeschaltet, das Bild bleibt stehen. Danach wird alles auf die Diskette geschrieben, bevor das Spiel weiterläuft.
- Geschrieben wird immer zuerst eine neue Datei, dann ersetzt sie die alte. Bricht das Speichern vorher ab, bleibt der alte Stand erhalten.
- Eine volle oder schreibgeschützte Diskette ist nicht erprobt.

## Empfehlungen für Aufgabe 2 und 3

1. **Mittlere und weite Karte:** beim Verschieben größere Sprünge und dafür weniger Zwischenbilder, oder in Pausen vorauszeichnen.
2. **Doppelte Geschwindigkeit auf dem Amiga 500:** Die Spielzeit hält fast mit (18,4 statt 20 Ticks je Sekunde), nur das Bild wird ruckelig. Gelingt keine Beschleunigung, ist zu entscheiden, ob das so bleibt.
3. **Speichern:** eine Anzeige mit Fortschritt, denn eine halbe Minute ohne Rückmeldung wirkt wie ein Absturz. Automatisches Speichern nur mit Festplatte bleibt richtig.
4. **Amiga:** Programm und Bild sparsam halten, bis der Start mit 1 MB auf dem echten Gerät belegt ist.

## Testen

```bash
./bauen.sh probe
```

Dauert rund zehn Minuten, der emulierte Amiga 500 ist langsam. Dabei erscheinen zwei Fenster. Am Ende muss dreimal `in Ordnung` stehen, die Werte liegen in `bau/probe/`. Der Desktop muss vorher gebaut sein.

Für echte Geräte: Gerätetest.

## Nicht geprüft

- Echte Geräte: MiSTeryNano, NanoMig, Amiga 1200
- Echtes TOS und echtes Kickstart
- Amiga 500 mit genau 1 MB
- Richtige Grafik: Gezeichnet wird noch die Testgrafik
- Gegner neben der Oberfläche: Sie sind nur im Kern gemessen (`docs/phase4.md`)
