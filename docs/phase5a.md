# Phase 5a: Amiga OCS und Atari ST

Bericht zu den Aufgaben ab Nummer 2. Aufgabe 1 steht in [phase5a-machbarkeit.md](phase5a-machbarkeit.md).

**Stand:** Alle zehn Aufgaben sind gebaut. Im Emulator läuft das Szenario auf Atari ST und Amiga 500 mit 1 MB bis 1914, siehe [Aufgabe 10](#aufgabe-10-abnahme). Offen ist die Abnahme auf echten Geräten mit der Checkliste.

## Aufgabe 2: Atari ST spielbar

Auf der Diskette `bau/atari/spiel.st` ist jetzt das ganze Spiel statt der Testkarte: Startmenü, Szenario, Gegner, Bauen, Züge, alle Fenster. Gezeichnet wird noch mit der einfachen Testgrafik.

### Bedienung

Wie am Desktop, mit Maus und denselben Tasten. Unterschiede:

- **Geschwindigkeit:** Pause, einfach und doppelt. Der Knopf für vierfach fehlt.
- **Karten mit `K`:** Angebot, Nachfrage und Telegraf. Die Auslastung fehlt, sie braucht mehr als 500 KB Speicher. Die Nachfrage war nicht geplant, kostet aber nichts extra.
- **Verschieben:** waagerecht in Schritten von 16 Punkten, senkrecht punktgenau.
- **Fremde Gleise und Bahnhöfe:** Die Gegner sind blau, braun und grau. Der Atari hat nur 16 Farben.
- **`Undo`** nimmt den letzten Bau zurück, wie `Z`.
- **Fenster** zeigen neue Werte bei laufendem Spiel nur etwa alle zwei Sekunden. Sie zu zeichnen dauert bis zu 0,2 Sekunden.
- **Speichern und Laden** kommen erst mit Aufgabe 4. Vor dem Beenden fragt das Spiel deshalb immer nach.
- **Ton:** siehe Aufgabe 8.

### Wie das Bild entsteht

Die Karte mit allem, was fest auf ihr steht, liegt fertig gezeichnet im Speicher. Leisten und Fenster liegen in einem zweiten Bild darüber. Je Bild wird nur erneuert, was sich geändert hat, dazu kommen Züge und Mauszeiger.

### Messwerte

Hatari mit EmuTOS, 68000 bei 8 MHz, 1 MB.

| Karte verschieben, ein Zug fährt | nah | mittel | weit |
|---|---|---|---|
| waagerecht, Pause | 13,3 Bilder/s | 11,2 | 9,8 |
| schräg, Pause | 9,1 | 7,4 | 7,1 |
| schräg, einfache Geschwindigkeit | 7,8 | 6,3 | 5,7 |

Schräg ist der ungünstigste Fall. Unter 5 Bildern je Sekunde schlägt `./bauen.sh atari` fehl. Das frühere Ziel von 10 galt für die leere Testkarte.

| Sonst | |
|---|---|
| Neues Spiel | 1,6 s |
| Zoomen | 0,5 s |
| Fenster öffnen | 0,3 bis 0,4 s |
| Frei neben dem Testprogramm | 106 KB von 1 MB |

Mit 64 fahrenden Zügen (`./bauen.sh probe`) sinkt das Tempo: Steht die nahe Karte, sind es 18 Bilder je Sekunde, doppelt 7. In der weiten Stufe sind es 7, schräg verschoben 4.

### Automatisch geprüft

`./bauen.sh atari` spielt im Emulator das Kapitel „Die erste Strecke“ aus dem Handbuch, mit den Bytes, die Tastatur und Maus senden: neues Spiel, Gleis, Rückgängig, Bahnhöfe, Lok, Wagen, Fahrplan, Fahrt, dazu sechs Fenster, drei Zoomstufen, drei Karten und Beenden. Nach den Schritten muss das Bild Punkt für Punkt so aussehen, als wäre es ganz neu gezeichnet. Bericht und Bilder liegen danach in `bau/atari/test/`.

### Nicht geprüft

- Echte Geräte und echtes TOS
- Mehrere Stunden Spielen am Stück, auch nicht im Emulator
- Schwarzweiß-Monitor: siehe unten, „Schwarzweiß-Monitor“

### Für Aufgabe 4 vorgemerkt

Die Prüfsumme über ein ganzes Spiel dauert auf dem Atari ST 3 Sekunden. Sobald es Speicherplätze gibt, würde ein neues Spiel deshalb rund 5 statt 1,5 Sekunden brauchen.

## Aufgabe 3: Amiga OCS spielbar

Auf der Diskette `bau/amiga/spiel-ocs.adf` ist jetzt das ganze Spiel statt der Testkarte, mit denselben Fenstern und derselben Bedienung wie auf dem Atari ST. Sie läuft auf Amiga 500 und Amiga 1200. Gezeichnet wird noch mit der einfachen Testgrafik.

### Unterschiede zum Atari ST

- **Verschieben:** in alle Richtungen punktgenau.
- **Mauszeiger:** bewegt sich auch dann flüssig, wenn das Spiel gerade rechnet oder zeichnet.
- **Gegner** haben eigene Farben.
- **`Undo`** gibt es auf der Tastatur nicht, `Z` nimmt den letzten Bau zurück.

Wie auf dem Atari ST fehlen Speichern und Laden (Aufgabe 4), Ton (Aufgabe 8), die Karte Auslastung und die vierfache Geschwindigkeit. Die AGA-Version zeigt bis Phase 5b die Testkarte.

### Icon

- **Amiga:** Diskette und Programm haben auf der Workbench ein eigenes Icon mit Lok und Telegrafenmast. Die Vorlage ist `daten/symbole/diskette.txt`, Punkt für Punkt als Text. Unter dem Icon der Diskette steht der Name des Spiels.
- **Atari ST:** nicht möglich. Der Desktop des ST zeigt für Disketten feste Icons aus dem Betriebssystem, eine Diskette kann kein eigenes mitbringen.
- **Blog:** `docs/bilder/blog-100x100.png`, 100 × 100 Punkte, runde Ecken, außen durchsichtig. Neu erzeugen: `bau/desktop/blogbild docs/bilder/blog-100x100.png`.

### Messwerte

FS-UAE mit AROS, Bilder je Sekunde, ein Zug fährt:

| Karte verschieben | nah | mittel | weit |
|---|---|---|---|
| Amiga 500, waagerecht, Pause | 11,6 | 7,9 | 7,2 |
| Amiga 500, schräg, Pause | 9,0 | 5,4 | 5,2 |
| Amiga 500, schräg, einfache Geschwindigkeit | 7,8 | 4,8 | 4,2 |

Steht die Karte, sind es bis zu 50. Der Amiga 1200 schafft beim Verschieben mindestens 8,4. Unter 3,5 schlägt `./bauen.sh amiga` fehl. Ein neues Spiel braucht auf dem Amiga 500 1,7 Sekunden, ein Fenster 0,3 bis 0,5.

Durch den gemeinsamen Bildaufbau wurde der Atari ST in der nahen Karte schneller (14,2 statt 12,8 waagerecht), in der weiten Karte kaum langsamer (5,5 statt 5,7 im ungünstigsten Fall).

### Speicher

Das Spiel braucht auf dem Amiga rund 800 KB, davon rund 365 KB Chip-RAM. Es startet noch mit 450 KB langsamem und 365 KB Chip-RAM am Stück. Ein Amiga 500 mit 1 MB und Kickstart 1.3 sollte mehr frei haben. Geprüft ist das nur nachgestellt: Das freie AROS belegt selbst rund 310 KB mehr als Kickstart. Der Emulator bekommt deshalb 1,5 MB, und ein Hilfsprogramm belegt den Überschuss.

### Automatisch geprüft

`./bauen.sh amiga` spielt denselben Bedienungstest wie auf dem Atari ST, auf Amiga 500 und Amiga 1200, und vergleicht das Bild Punkt für Punkt. Dazu startet es das fertige Spiel mit knappem Speicher. Berichte liegen danach in `bau/amiga/test-*/platte/`.

### Nicht geprüft

- Echte Geräte und echtes Kickstart
- Icons auf einer echten Workbench und der Start per Doppelklick
- Der Mauszeiger wird vom Bildvergleich nicht erfasst
- Mehrere Stunden Spielen am Stück
- NTSC-Geräte: Das Bild ist für PAL gebaut

## Aufgabe 4: Disketten

Amiga OCS und Atari ST fragen beim Start nach der Sprache, speichern und laden Spielstände, und die Stände lassen sich mit dem Desktop tauschen.

### Sprache

Das Programm zeigt zuerst zwei Knöpfe, Deutsch und Englisch. Tasten: `1` oder `D`, `2` oder `E`, `Esc` beendet. Geladen wird nur die gewählte Sprache. Im Spiel lässt sie sich weiter umschalten, die Diskette muss dann im Laufwerk liegen. Fehlt die Textdatei, steht ihr Name rot unter dem Knopf.

### Speichern und Laden

- Acht Plätze wie am Desktop, in denselben Fenstern. Solange die Diskette arbeitet, steht „Lädt …“ oder „Speichert …“ im Bild.
- **Automatisch gespeichert wird nur mit Festplatte**, und zwar im Januar. Von Diskette fragt das Spiel nach, bevor ungesicherte Änderungen verloren gehen: beim Beenden, beim Laden und bei einem neuen Spiel.
- Ein neuer Stand wird erst ganz geschrieben und ersetzt dann den alten. Auf dem Atari ST ist geprüft, dass der alte bei voller Diskette erhalten bleibt.
- Auf die Atari-Diskette passen nicht alle acht Plätze, geschätzt sechs bis sieben. Dann erscheint „Diskette falsch, voll, geschützt?“.

### Diskette wechseln

- **Amiga:** Das Spiel schreibt nur auf die Diskette, mit der es gestartet wurde. Liegt eine andere im Laufwerk, erscheint die Meldung, und die fremde Diskette bleibt unberührt. Der erste Entwurf hatte im Test eine fremde Diskette beschädigt, deshalb diese strenge Regel. Eine eigene Spielstand-Diskette ist damit auf dem Amiga nicht möglich.
- **Atari ST:** Das Betriebssystem erkennt den Wechsel an der Seriennummer der Diskette. Das ist nicht geprüft.

### Austausch mit dem Desktop

Die Dateien sind auf allen Geräten gleich aufgebaut. Mit Abbildern geht es so (statt `st` auch `amiga` oder der Pfad eines Abbilds):

```bash
./bauen.sh austausch st zeigen
```

```bash
./bauen.sh austausch st bringen 1
```

```bash
./bauen.sh austausch st holen 2
```

`bringen` kopiert vom Desktop auf die Diskette, `holen` umgekehrt. Beides nimmt den ersten freien Platz und überschreibt nie etwas. `st` und `amiga` meinen die Disketten von `./bauen.sh zeigen`. Sie liegen in `bau/spielen/` und behalten ihre Spielstände, wenn das Spiel neu gebaut wird.

Unter Linux heißen die Dateien am Desktop klein geschrieben, zum Beispiel `stand1.sav`. Wer von Hand kopiert, muss darauf achten.

### Messwerte

Im Emulator, mit einem frühen Spielstand von rund 50 KB:

| | Atari ST, Diskette | Amiga 500, Diskette | Amiga 1200, Festplatte |
|---|---|---|---|
| Neues Spiel | 3,4 s | 5,3 s | 0,8 s |
| Speichern | 13,3 s | 23,4 s | 2,3 s |
| Laden, mit Menü | 15,1 s | 24,8 s | 6,0 s |
| Langsamstes Verschieben der Karte | 5,5 Bilder/s | 4,2 Bilder/s | 8,6 Bilder/s |

### Automatisch geprüft

- `./bauen.sh atari` und `./bauen.sh amiga`: Sprachauswahl, fehlende Textdatei, Speichern, Überschreiben und Laden. Ein Spielstand vom Desktop wird geladen, einer vom Gerät am Desktop gelesen, die Prüfsummen stimmen überein. Auf dem Atari ST dazu die volle Diskette, auf dem Amiga 500 der Wechsel zu einer fremden Diskette und zurück.
- Desktop-Tests: Verhalten mit langsamer Diskette, Nachfragen, volle Diskette.

### Von Hand im Emulator geprüft

- Der Befehl `austausch` und das Übernehmen der Spielstände auf eine neu gebaute Diskette
- Schreibgeschützte Diskette: Beide Testprogramme laufen bis zum Ende und bleiben nicht hängen. Ob die Meldung richtig erscheint, ließ sich so nicht ablesen.

### Nicht geprüft

- Echte Geräte, echtes TOS und echtes Kickstart, echte Disketten und Laufwerke
- Diskettenwechsel auf dem Atari ST
- Start per Doppelklick von der Workbench
- Spielstände später Spiele auf diesen Geräten. Sie sind mit rund 57 KB etwas größer.

## Aufgabe 6: Grafik der Karte

Beide Geräte zeichnen die Karte jetzt im Stil „Modellbahn“, Entwurf B („Ruhig“) aus der [Stilprobe](stilprobe-alt.md): der Amiga mit 32, der Atari ST mit 16 Farben.

| | Amiga 500 | Atari ST |
|---|---|---|
| nah | ![Amiga, nah](grafik/amiga-nah.png) | ![Atari ST, nah](grafik/atari-nah.png) |
| mittel | ![Amiga, mittel](grafik/amiga-mittel.png) | ![Atari ST, mittel](grafik/atari-mittel.png) |
| weit | ![Amiga, weit](grafik/amiga-weit.png) | ![Atari ST, weit](grafik/atari-weit.png) |

Für die Bilder sind die Städte vergrößert, damit alle Arten von Häusern zu sehen sind.

### Was zu sehen ist

- **Gelände:** Wiese, Wald, Hügel und Berge mit runden Übergängen, Flüsse mit Ufer.
- **Städte:** Häuser, die mit der Einwohnerzahl mehr werden. Innen entstehen mehrstöckige, neben der Mitte steht eine Kirche.
- **Betriebe:** jede Art mit eigenem Gebäude neben der Stadt.
- **Gleise:** nah mit Schwellen, dazu Ausweichstellen und Telegrafenmasten. Bahnhöfe haben Bahnsteig und Gebäude. Ist daneben kein Feld frei, steht dort ein Haltepunkt.
- **Züge:** Lok und Wagen in der Farbe der Firma, nah mit sichtbarer Fracht.

### Unterschiede zum Desktop

- Keine Dampfwolken.
- In den Karten Angebot, Nachfrage und Telegraf fehlen Häuser und Gelände außer den Flüssen. So bleiben die Kreise lesbar.
- Fenster, Symbole und Lokbilder folgten mit Aufgabe 7.
- Mit Pfeiltasten läuft die Karte schräg jetzt etwa so schnell wie geradeaus, vorher war sie schneller.
- Während die Karte läuft, erneuert sich die untere Leiste nur einmal je Sekunde.

### Für später

Das Gelände steckt allein in `plattform/alt/gelaende.c`. Für Entwurf A („Getupft“) auf Geräten mit mehr Speicher muss nur diese Datei ausgetauscht werden.

### Messwerte

Karte verschieben, ein Zug fährt, Bilder je Sekunde im Emulator. In Klammern der Wert mit Testgrafik:

| | nah | mittel | weit |
|---|---|---|---|
| Atari ST, waagerecht, Pause | 11,6 (13,3) | 9,2 (11,2) | 8,6 (9,8) |
| Atari ST, schräg, Pause | 8,2 (9,1) | 6,0 (7,4) | 6,2 (7,1) |
| Atari ST, schräg, einfache Geschwindigkeit | 6,9 (7,8) | 5,2 (6,3) | 5,1 (5,7) |
| Amiga 500, waagerecht, Pause | 7,5 (11,6) | 6,1 (7,9) | 5,9 (7,2) |
| Amiga 500, schräg, Pause | 5,6 (9,0) | 4,2 (5,4) | 4,7 (5,2) |
| Amiga 500, schräg, einfache Geschwindigkeit | 4,9 (7,8) | 3,7 (4,8) | 3,9 (4,2) |

Die Grenzen für den Test bleiben bei 5,0 (Atari ST) und 3,5 (Amiga 500). Beide sind knapp eingehalten. Der Amiga 1200 schafft mindestens 7,8 (vorher 8,6). Schräg legt die Karte je Bild ein Viertel weniger zurück als bei der Messung mit Testgrafik, sonst wären diese Werte niedriger.

Die Karte aufzubauen ist deutlich mehr Arbeit als mit der Testgrafik. Ein Teil davon wurde an anderer Stelle eingespart.

| Sonst | Atari ST | Amiga 500 |
|---|---|---|
| Neues Spiel | 1,8 s | 2,3 s |
| Zoomen auf die mittlere Stufe | 0,9 s | 1,5 s |
| Frei neben dem Testprogramm | 144 KB von 1 MB | 77 KB, mit nachgestelltem 1 MB |

Mit 64 fahrenden Zügen, dem schwersten Fall (`./bauen.sh probe`), Bilder je Sekunde:

| | Atari ST | Amiga 500 | Amiga 1200 |
|---|---|---|---|
| nah, steht, einfach | 17,8 | 18,3 | 38,7 |
| nah, steht, doppelt | 6,7 | 6,0 | 35,4 |
| nah, schräg, einfach | 6,6 | 4,9 | 11,1 |
| mittel, steht, einfach | 14,6 | 8,7 | 31,5 |
| mittel, schräg, einfach | 4,4 | 3,7 | 8,5 |
| weit, steht, einfach | 5,1 | 5,2 | 14,1 |
| weit, schräg, einfach | 3,8 | 3,2 | 7,1 |

### Automatisch geprüft

- Der Bedienungstest spielt auf Atari ST, Amiga 500 und Amiga 1200 die erste Strecke und vergleicht das Bild Punkt für Punkt.
- Das Spiel startet auf dem Amiga 500 mit 450 KB langsamem und 370 KB Chip-RAM.
- Neuer Desktop-Test `altkarte`: Er zeichnet die Karte beider Geräte am Rechner, über 1000 Spieltage und in allen drei Stufen. Er findet Zellen, die sich unbemerkt ändern, und fertige Kacheln, die nicht stimmen. Mit absichtlich eingebauten Fehlern gegengeprüft.

Einmal von Hand geprüft: Der Atari ST zeichnet in allen drei Stufen Punkt für Punkt dasselbe wie der Mac, und der Bedienungstest besteht dort auch von Festplatte.

### Nicht geprüft

- Echte Geräte, vor allem die Farben auf einem echten Monitor
- Eine Karte mit vielen Gegnern und Zügen über viele Spieljahre

## Aufgabe 7: Grafik der Oberfläche

Leisten, Fenster, Symbole, Lokbilder, Zeitung und Titelbild haben jetzt auch auf beiden alten Geräten den Stil der Modellbahn. Die Bilder rechnet das Projekt beim Bauen aus denen des Desktops um.

| | Amiga 500 | Atari ST |
|---|---|---|
| Stadt | ![Amiga, Stadt](grafik/amiga-stadt.png) | ![Atari ST, Stadt](grafik/atari-stadt.png) |
| Zug kaufen | ![Amiga, Kauf](grafik/amiga-kauf.png) | ![Atari ST, Kauf](grafik/atari-kauf.png) |
| Zeitung | ![Amiga, Zeitung](grafik/amiga-zeitung.png) | ![Atari ST, Zeitung](grafik/atari-zeitung.png) |
| Zug | ![Amiga, Zug](grafik/amiga-zug.png) | ohne Bild, siehe unten |

![Sprachauswahl auf dem Amiga](grafik/amiga-sprachwahl.png)

### Was zu sehen ist

- **Sprachauswahl:** dahinter das Titelbild mit Zug auf der Brücke. Die Knöpfe stehen nebeneinander. Es liegt als `TITEL.BLD` auf der Diskette. Fehlt die Datei, bleibt der Hintergrund einfarbig.
- **Leisten und Fenster:** Holz und Papier, gedrückte Knöpfe sind hell, gesperrte blass.
- **Bauleiste und Stadt:** gezeichnete Symbole für Werkzeuge und Betriebe.
- **Zug kaufen:** ein Bild der Lok, über der die Maus steht, sonst der neuesten.
- **Zeitung:** ein kleines Bild in Brauntönen, je nach Lage. Kommt genau eine neue Lok, zeigt das Bild sie mit Namen. Bei Warnungen vor der Pleite und mehreren neuen Loks steht dort Text.

### Unterschiede zum Desktop

- Der **Atari ST** zeigt im Zugfenster kein Bild des Zugs. Bei 200 Zeilen ist unter dem Fenster kein Platz. Der Amiga hat 256 Zeilen und zeigt es.
- Fenster werfen keinen Schatten, das Holz hat keine Maserung.
- Das Titelbild erscheint nur bei der Sprachauswahl, nicht hinter dem Startmenü.

### Messwerte

Im Emulator, in Klammern der Wert nach Aufgabe 6:

| | Atari ST | Amiga 500 |
|---|---|---|
| Langsamstes Verschieben der Karte | 5,1 Bilder/s (5,1) | 3,7 Bilder/s (3,7) |
| Titelbild von Diskette laden | 2,3 s (neu) | 7,9 s (neu) |
| Frei neben dem Testprogramm | 131 KB (144) | 62 KB (77) |

Der Start dauert durch das Titelbild also länger, vor allem auf dem Amiga. Aufgabe 8 (Ton) muss mit den 62 KB auf dem Amiga auskommen.

Ein Fenster zu zeichnen dauert in der Probe (`./bauen.sh probe`):

| | Atari ST | Amiga 500 | Amiga 1200 |
|---|---|---|---|
| Stadt | 186 ms | 230 ms | 85 ms |
| Züge | 106 ms | 145 ms | 50 ms |
| Bank | 167 ms | 200 ms | 75 ms |
| Aufgaben | 230 ms | 250 ms | 95 ms |

Mit 64 fahrenden Zügen bleibt das Tempo wie nach Aufgabe 6: nahe Karte, einfache Geschwindigkeit 17,8 (Atari ST), 18,3 (Amiga 500) und 38,4 Bilder je Sekunde (Amiga 1200).

### Automatisch geprüft

- Der Bedienungstest auf Atari ST, Amiga 500 und Amiga 1200 vergleicht das Bild weiter Punkt für Punkt, jetzt mit verzierten Fenstern. Neu darin: die Sprachauswahl mit und ohne Titelbild.
- Der Bildvergleich ist strenger als bisher und fand zwei Fehler dieser Aufgabe: Bildreste links neben Stadt- und Kauffenster und auf dem Amiga im Spalt unter dem Zugfenster. Beide sind behoben.
- Das Spiel startet auf dem Amiga 500 weiter mit 450 KB langsamem und 370 KB Chip-RAM.
- Neuer Desktop-Test `altfenster`: Er zeichnet die wichtigsten Fenster beider Geräte, in der strengen Fassung mit Prüfung auf Speicherfehler. Ob sie gut aussehen, prüft er nicht.

### Nicht geprüft

- Echte Geräte, vor allem die Lesbarkeit und die Farben auf einem echten Monitor
- Aussehen der verzierten Fenster auf Englisch

## Aufgabe 8: Ton

Amiga OCS und Atari ST spielen dieselben Geräusche und dieselbe Titelmelodie wie der Desktop, jeder mit den Mitteln seines Tonchips. Was wann klingt und wie man es am Mac anhört, steht in [ton.md](ton.md).

- **Amiga:** kurze Aufnahmen, beim Bauen gerechnet, 19 KB.
- **Atari ST:** Rechtecktöne und Rauschen aus dem Soundchip.
- **Lautstärke:** `M` und der Regler im Menü. Sie wird nicht gemerkt, jeder Start beginnt mit Stufe 3.
- **Diskette:** Fahrgeräusche schweigen, solange gelesen oder geschrieben wird. Auf dem Amiga schweigt dann alles.

### Messwerte

Im Emulator, in Klammern der Wert nach Aufgabe 7:

| | Atari ST | Amiga 500 |
|---|---|---|
| Langsamstes Verschieben der Karte | 5,1 Bilder/s (5,1) | 3,6 Bilder/s (3,7) |
| Frei neben dem Testprogramm | 116 KB (131) | 55 KB (62) |

Mit 64 fahrenden Zügen, nahe Karte und einfacher Geschwindigkeit sind es 17,3 (17,8) auf dem Atari ST, 17,2 (18,3) auf dem Amiga 500 und 37,5 (38,4) Bilder je Sekunde auf dem Amiga 1200.

Mit dem Ton startete das Spiel auf einem Amiga mit 1 MB zunächst nicht mehr. Fenster, Menü und Spielstände sind dort jetzt platzsparend übersetzt, seitdem startet es wieder.

### Geprüft

- Der Bedienungstest liest auf beiden Geräten am Tonchip ab, dass Melodie, Hammer und Fahrgeräusch wirklich spielen und danach Ruhe ist. Münzen und Pfiff prüft er im Spiel.
- Atari ST: Die Melodie, im Emulator aufgenommen, hat die richtigen Noten im richtigen Tempo.
- Am Mac nachgerechnet: Alle Geräusche beider Geräte sind hörbar, enden und bleiben bei Stufe 0 stumm.

### Nicht geprüft

- Echte Geräte
- Eine Tonaufnahme aus dem Amiga-Emulator
- Ob es gefällt

## Aufgabe 9: Handbuch

Beide Ausgaben beschreiben jetzt Amiga und Atari ST:

- **Kapitel 2:** Starten, Speichern auf Diskette, Festplatte, Spielstände tauschen und eine Tabelle der Unterschiede. Dazu ein Bild von jedem Gerät, bei jedem Bau neu gezeichnet.
- **Kapitel 3:** Hinweis auf die fehlende vierfache Geschwindigkeit.
- **Anhang:** Tasten, die nur am Desktop oder nur auf dem Atari ST gelten, und eigene Punkte in der Fehlerbehebung.

Es ist kein eigenes Kapitel, weil die Spezifikation zwölf Kapitel festlegt.

### Geprüft

- Tasten, Dateinamen und Meldungen mit dem Programm verglichen
- Die neuen Seiten beider Ausgaben angesehen, damit auch das Zugfenster (Amiga) und das Stadtfenster (Atari ST) auf Englisch

### Nicht geprüft

- Die Anleitung an echten Geräten, vor allem der Start von Festplatte und die Startdauer

## Schwarzweiß-Monitor

Zusätzliche Aufgabe: Viele Atari ST standen an einem Monitor, der nur Schwarz und Weiß zeigt, dafür mit 640 × 400 statt 320 × 200 Punkten. Bisher beendete sich das Spiel dort ohne Hinweis. Jetzt läuft es, mit derselben Diskette. Den Monitor erkennt es beim Start selbst.

| | |
|---|---|
| ![nah](grafik/atari-sw-nah.png) | ![weit](grafik/atari-sw-weit.png) |
| ![Vorschau beim Bauen](grafik/atari-sw-bauen.png) | ![Zugfenster](grafik/atari-sw-zug.png) |

Die Bilder stammen aus dem Emulator.

### Was zu sehen ist

- **Karte:** Wiese weiß, Wald dunkel, Hügel hellgrau, Wasser quer gestreift.
- **Firmen:** eigene Gleise durchgehend schwarz, die der drei Gegner quer gestreift, kariert und fein gepunktet. Loks und Bahnhofsdächer haben dasselbe Muster, deine sind längs gestreift.
- **Bauen:** Eine mögliche Strecke ist schwarz, eine unmögliche gestreift.
- **Schrift:** immer schwarz oder weiß, nur Unwichtiges grau. Rote Zahlen gibt es nicht, das Minuszeichen bleibt.
- **Titelbild:** eigene Fassung in voller Auflösung, `TITEL_SW.BLD`.

### Wie es funktioniert

Das Spiel rechnet weiter mit 320 × 200 Punkten in 16 Farben. Aus jedem Punkt wird ein Muster aus zwei mal zwei feinen Punkten, die Liste steht in `plattform/atari/muster_sw.h`. Umgerechnet wird nur, was neu gezeichnet ist, nicht jedes Bild.

### Messwerte

Hatari mit EmuTOS, 68000 bei 8 MHz, 1 MB, Bilder je Sekunde. Dahinter in Klammern der Farbmonitor:

| Karte verschieben, ein Zug fährt | nah | mittel | weit |
|---|---|---|---|
| waagerecht, Pause | 8,9 (11,2) | 6,8 (9,2) | 6,8 (8,5) |
| schräg, Pause | 6,7 (8,3) | 4,5 (6,0) | 4,7 (6,1) |
| schräg, einfache Geschwindigkeit | 5,5 (6,8) | 3,7 (5,0) | 3,8 (5,0) |

| Sonst | |
|---|---|
| Neues Spiel | 2,0 s (1,8) |
| Zoomen auf die mittlere Stufe | 1,2 s (0,9) |
| Frei neben dem Testprogramm | 99 KB von 1 MB, an beiden Monitoren (vorher 116) |

Der Farbmonitor liegt mit 5,0 jetzt genau auf seiner Untergrenze (vorher 5,1).

Unter 3,5 schlägt der Test fehl, wie beim Amiga 500.

### Automatisch geprüft

- `./bauen.sh atari` spielt den Bedienungstest auch am Schwarzweiß-Monitor, mit Vergleich Punkt für Punkt und Austausch der Spielstände.
- `MESSUNG.TOS` und der Desktop-Test `altkarte` vergleichen die schnelle Umrechnung mit der Liste der Muster.

### Nicht geprüft

- Ein echter Schwarzweiß-Monitor und MiSTeryNano. Die Muster flimmern dort vielleicht anders als am Mac.
- Das Tempo der Musik am Schwarzweiß-Monitor: Er zeigt 71 statt 50 Bilder je Sekunde, das Spiel gleicht das aus. Nachgerechnet, aber nicht aufgenommen.
- Mehrere Gegner gleichzeitig im Bild. Angesehen ist nur einer.
- Das Tempo mit 64 Zügen am Schwarzweiß-Monitor

## Aufgabe 10: Abnahme

Das Szenario läuft im Emulator auf beiden Geräten mit 1 MB **von 1838 bis 1914 durch**, mit dem echten Spiel samt Zeitungen, Etappen und Auswertung.

| Lauf | Start von | Ergebnis |
|---|---|---|
| Atari ST, Farbmonitor | Festplatte | 77 Zeitungen, 3 Etappen, 100 Punkte, Platz 1 |
| Atari ST, Schwarzweiß-Monitor | Diskette | ebenso |
| Amiga 500 | Festplatte | ebenso |

Zu jedem Jahresbeginn hatten alle drei dieselbe Prüfsumme wie der Desktop, am Ende `2920071A`. Den letzten Spielstand liest der Desktop richtig.

### Wie der Lauf funktioniert

`./bauen.sh dauerlauf` dauert rund zwölf Minuten. Ein rechnender Spieler spielt zuerst am Desktop gegen drei Gegner auf „Leicht“, seine 2090 Befehle werden mitgeschrieben. Die Geräte spielen sie zum selben Zeitpunkt nach. Er selbst passt nicht in 1 MB. Dazwischen läuft die Zeit so schnell, wie das Gerät rechnen kann. Etwa alle zehn Jahre prüft der Lauf drei Zoomstufen, eine Zusatzkarte und fünf Fenster Punkt für Punkt und spielt zehn Sekunden in normaler Geschwindigkeit. 1876 speichert er und lädt den Stand wieder.

### Gefunden und behoben

**Telegrafenleitungen bauen war spät im Spiel sehr langsam.** Nach jedem Stück suchte das Spiel die ganze Karte neu ab, auf dem Amiga 500 zuletzt rund 0,9 Sekunden lang. Eine gezogene Leitung besteht aus bis zu acht Stücken. Jetzt sucht es einmal für alle zusammen, vor dem nächsten Tick. 500 Stücke brauchen statt 313 nur noch 4,5 Sekunden. Die Spielregeln und alle Prüfsummen bleiben gleich, ein neuer Test vergleicht beide Wege.

### Tempo über die Jahre

Die Karte steht in der nahen Stufe, Bilder je Sekunde:

| Jahr | Züge aller Firmen | Atari ST, einfach / doppelt | Schwarzweiß | Amiga 500 |
|---|---|---|---|---|
| 1844 | 34 | 21,5 / 9,4 | 19,8 / 7,6 | 18,8 / 10,3 |
| 1864 | 47 | 14,2 / 5,6 | 11,8 / 5,0 | 12,7 / 6,2 |
| 1884 | 46 | 12,5 / 6,1 | 10,1 / 5,0 | 13,1 / 5,5 |
| 1914 | 45 | 11,9 / 4,8 | 9,9 / 4,3 | 10,5 / 5,0 |

- **Doppelte Geschwindigkeit** erreicht ab etwa 1900 nur noch rund 17 bis 18 statt 20 Ticks je Sekunde. Ein Tick dauert dann mit Oberfläche im Mittel 32 ms, am Anfang 18.
- **Kurzer Stillstand:** Baut ein Gegner eine Strecke, steht das Spiel bis zu 1,0 (Atari ST) oder 1,2 Sekunden (Amiga 500). Länger als eine Viertelsekunde dauerte es in 76 Jahren zwölfmal auf dem Atari ST und vierzehnmal auf dem Amiga, den Jahreswechsel nicht mitgezählt.

### Speicher und Spielstände

| | Atari ST | Amiga 500 |
|---|---|---|
| Spielstand 1876 speichern | Diskette 14,9 s, Festplatte 3,8 s | Festplatte 8,3 s |
| Laden, mit Menü | Diskette 18,0 s, Festplatte 13,1 s | Festplatte 18,0 s |
| Größe des Spielstands von 1915 | 56 KB | 56 KB |
| Stapel, höchstens belegt | 3,0 von 7,2 KB | 2,6 von 8,1 KB |

Der Speicherbedarf wächst im Spiel nicht, alles ist von Anfang an fest eingeteilt.

### Nicht geprüft

- **Echte Geräte,** echtes TOS und echtes Kickstart. Dafür gibt es die Checkliste.
- Der Amiga 1200 im Dauerlauf. Er besteht den Bedienungstest.
- Der Amiga 500 im Dauerlauf von Diskette. Speichern auf Diskette prüft dort nur der Bedienungstest, mit einem frühen Spielstand.
- Ein Spiel mit mehr als 47 Zügen über Jahrzehnte. Mit 64 Zügen misst nur die Probe.
- Die Karte verschieben in einem späten Spiel. Gemessen ist sie nur stehend.
- Der Amiga hat im Emulator 1,5 MB, ein Hilfsprogramm belegt den Überschuss, weil das freie AROS mehr Speicher braucht als Kickstart 1.3.
