# Phase 5b: Amiga 1200 mit 256 Farben

Stand: 26.12.2026, nach Aufgabe 8. Alle Aufgaben sind erledigt, offen ist der Test auf dem echten Amiga 1200 mit der Checkliste. Machbarkeit (Aufgabe 1): [Bericht](phase5b-machbarkeit.md).

## Aufgabe 2: spielbar mit 256 Farben

Das ganze Spiel läuft auf dem nachgestellten Amiga 1200 ohne Fast-RAM: Sprachauswahl, Karte, Bauen, alle Fenster, Züge, Ton, Speichern und Laden. Die Zeichnungen waren hier noch die einfacheren der alten Geräte.

- **Vierfache Geschwindigkeit** mit Taste `3`, wie am Desktop.
- **Zwei Programme:** `spiel` prüft das Gerät und lädt dann `spiel256`. Fehlt AGA oder der Prozessor 68020, erscheint ein Hinweis in beiden Sprachen, in der Shell wie auf der Workbench.
- **Start von der Festplatte.** Dort speichert das Spiel auch automatisch. Die eigene Diskette kam mit Aufgabe 6.

## Gemessen im Emulator

| | Bilder je Sekunde |
|---|---|
| nahe Karte verschieben, langsamster Fall (Grenze 10) | 10,5 |
| mittlere Karte verschieben, schräg | 8,3 |
| weite Karte verschieben, schräg | 6,5 |
| Karte steht, vierfach | 47 bis 49 |
| nahe Karte verschieben, vierfach | 9,2 |
| nahe Karte verschieben, mit Auslastung | 10,7 |

Die weite Karte ist langsamer als nach Aufgabe 2 (7,8), weil dort jetzt viel mehr zu zeichnen ist. Neben dem Bedienungstest sind 380 KB frei. Der Test vergleicht nach jedem Schritt das Bild Punkt für Punkt und tauscht Spielstände mit dem Desktop aus.

## Aufgabe 3: Karte wie am Desktop

Gelände, Flüsse, Städte, Betriebe, Gleise und Züge sehen in allen drei Zoomstufen fast so aus wie am Desktop. Fertige Bilder für jedes Feld bräuchten 1 bis 1,8 MB. Deshalb setzt das Spiel jedes Feld aus Bausteinen zusammen, sobald es ins Bild kommt.

Damit das schnell genug bleibt, zeichnet es Boden, Wald und Flüsse jetzt etwa doppelt so schnell wie in der ersten Fassung, bei gleichem Bild. Außerdem wartet es nach einem fertigen Bild nicht mehr untätig auf den Bildschirm, sondern bereitet schon das nächste vor. Das hilft auch dem Amiga 500 und dem Atari ST.

## Aufgabe 4: Fenster und Titelbild wie am Desktop

| | |
|---|---|
| ![Sprachauswahl](grafik/aga-sprachwahl.png) | ![Zugfenster](grafik/aga-zug.png) |
| ![Zug kaufen](grafik/aga-kauf.png) | ![Zeitung](grafik/aga-zeitung.png) |

- **Titelbild** hinter der Sprachauswahl, auf dem Amiga 1200 zum ersten Mal. 157 der 256 Farben braucht die Karte, 98 weitere gehören nur diesem Bild. Es liegt gepackt in einer eigenen Datei (`TITEL.BLD`, 29 KB). Fehlt sie, bleibt der Hintergrund einfarbig.
- **Leisten und Fenster** haben die Holzmaserung und die Farben vom Desktop.
- **Zugfenster und Lokkauf** zeigen die Landschaft vom Desktop mit Farbverlauf im Himmel, im genieteten Rahmen.
- **Das Zeitungsbild** ist gerastert wie gedruckt, in fünf Brauntönen.
- Lokbilder, Wagen und Symbole hatten schon seit Aufgabe 2 alle Farben.

Zwei Unterschiede zum Desktop bleiben: Fenster werfen keinen Schatten auf die Karte, und die Zeitung hat wie auf dem Amiga 500 ein kleines statt eines großen Bildes, weil auf 256 Zeilen kein Platz ist.

Mit der Maserung fiel das Tempo zuerst auf 9,4 Bilder je Sekunde, unter die Grenze. Jetzt ist sie vorberechnet, und Datum und Kasse erneuern sich nur noch einmal je Sekunde, solange die Karte läuft. Das gilt auch für den Amiga 500 und den Atari ST, sie schaffen jetzt mindestens 3,9 und 5,6 Bilder je Sekunde.

## Aufgabe 5: alle vier Karten

| nah | weit |
|---|---|
| ![Auslastung nah](grafik/aga-auslastung-nah.png) | ![Auslastung weit](grafik/aga-auslastung-weit.png) |

Mit `K` erscheinen Angebot, Nachfrage, Auslastung und Telegraf wie am Desktop. Neu ist die Auslastung, die anderen drei gab es schon seit Aufgabe 2.

**Die Auslastung braucht jetzt 100 statt 512 KB.** Bisher war für jedes denkbare Gleisstück der Karte Platz reserviert, 196.608 Stück. Im Szenario bis 1914 fahren alle Firmen zusammen aber nur auf rund 860. Jetzt gibt es 4096 Plätze, und Strecken, auf denen lange nichts mehr fuhr, machen neuen Platz. Das gilt auch am Desktop. Alte und neue Rechnung ergaben über ein ganzes Szenario dieselben Werte.

**Behoben, auf allen alten Geräten:**

- Bei Angebot, Nachfrage und Telegraf konnte an einer Stadt eine alte Zahl stehen bleiben, etwa 19 statt 21.
- Eine eigene Leitung über einer Kreuzung, auf der schon ein Gegner eine hat, erschien auf der Karte Telegraf erst nach dem Verschieben.

Außerdem zeichnen alle Karten leeres Land jetzt aus fertigen Kacheln und lassen sich dadurch schneller verschieben.

## Aufgabe 6: Diskette und Festplatte

`./bauen.sh alle` legt in `bau/fertig/amiga-aga/` beides ab:

- **`spiel-aga.adf`**, eine startfähige Diskette mit Icon. Sie enthält das ganze Spiel in beiden Sprachen und hat noch Platz für etwa fünf späte Spielstände. Speichern und Laden dauern rund 14 Sekunden.
- **`festplatte/`** mit dem fertigen Ordner für die Festplatte samt Icon für Ordner und Spiel. Beide Teile, der Ordner und die `.info`-Datei daneben, kommen an dieselbe Stelle. Das Spiel startet dort per Doppelklick auf `spiel`, speichert in seinen eigenen Ordner und sichert automatisch: jeden Januar und beim Beenden.

**Zu wenig Speicher wird gemeldet.** Das Spiel braucht rund 1,3 MB, eine Workbench mit vielen Zusatzprogrammen könnte dafür zu viel belegen. Bisher wäre es dann ohne ein Wort zurückgekehrt. Jetzt sieht das Startprogramm vorher nach und zeigt denselben Hinweis wie bei einer fehlenden Datei.

**Geprüft im Emulator:**

- Der Bedienungstest läuft von der Festplatte (Spiel in einem Unterordner, so gestartet wie von der Workbench) und von der Diskette. Bei der Diskette gehören eine volle und eine vertauschte Diskette dazu. Das Spiel meldet beides, der alte Spielstand bleibt, die fremde Diskette unverändert.
- Der automatische Spielstand der Festplatte lässt sich am Desktop lesen.
- Die fertige Diskette startet mit 1400 KB freiem Speicher. Mit 1200 KB erscheint der Hinweis.
- Spielstände von Atari ST und Amiga 500 laden auf dem Amiga 1200 richtig, seine auf beiden alten Geräten, alle auch am Desktop. Dazu ein Spiel von 1876 vom Atari ST.

`./bauen.sh austausch` kennt jetzt auch `aga` (Festplatte), `aga-diskette` und jeden Ordner mit Spielständen, etwa auf einer CF-Karte.

## Aufgabe 7: Handbuch

Beide Sprachen kennen jetzt die Fassung mit 256 Farben:

- **Kapitel 2:** welche der beiden Amiga-Fassungen auf welchem Gerät läuft, der fertige Ordner für die Festplatte, wie viele Spielstände auf die Diskette passen und eine Tabelle der Unterschiede mit eigener Spalte. Dazu zwei Bilder vom Amiga 1200: Zugfenster und Karte Auslastung. `altkarte_aga` zeichnet sie bei jedem Bau neu.
- **Kapitel 3 und Anhang:** Vierfaches Tempo und Auslastung gibt es nicht mehr nur am Desktop.
- **Fehlerbehebung:** die beiden Hinweise des Startprogramms, zu wenig Speicher und kein AGA.

Weiter gilt: Die Anleitung ist an keinem echten Gerät erprobt, vor allem nicht das Kopieren auf die Festplatte.

## Aufgabe 8: Abnahme

Das Szenario läuft auf dem nachgestellten Amiga 1200 ohne Fast-RAM **von 1838 bis 1914 durch**, mit dem echten Spiel samt Zeitungen, Etappen und Auswertung.

| Lauf | Start von | Ergebnis |
|---|---|---|
| Amiga 1200, 256 Farben | Festplatte | 77 Zeitungen, 3 Etappen, 100 Punkte, Platz 1 |
| Amiga 1200, 256 Farben | Diskette | ebenso |
| Amiga 500 | Festplatte | ebenso |
| Atari ST, Farbmonitor | Festplatte | ebenso |
| Atari ST, Schwarzweiß-Monitor | Diskette | ebenso |

Zu jedem Jahresbeginn hatten alle fünf dieselbe Prüfsumme wie der Desktop, am Ende `31BA2003`. Den letzten Spielstand liest der Desktop richtig. Etwa alle zehn Jahre verglich der Lauf drei Zoomstufen, alle Karten-Overlays und fünf Fenster Punkt für Punkt. Wie er funktioniert, steht im [Bericht zu Phase 5a](phase5a.md).

### Tempo über die Jahre

Nahe Karte, Bilder je Sekunde, von der Festplatte:

| Jahr | Züge aller Firmen | steht: einfach / doppelt / vierfach | schräg verschieben, einfach | Rechenzeit je Tick |
|---|---|---|---|---|
| 1844 | 30 | 31,4 / 23,0 / 22,6 | 8,5 | 7,1 ms |
| 1864 | 37 | 23,7 / 21,4 / 16,1 | 8,1 | 10,3 ms |
| 1884 | 37 | 22,5 / 20,8 / 15,9 | 8,1 | 11,4 ms |
| 1914 | 37 | 24,2 / 21,0 / 14,4 | 7,6 | 11,9 ms |

- **Vierfache Geschwindigkeit** erreicht 37 bis 39 der 40 Ticks je Sekunde und fällt bei stehender Karte nie unter 11 Bilder.
- **Kurzer Stillstand:** Baut ein Gegner eine Strecke, steht das Spiel bis zu 0,4 Sekunden. Länger als eine Viertelsekunde dauerte es in 76 Jahren dreizehnmal, den Jahreswechsel nicht mitgezählt.

**Beim schrägen Verschieben im laufenden, vollen Spiel werden die festgelegten 10 Bilder je Sekunde nicht erreicht.** Der Bedienungstest hält sie ein, er misst aber am Anfang des Spiels. Einzeln nachgemessen mit den Spielständen von 1876 und 1915:

| Nahe Karte, spätes Spiel | Bilder je Sekunde |
|---|---|
| schräg, Pause | 11,0 bis 11,4 |
| waagerecht, einfach | 11,0 bis 11,1 |
| schräg, einfach | 7,8 |

Von rund 128 ms je Bild gehen dort etwa 65 ms an neue Felder am Rand, 30 ms an das Kopieren der Karte, 18 ms an Spielregeln und Eingaben und 9 ms an die Züge.

### Speicher und Spielstände

| | Diskette | Festplatte |
|---|---|---|
| Spielstand 1876 speichern | 15,4 s | 2,2 s |
| Laden, mit Menü | 13,3 s | 5,8 s |

Vom Stapel waren höchstens 2,7 von 8,1 KB belegt. Der Speicherbedarf wächst im Spiel nicht.

### Nicht geprüft

- **Ein echter Amiga 1200,** echtes Kickstart und eine echte Workbench. Dafür gibt es die Checkliste.
- Mittlere und weite Karte verschieben im späten Spiel.
- Der Dauerlauf startet das Spiel direkt. Den Weg über das Startprogramm `spiel` prüft nur der Bedienungstest.

## Behoben: Hänger beim Diskettenzugriff

Auf dem Amiga 500 blieb das Spiel im Test beim Speichern stehen, wenn eine fremde Diskette im Laufwerk lag. Vor jedem Zugriff wartete es auf ein Signal des Grafikchips, das der eigene Interrupt des Spiels sofort wieder löschte. Ob es trotzdem weiterging, hing von der Lage des Programms im Speicher ab. Der Fehler steckte seit Phase 5a im Spiel und hätte jeden Diskettenzugriff treffen können. Jetzt liest das Spiel den Bildanfang am Elektronenstrahl ab.

## Eingegrenzt: Hänger der Probe mit 32 Farben auf dem Amiga 1200

Betroffen ist die Messung `./bauen.sh probe` mit der Fassung für 32 Farben auf einem Amiga 1200. Sie blieb im Emulator vor dem Speichern stehen, auf einer frischen Diskette neunmal von neun. Bedienungstest und Dauerlauf hatten den Hänger nie.

**Was passiert:** Der Emulator benutzt statt eines echten Kickstarts das freie Betriebssystem AROS. Dort verschwindet der Task `console.device` aus der Liste der bereiten Tasks. Meldet sich danach die Diskette wieder an, wartet das Betriebssystem ewig auf ihn und das Programm mit.

**Was gemessen ist:** Nach dem Aufwecken des Betriebssystems war die Liste in einem Lauf noch heil. Kaputt ging sie, während das Betriebssystem eine Datei schrieb.

**Vermutliche Ursache:** Ältere Quelltexte von AROS sortieren diese Liste beim Wechsel zwischen Tasks um, ohne Interrupts zu sperren. Kommt genau dann einer, kann ein Task verloren gehen. Der gefundene Zustand passt dazu.

**Was offen bleibt:** Ein kleines Testprogramm mit demselben Umschaltcode löste den Fehler nicht aus, auch nicht mit Ab- und Anmelden der Diskette. Dass die Probe ihn begünstigt, ist also nicht ausgeschlossen. Mit echtem Kickstart ist nichts geprüft. Bleibt das Spiel auf einem echten Gerät beim Speichern stehen, ist das deshalb eine wichtige Meldung.

Am Spiel wurde nichts geändert. Bleibt die Probe ohne Ergebnis stehen, meldet `bauen.sh` das und versucht es einmal neu. Ein schlechtes Ergebnis wiederholt es nicht.

## Offen

- **Auf einem echten Amiga 1200 ist nichts geprüft**, ebenso wenig mit echtem Kickstart oder einer echten Workbench. Das betrifft vor allem die Icons, den Doppelklick und den freien Speicher.
- Schräges Verschieben im späten Spiel liegt unter 10 Bildern je Sekunde, siehe Aufgabe 8.
- Selten meldete der Test Fehler, die beim nächsten Lauf ohne Änderung verschwanden. Vermutlich hatte die Maus des Macs das Emulatorfenster gestreift, belegt ist das nicht. Seit Aufgabe 3 beachtet der Test sie nicht mehr.
