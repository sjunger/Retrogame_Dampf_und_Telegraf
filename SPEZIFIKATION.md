# Spezifikation: Eisenbahn-Wirtschaftssimulation

Stand: 26.12.2026, Version 0.17

Name: **Dampf & Telegraf** (englisch: **Steam & Telegraph**), Beiname dieser Ausgabe: **Rhein und Ruhr** (**Rhine and Ruhr**).
Der Name steht im Code nur an einer Stelle (`daten/projekt.txt`). Vor der Veröffentlichung werden die Markenregister von DPMA und EUIPO geprüft.

Werte mit dem Zusatz *(Startwert)* sind Annahmen, die in Phase 1 bis 3 gemessen und angepasst werden.

## 1. Ziel

Eine Wirtschaftssimulation im Geist der Eisenbahnspiele um 1990: Strecken bauen, Züge einsetzen, Waren transportieren, an der Börse bestehen. Die Bedienung ist zeitgemäß, die Anmutung bleibt klassisch.

Eigener Name, eigener Code, eigene Grafik, eigene Texte. Aus bestehenden Spielen wird nichts übernommen.

## 2. Festgelegte Entscheidungen

| Thema | Entscheidung |
|---|---|
| Erstes Szenario | Rhein und Ruhr ab 1838 |
| Besondere Mechanik | Telegraf: Nachrichten und Preise brauchen Zeit |
| Späterer Ausbau | Eigene Ausgabe mit mehreren Kontinenten, 1830 bis in die Zukunft |
| Plattformen | macOS, Windows, Linux AMD64, Linux ARM64, Amiga (OCS und AGA), Atari ST |
| Sprachen | Deutsch und Englisch, im Spiel umschaltbar |
| Handbuch | PDF, je eine Ausgabe auf Deutsch und Englisch |
| Lizenz | GPL-3.0-or-later und CC BY-SA 4.0 (siehe Abschnitt 11) |
| Erste Veröffentlichung | Version 0.9 als Testversion auf GitHub, 1.0 nach Tests auf echten Geräten |

## 3. Umfang von Version 1.0

**Enthalten**

- Szenario „Rhein und Ruhr 1838 bis 1914“
- Freies Spiel auf derselben Karte
- Bis zu drei Computergegner (frei erfundene Unternehmer)
- Anleihen, Aktien, Übernahmen, Konjunktur
- Telegraf
- Speichern und Laden, Autosave
- Geräusche und eine kurze Titelmelodie, keine Musik während des Spiels
- Deutsch und Englisch, PDF-Handbuch

**Nicht enthalten**

- Mehrspielermodus
- 3D-Grafik
- Karteneditor
- Zweigleisiger Ausbau
- Weitere Karten und die Zeit nach 1914 (Strukturwandel folgt als eigenes Szenario)

## 4. Spielwelt

- Karte: 256 × 192 Felder, 1 Feld entspricht etwa 1 km
- Je Feld 3 Byte: Gelände und Höhe, Gleise (8 Richtungen), Besitzer und Bebauung
- Gelände: Ebene, Wald, Hügel, Berg, Fluss, Stadt
- Höchstens 40 Städte, 64 Züge, 96 Bahnhöfe *(Startwerte)*
- Städte wachsen durch gute Versorgung und schrumpfen langsam ohne Anbindung

### Zeit

- 1 Jahr = 12 Monate zu je 30 Tagen, 1 Tag = 4 Ticks, also 1.440 Ticks pro Jahr
- Normale Geschwindigkeit: 10 Ticks pro Sekunde *(Startwert)*, ein Jahr dauert damit 144 Sekunden
- 1838 bis 1914 ergibt rund drei Stunden reine Laufzeit ohne Pausen
- Stufen: Pause, normal, schnell. Gebaut werden kann auch in der Pause.

## 5. Wirtschaft

### Waren

Post, Passagiere, Kohle, Eisenerz, Stahl, Wolle, Textilien, Getreide, Lebensmittel, Maschinen

### Produktionsketten

| Eingang | Betrieb | Ausgang |
|---|---|---|
| Kohle + Eisenerz | Hütte | Stahl |
| Wolle | Weberei | Textilien |
| Getreide | Mühle | Lebensmittel |
| Stahl | Maschinenfabrik | Maschinen |

### Preise

- Jede Stadt hat je Ware einen Preis, der von Vorrat und Bedarf abhängt.
- Der Erlös hängt ab von: Preis am Zielort, Menge, Entfernung und Laufzeit.
- Post und Passagiere verlieren schnell an Wert, Kohle und Erz kaum.

### Finanzen

- Währung: Taler, durchgehend, ohne Währungsumstellung
- Beträge als 32-Bit-Ganzzahl
- Konjunktur in fünf Stufen: Krise, Flaute, normal, Aufschwung, Hochkonjunktur. Zu Neujahr ändert sie sich höchstens um eine Stufe. Je Stufe zahlen alle Städte 10 % mehr oder weniger *(Startwert)*.
- Anleihen zu je 25.000 Talern, höchstens 20 Stück und höchstens die Hälfte des Firmenwerts *(Startwerte)*. Der Zins hängt von der Konjunktur bei der Ausgabe ab, 4 bis 8 % *(Startwerte)*, und bleibt dann gleich. Tilgen geht jederzeit.
- Firmenwert: Kasse, die Hälfte der Baukosten von Gleisen und Bahnhöfen, der Verkaufswert der Züge und fünf Jahresgewinne *(Startwerte)* und Aktien anderer Firmen, abzüglich der Anleihen
- Aktien der eigenen Firma und der Gegner, 100 je Firma. Ab 50 % plus einer Aktie ist eine Übernahme möglich.
  - Kurs: Firmenwert geteilt durch die Aktien, die nicht der Firma selbst gehören, jeden Monat neu. Je weniger Aktien frei sind, desto teurer ist die nächste. Spesen 5 % *(Startwert)*.
  - Höchstens 20 Aktien derselben Firma im Jahr *(Startwert)*, höchstens 50 eigene. Mit 50 eigenen ist eine Firma vor Übernahmen sicher.
  - Dividende zu Neujahr: 10 % des Betriebsgewinns *(Startwert)*, nicht auf eigene Aktien
  - Bei der Übernahme zahlt der Käufer die übrigen Aktionäre aus. Kasse, Strecken, Züge, Aktien und Anleihen gehen über.
  - Auch Gegner dürfen übernehmen, auf der Stufe „Schwer“ auch den Spieler. Dann ist das Spiel zu Ende. Bei je zehn Aktien seiner Firma in der Hand eines Gegners wird der Spieler gewarnt.
  - Kurse kennen alle Firmen sofort, sie gehören nicht zum Kenntnisstand.
- Jahresabschluss als Zeitungsseite
- Schulden sind erlaubt und kosten Zinsen. Ist die Kasse bei zwei Jahresabschlüssen in Folge im Minus, ist die Firma pleite. Nach dem ersten warnt die Zeitung.
- Gewinn und Verlust pro Zug und pro Strecke jederzeit einsehbar

### Ziel des Szenarios

„Rhein und Ruhr 1838 bis 1914“ hat drei Etappen, die etwa 1850, 1880 und 1914 enden *(Startwerte)*.

- Jede Etappe stellt Aufgaben, zum Beispiel „Köln und Dortmund verbinden“.
- Eine verpasste Etappe kostet Punkte, beendet das Spiel aber nicht.
- Nach der letzten Etappe erscheint die Auswertung.

### Ziel des freien Spiels

Gespielt wird auf derselben Karte wie im Szenario.

Am 1. Januar 1880 *(Startwert)* die wertvollste Firma besitzen. Danach darf man weiterspielen.

- Eine Rangliste vergleicht jederzeit alle Firmen: Firmenwert vom letzten 1. Januar, Gewinn, Züge und den Verlauf der Werte seit Spielbeginn. Diese Zahlen kennen alle Firmen, sie gehören nicht zum Kenntnisstand.
- Gleicher Wert bedeutet gleicher Platz. Firmen, die pleite sind oder übernommen wurden, haben keinen.
- Am Zieltag erscheint die Auswertung. Ihr Ergebnis bleibt im Spielstand, auch wenn man weiterspielt.

### Mehrere Firmen

- Fremde Gleise darf man gerade kreuzen, aber nicht befahren.
  - Nur auf freier Strecke: nicht an Weichen, Gleisenden, Bahnhöfen und Ausweichstellen. Davor und dahinter liegt ein eigenes oder freies Feld.
  - Auf der Kreuzung entsteht weder Weiche noch Halteplatz, höchstens zwei Firmen teilen sich ein Feld. Es fährt immer nur ein Zug darüber.
  - Für Telegrafenleitungen gilt dasselbe.
  - Höchstens 128 Kreuzungen auf der Karte (Speicher).
- Mehrere Firmen dürfen dieselbe Stadt bedienen und teilen sich das Angebot.
- Jeder Gegner hat höchstens 12 Züge, auf leichteren Stufen weniger *(Startwerte)*. Der Rest der 64 gehört dem Spieler: 28 bei drei schweren Gegnern, alle 64 ohne Gegner.
- Geht ein Gegner pleite, verschwinden seine Züge. Gleise und Bahnhöfe werden frei und lassen sich günstig übernehmen.
  - Verkauft wird das ganze Netz auf einmal, für 25 % der Baukosten *(Startwert)*, Gleis wie in der Ebene gerechnet. Kreuzungen beider Netze werden zu Weichen.
  - Die Firma wird nicht neu gegründet.
- Gegner beginnen am selben Tag wie der Spieler mit demselben Startkapital. Sie planen nacheinander, je Tick höchstens ein kleiner Schritt.
- Ihre Anzahl (0 bis 3) wählt man im Startmenü. Drei Charaktere *(Startwerte in `daten/spiel/gegner.txt`)*: der erste setzt auf Post und Passagiere, der zweite auf Fracht, der dritte baut schnell und mit geliehenem Geld.
- Drei Stufen, im Startmenü wählbar, voreingestellt ist „Leicht“ *(Startwerte in `daten/spiel/werte.txt`)*. Startkapital, Preise und Regeln sind auf jeder Stufe gleich. Es ändert sich nur, wie die Gegner spielen:

  | Stufe | Erste Planung | Pause zwischen zwei Planungen | Züge je Gegner | Aktien |
  |---|---|---|---|---|
  | Leicht | nach 2 Jahren | 1 Jahr | 4 | kaufen nur eigene |
  | Mittel | nach 1 Jahr | ein halbes Jahr | 6 | auch die anderer Gegner |
  | Schwer | sofort | 20 Tage | 12 | auch die des Spielers |

## 6. Telegraf

Der Kern der Mechanik: **Es gibt einen echten Zustand der Welt und einen Kenntnisstand der Firma.**

1. Für jede Stadt speichert das Spiel je Firma die zuletzt bekannten Preise und deren Alter.
2. Ohne Telegraf aktualisiert sich der Kenntnisstand, wenn
   - ein eigener Zug aus dieser Stadt am nächsten Bahnhof ankommt, oder
   - die Postkutsche eintrifft: 1 Tag je Feld Entfernung zum nächsten eigenen Bahnhof *(Startwert)*.

   Gemeint ist jeweils ein Bahnhof in einer anderen Stadt. Der Bahnhof der Stadt selbst zählt nur, wenn die Firma keinen anderen hat. Sonst wären Preise in jeder angeschlossenen Stadt ohne Telegraf aktuell. Aus jeder Stadt ist immer eine Kutsche unterwegs, sie bringt die Preise vom Tag ihrer Abfahrt.
3. Mit durchgehender Telegrafenleitung ist der Kenntnisstand sofort aktuell. Die Leitung muss das Einzugsgebiet der Stadt mit einem eigenen Bahnhof in einer anderen Stadt verbinden.
4. Leitungen lassen sich entlang eigener Gleise günstig bauen, querfeldein teurer.
5. Der Telegraf verbessert auch den Betrieb: Auf Strecken mit Leitung dürfen Züge derselben Firma in gleicher Richtung dichter folgen, mit mindestens 6 Feldern Abstand *(Startwert)*. Gegenverkehr wartet weiterhin.
6. Computergegner unterliegen denselben Regeln und dürfen nicht auf den echten Zustand zugreifen.

**Was veraltet:** nur die Preise. Angebot und Bedarf sind immer sofort sichtbar.

**Anzeige:** Veraltete Preise erscheinen blasser und mit Altersangabe, zum Beispiel „vor 12 Tagen“.

**Verfügbarkeit:** ab 1847 *(Startwert, Belege in `docs/telegraf.md`)*. Vorher muss man mit Unsicherheit planen.

## 7. Züge und Betrieb

- Ein Zug hat eine Lok, bis zu 8 Wagen und einen Fahrplan mit bis zu 6 Halten *(Startwerte)*
- Position in 1/256 Feld
- Das Zugtempo ist vom Kalender getrennt: Je km/h legt ein Zug 4/256 Feld pro Tick zurück *(Startwert)*, siehe unten
- Steigungen bremsen, abhängig von Zugkraft und Last
- Eingleisige Strecken mit Ausweichstellen
  - Eine Ausweichstelle ist ein zweites Gleis neben der Strecke, mit einer Weiche und einem Signal an jedem Ende. Beide Gleise sind mindestens 4 Felder lang *(Startwert)*, das längere höchstens doppelt so lang wie das kürzere. Ein Ende darf auch ein Bahnhof sein.
  - Ein Signal ohne zweites Gleis lässt sich nicht bauen. Solange Signale stehen, lässt sich keines der beiden Gleise abreißen.
  - Ein Zug nimmt den kürzesten Weg und in einer Ausweichstelle immer das in Fahrtrichtung rechte Gleis. Ist es besetzt, wartet er am Signal davor. Dort dürfen beliebig viele Züge warten, damit sich nichts festfährt.
  - Er fährt in die Strecke dahinter erst, wenn der letzte Wagen des anderen Zuges vorbei ist, und nur so weit, wie er ganz Platz hat: 4 Felder für 4 Wagen, 5 für 6, 6 für 8. Er sieht alle zwei Tage nach, beim sechsten Mal fährt er trotzdem *(Startwert)*, damit sich zu lange Züge nicht gegenseitig aussperren.
  - In Spielständen von früher bleiben Signale auf einfachem Gleis gültig.
- Durchgehend zweigleisige Strecken mit Richtungsbetrieb erst nach Version 1.0
- Loks altern, der Unterhalt steigt
- Neue Loks erscheinen als Ereignis. Bauarten und Jahreszahlen werden vor der Übernahme anhand von Quellen geprüft.

### Zugtempo

Ein Tick entspricht 6 Stunden, ein Feld etwa 1 km. Maßstabsgetreu käme ein Zug mit 30 km/h in einem Tick 180 Felder weit. Züge fahren deshalb sichtbar langsamer, als es der Kalender verlangt. Eine Fahrt dauert im Spiel Tage bis Wochen. Mit dem Startwert, auf ebener Strecke und bei normaler Geschwindigkeit:

| Tempo der Lok | Felder pro Tag | 40 Felder im Spiel | 40 Felder am Bildschirm |
|---|---|---|---|
| 30 km/h | 1,9 | 21 Tage | 9 Sekunden |
| 60 km/h | 3,8 | 11 Tage | 4 Sekunden |
| 100 km/h | 6,3 | 6 Tage | 3 Sekunden |

Angezeigt wird immer das Tempo der Lok in km/h. Laufzeiten für den Erlös zählen in Spieltagen.

## 8. Bedienung

- Vollständig mit der Maus spielbar, zusätzlich Tastenkürzel
- Möglichst wenige Ebenen: Karte, darüber höchstens ein Fenster
- Gleisbau per Ziehen mit Kostenvorschau
- Rückgängig für den letzten Bauauftrag, solange die Zeit nicht weitergelaufen ist
- Karten-Overlays: Angebot, Nachfrage, Auslastung, Telegrafennetz
- Drei Zoomstufen: 16, 8 und 4 Pixel pro Feld

| | Desktop | Amiga AGA | Amiga OCS | Atari ST |
|---|---|---|---|---|
| Auflösung | 640 × 360, ganzzahlig skaliert | 320 × 256 (PAL) | 320 × 256 (PAL) | 320 × 200 |
| Farben | 256, feste Palette | 256, dieselbe Palette | 32 aus 4.096 | 16 aus 512 |
| Rückgängig | ja | ja | ja | ja |
| Overlays | alle | alle | 2 | 2 |
| Autosave | ja | nur mit Festplatte | nur mit Festplatte | nur mit Festplatte |

Desktop und AGA teilen sich dieselbe Grafik mit 256 Farben. Für OCS und Atari ST wird sie auf 32 und 16 Farben umgesetzt und von Hand nachgearbeitet. Es entstehen also drei Grafiksätze, nicht vier.

Alle Fenster werden zuerst für 320 × 200 entworfen.

## 9. Technik

### Aufbau

```
kern/        Spielregeln, reines C99, keine Systemaufrufe
oberflaeche/ Fenster, Karte, Eingabe -> Befehle (gemeinsam für alle)
plattform/
  sdl/       macOS, Windows, Linux (SDL3)
  amiga/     Amiga-Hardware, gemeinsamer Teil
    ocs/     Anzeige mit 5 Bitplanes
    aga/     Anzeige mit 8 Bitplanes
  atari/     Atari-ST-Hardware
daten/       Städte, Waren, Loks, Karten, Texte (Textdateien)
werkzeuge/   Umwandlung der Daten und Grafiken, Prüfprogramme
handbuch/    Quellen des PDF-Handbuchs (de, en)
tests/       Tests und Referenz-Prüfsummen
```

### Regeln für den Kern

- Nur Ganzzahlen, keine Gleitkommazahlen
- Feste Typen (`int32_t`, `uint16_t` usw.), da `int` je nach Compiler 16 oder 32 Bit hat
- Kein `malloc`: ein fester Speicherblock, beim Start übergeben
- Eingaben nur als Befehle mit Tick-Nummer
- Ein eigener Zufallsgenerator mit gespeichertem Startwert
- Feste Reihenfolge bei allen Schleifen

### Gleichheit auf allen Plattformen

- Gleicher Startwert und gleiche Befehle ergeben auf jeder Plattform denselben Zustand.
- Geprüft wird per CRC32 über alle Felder in festgelegter Reihenfolge und Byte-Folge (Big Endian).
- Nie ganze Strukturen am Stück prüfen oder speichern: Füllbytes und Byte-Folge unterscheiden sich.
- Spielstände sind dadurch zwischen allen Plattformen austauschbar.

### Speicherbudget Amiga und Atari ST

| Bereich | Amiga AGA (2 MB) | Amiga OCS (1 MB) | Atari ST (1 MB) |
|---|---|---|---|
| Karte | 144 KB | 144 KB | 144 KB |
| Städte, Züge, Firmen, Kenntnisstand, Streckennetz | 80 KB | 80 KB | 80 KB |
| Programm | 200 KB | 200 KB | 200 KB |
| Grafik | 240 KB | 120 KB | 100 KB |
| Bildschirm (doppelt gepuffert) | 160 KB | 100 KB | 64 KB |
| Ton | 100 KB | 60 KB | 20 KB |
| Texte und Schrift (eine Sprache) | 40 KB | 40 KB | 40 KB |
| **Summe** | **964 KB** | **744 KB** | **648 KB** |

Der Rest bleibt für Betriebssystem und Reserve. Bei der OCS-Version müssen Grafik, Bildschirm und Ton (zusammen 280 KB) in das Chip-RAM passen (512 KB beim Amiga 500).

### Zielgeräte

| | Mindestausstattung | Testumgebung |
|---|---|---|
| Amiga OCS | 68000, OCS, Kickstart 1.3, 1 MB | FS-UAE als A500, NanoMig auf dem Tang Nano 20K |
| Amiga AGA | 68EC020, AGA, Kickstart 3.0, 2 MB Chip-RAM, kein Fast-RAM | FS-UAE als A1200, danach der vorhandene Amiga 1200 |
| Atari ST | 68000, ST-Modus, 1 MB | Hatari, danach MiSTeryNano auf dem Tang Nano 20K |
| Desktop | 64 Bit, Fenster ab 640 × 360 | MacBook, Windows, Ubuntu |

**Vorhandene Geräte und was sie prüfen**

| Gerät | Prüft | Prüft nicht |
|---|---|---|
| Amiga 1200 (68EC020, 14 MHz, AGA, 2 MB Chip-RAM, kein Fast-RAM) | AGA-Version vollständig, dazu die OCS-Version auf neuerer Hardware | Tempo, 1-MB-Grenze und Kickstart 1.3 des Amiga 500 |
| Tang Nano 20K mit MiSTeryNano (68000, 8 MHz, 4 MB) | Tempo und Verhalten auf dem Atari ST | 1-MB-Grenze |
| Tang Nano 20K mit NanoMig (OCS/ECS) | Verhalten des Amiga 500 mit Kickstart 1.3 | AGA |

- Es gibt **zwei** Amiga-Versionen, OCS und AGA. Spielregeln, Oberfläche und Spielstände sind gleich, nur Anzeige und Grafikdaten unterscheiden sich.
- Die OCS-Version muss auch auf dem Amiga 1200 laufen.
- Startet jemand die AGA-Version ohne AGA-Chipsatz, erscheint ein verständlicher Hinweis statt eines Absturzes.
- **Reihenfolge:** erst OCS, dann AGA. OCS bestimmt die Grenzen. Gerät der Zeitplan ins Rutschen, erscheint die AGA-Version als Update nach 1.0.
- Der 68EC020 im Amiga 1200 verzeiht Zugriffe auf ungerade Adressen, der 68000 stürzt dabei ab. Ein erfolgreicher Test auf dem Amiga 1200 ersetzt deshalb nie den Test mit 68000.
- Die 1-MB-Grenze wird in FS-UAE und Hatari geprüft.
- Vor Version 1.0 sollte das Spiel einmal auf einem echten Amiga 500 und einem echten Atari ST laufen, etwa durch Tester aus der Szene.
- Auslieferung für die Geräte: `.adf` für den Amiga, `.st` für den Atari ST.

## 10. Sprachen

- Kein sichtbarer Text im Programmcode, nur Textnummern wie `TXT_BAHNHOF_BAUEN`
- Quellen: `daten/texte/de.txt` und `daten/texte/en.txt` in UTF-8
- Der Build bricht ab, wenn ein Text in einer Sprache fehlt oder nicht in sein Feld passt
- Eigene Pixelschrift mit ä, ö, ü, ß und einer eigenen Zeichentabelle. So sind Amiga und Atari ST von ihren unterschiedlichen Zeichensätzen unabhängig.
- Zahlen: `1.000` auf Deutsch, `1,000` auf Englisch
- Einzahl und Mehrzahl als getrennte Texte
- Desktop: Systemsprache beim ersten Start, danach umschaltbar
- Amiga und Atari ST: Auswahl beim Start, nur die gewählte Sprache wird geladen

## 11. Lizenz

| Teil | Lizenz | Grund |
|---|---|---|
| Programm | GPL-3.0-or-later | Abgeleitete Versionen bleiben offen |
| Grafik, Ton, Texte, Handbuch | CC BY-SA 4.0 | Passend für Inhalte, gleiche Idee |

Wortlaut in `LICENSE` und `lizenzen/`, Zuordnung der Ordner in `README.md`.

Festgelegt vor der ersten Veröffentlichung, denn mit fremden Beiträgen wird ein Wechsel aufwendig.

Für jede Bibliothek, Grafik und Schrift werden Herkunft und Lizenz in `DRITTANBIETER.md` festgehalten.

## 12. Handbuch

- PDF im Format A5, je eine Ausgabe auf Deutsch und Englisch
- Gestaltung angelehnt an gedruckte Spielehandbücher um 1990, mit Bildschirmfotos und Zeichnungen
- Quellen in Typst, das PDF entsteht automatisch beim Build
- Werte wie Preise und Lokdaten kommen aus `daten/`, damit Handbuch und Spiel nicht auseinanderlaufen

**Gliederung**

1. Willkommen
2. Installation auf allen Plattformen
3. Die erste Strecke: geführter Einstieg von Düsseldorf aus
4. Strecken und Bahnhöfe
5. Züge und Fahrpläne
6. Waren und Preise
7. Der Telegraf
8. Bank und Börse
9. Die Konkurrenz
10. Strategie
11. Geschichte: Eisenbahn an Rhein und Ruhr
12. Anhang: Lokomotiven, Tastenkürzel, Fehlerbehebung, Lizenz und Mitwirkende

Das Handbuch wächst ab Phase 2 mit. Historische Angaben werden mit Quellen belegt.

## 13. Phasen

| Phase | Inhalt | Abnahme |
|---|---|---|
| 0 Machbarkeit | Karte, Mauszeiger, Umlaute, zwei Sprachen, Prüfsumme | siehe Abschnitt 14 |
| 1 Spielkern | Karte, Städte, Waren, Züge, Geld ohne Grafik | 50 Spieljahre mit gleicher Prüfsumme auf allen Plattformen |
| 2 Prototyp | Gleise, Bahnhöfe, Züge am Desktop, Handbuch-Gerüst | Eine Stunde Spielen macht Spaß |
| 3 Wirtschaft | Börse, Konjunktur, Gegner, Telegraf | Mindestens drei Strategien führen zum Ziel |
| 4 Inhalt | Grafik, Ton, Loks, Szenario | Szenario durchspielbar, beide Sprachen vollständig |
| 5a Amiga OCS und Atari ST | Bedienung, Grafik, Disketten | Läuft auf NanoMig, Amiga 1200 und MiSTeryNano |
| 5b Amiga AGA | Anzeige mit 256 Farben, Grafik vom Desktop | Läuft auf dem Amiga 1200 ohne Fast-RAM |
| 6 Veröffentlichung | Pakete, Handbuch-PDF, Projektseite | Sieben Pakete und zwei PDFs |

## 14. Abnahme Phase 0

- [ ] Ein Befehl baut die jeweilige Version, die Einrichtung ist im `README.md` beschrieben
- [ ] macOS, Windows, Linux AMD64 und Linux ARM64 zeigen eine verschiebbare Testkarte
- [ ] Amiga 500 (Emulator, 1 MB): dieselbe Karte, Verschieben mit mindestens 25 Bildern pro Sekunde
- [ ] Dieselbe Amiga-Datei läuft im Emulator auch als Amiga 1200
- [ ] Kurztest AGA: dieselbe Karte mit 256 Farben im Emulator als Amiga 1200, Bildrate gemessen (Ziel: 25 Bilder pro Sekunde)
- [ ] Atari ST (Emulator, 1 MB): dieselbe Karte, Verschieben mit mindestens 10 Bildern pro Sekunde
- [ ] Mauszeiger auf allen Plattformen
- [ ] Text mit Umlauten, umschaltbar zwischen Deutsch und Englisch
- [ ] Testsimulation über 10.000 Ticks ergibt überall dieselbe Prüfsumme
- [ ] `.adf` und `.st` entstehen automatisch beim Build
- [ ] Speicherverbrauch auf Amiga und Atari ST gemessen und mit Abschnitt 9 verglichen

**Entscheidung danach:** Werden die Werte auf dem Atari ST nicht erreicht, wird zuerst der Kartenausschnitt verkleinert, dann feldweise statt pixelweise verschoben. Erst wenn beides nicht reicht, wird die Atari-Version zurückgestellt.

## 15. Offene Punkte

1. Übertragungsweg zum Amiga 1200 (Diskette, CF-Karte über PCMCIA oder Gotek)
2. Legale Quelle für Kickstart 1.3, da der Amiga 1200 eine neuere Version hat
