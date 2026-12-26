# Bauen, prüfen und ändern

Für alle, die das Spiel selbst bauen oder weiterentwickeln. Was das Spiel ist, steht in der [README](../README.md), wie es sich verhalten soll, in der [Spezifikation](../SPEZIFIKATION.md). Alle Befehle laufen im Projektordner.

## Desktop-Version bauen

### Einmalig einrichten

Benötigt werden CMake ab 3.25, ein C-Compiler und SDL3 ab 3.4.

**macOS** (geprüft):

```bash
xcode-select --install
```

```bash
brew install cmake sdl3
```

**Linux** (geprüft in Ubuntu 24.04): Benötigt werden `gcc`, `make` und `cmake`. SDL3 ab 3.4 gibt es dort nicht als Paket, es entsteht aus dem Quelltext. Welche Pakete dafür nötig sind und wie es gebaut wird, steht in `werkzeuge/docker/linux.Dockerfile`. Danach gelten dieselben Befehle wie unten.

**Windows:** Die Windows-Version entsteht auf dem Mac, siehe [Alle Versionen auf einmal](#alle-versionen-auf-einmal). Direkt auf einem Windows-Rechner ist der Build noch nicht geprüft.

### Bauen und testen

Im Projektordner:

```bash
cmake --workflow --preset desktop
```

Der Befehl baut alles und führt die Tests aus. Am Ende muss `100% tests passed` stehen.

### Starten

```bash
./bau/desktop/eb_spiel
```

Es erscheint das Startmenü. „Neues Spiel“ zeigt eine Karte mit Städten, noch ohne Gleise. Es beginnt am 1. Januar 1838 in Pause mit dem Startkapital aus `daten/spiel/werte.txt`. Wie viele Computergegner gleichzeitig beginnen, stellt der Knopf daneben ein, siehe „Die Gegner“. „Weiterspielen“ lädt den neuesten Spielstand.

Züge fahren sehen, auf einem vorbereiteten Netz mit zwei Millionen Talern Startkapital. Eine zweite Firma mit violettem Gleis kreuzt dort dein Netz. Sie baut nichts selbst, der Computergegner spielt nur im normalen Spiel mit:

```bash
./bau/desktop/eb_spiel --vorfuehrung
```

| Eingabe | Wirkung |
|---|---|
| Leertaste oder Knopf mit zwei Strichen | Pause, noch einmal: weiter |
| `1`, `2`, `3` oder die Knöpfe mit Dreiecken | Tempo einfach, doppelt, vierfach |
| Mausrad, `+` und `-` oder die Knöpfe | Zoom in drei Stufen |
| Linke Maustaste halten und ziehen, Pfeiltasten | Karte verschieben |
| `L` oder Knopf oben rechts | Sprache wechseln |
| `M` | Ton aus und wieder an. Die Lautstärke stellt das Menü ein |
| Pfeiltasten, Umschalttaste und ziehen oder rechte Maustaste und ziehen | Karte verschieben, auch mit Werkzeug |
| `S` | Speichern |
| `J` oder Klick auf die Kasse | Letzter Jahresabschluss, ab dem zweiten Jahr |
| `F` oder der Taler am linken Rand | Bank: Konjunktur, Firmenwert, Anleihen |
| `O` oder der Reiter „Börse“ neben der Bank | Börse: Aktien und Übernahmen |
| `R` oder der Reiter „Rangliste“ | Alle Firmen im Vergleich |
| `K` oder der Knopf mit den drei Kreisen | Angebot, Nachfrage, Auslastung, Telegraf, wieder aus |
| `W` | nächste Ware bei Angebot und Nachfrage |
| `Esc`, wenn nichts anderes offen ist | Menü |
| Fenster schließen | Beenden, das Spiel wird vorher automatisch gespeichert |

Gebaut wird mit den Werkzeugen am linken Rand:

| Werkzeug | Taste | Bedienung |
|---|---|---|
| Gleis | `G` | mit gedrückter Maustaste ziehen, Loslassen baut |
| Bahnhof | `B` | auf eigenes Gleis klicken. Der Rahmen zeigt, wie weit eine Stadt entfernt sein darf |
| Ausweichstelle | `A` | zuerst mit `G` ein zweites Gleis neben die Strecke bauen, beide mindestens 4 Felder lang. Dann eine der beiden Weichen anklicken, das setzt die Signale an beiden Enden |
| Telegraf | `D` | ab 1847, ziehen wie beim Gleis. Entlang eigener Gleise billiger |
| Abriss | `X` | Klick räumt ein Feld, Ziehen reißt Gleis ab. Wo kein Gleis mehr liegt, die Telegrafenleitung |
| Rückgängig | `Z` | nimmt den letzten Bauauftrag zurück, solange die Zeit nicht weiterläuft |

Neben der Maus steht vorher der Preis oder in Rot, warum es nicht geht. `Esc` oder ein Klick mit der rechten Taste bricht ab und legt das Werkzeug weg.

Ohne Werkzeug öffnet ein kurzer Klick auf eine Stadt, ihren Namen oder einen eigenen Bahnhof ein Fenster:

- **Stadt:** Angebot, Vorrat, Bedarf im Monat und Preis je Ware. Der grüne Pfeil heißt, hier wird mehr bezahlt als üblich, der rote weniger. Rechts oben steht, wie alt die Preise sind, siehe „Nachrichten“.
- **Bahnhof:** was hier zu laden ist und welche Stadt mit eigenem Bahnhof dafür am meisten bringt. Der Erlös ist für einen vollen Wagen auf direktem Weg geschätzt. Ob ein Gleis dorthin führt, wird nicht geprüft.

`Esc`, das Kreuz oder ein Klick auf die freie Karte schließt das Fenster.

### Speichern und Laden

Es gibt acht Plätze zum Speichern von Hand. Ein belegter Platz wird erst beim zweiten Klick überschrieben. Dazu kommen drei automatische Plätze: Jedes Spiel sichert sich zu Beginn jedes Vierteljahrs, beim Beenden und bevor ein anderes Spiel geladen oder begonnen wird. Ein neues Spiel nimmt einen leeren oder den ältesten automatischen Platz. Mit `--vorfuehrung` wird nur von Hand gespeichert.

Nach einer Pleite wird nicht mehr automatisch gespeichert. „Weiterspielen“ führt dann zum letzten Stand davor.

Die Dateien heißen `stand1.sav` bis `stand8.sav` und `auto1.sav` bis `auto3.sav`. Sie liegen auf dem Mac in `~/Library/Application Support/Dampf & Telegraf/`, unter Windows in `%APPDATA%\Dampf & Telegraf\` und unter Linux in `~/.local/share/Dampf & Telegraf/`.

**Wichtig beim Balancieren:** Spielstände passen nur zu den Spieldaten, mit denen sie entstanden sind. Nach einer Änderung in `daten/spiel/` und einem neuen Build sind alte Stände grau, „Mit anderen Spieldaten“. Macht man die Änderung rückgängig, lassen sie sich wieder laden.

### Karten

`K` blendet nacheinander vier Karten ein. Das Feld links unten zeigt die Legende, dort lassen sich Karte und Ware auch anklicken.

| Karte | Bedeutung |
|---|---|
| Angebot | Je größer der Kreis, desto mehr wartet auf Züge. Die Zahl nennt die Wagenladungen |
| Nachfrage | Je größer der Kreis, desto mehr braucht die Stadt im Monat. Die Zahl ist der Preis je Wagenladung, Grün heißt hoch, Rot niedrig. Graue Zahlen sind mindestens 30 Tage alt |
| Auslastung | Wie viel Prozent der Zeit ein Abschnitt zwischen zwei Halteplätzen durch einen Zug gesperrt ist. Wo es rot ist, warten Züge oft: Dort hilft eine Ausweichstelle in der Mitte |
| Telegraf | Blau sind die Leitungen, grün die Städte am Draht. Bei den anderen steht das Alter der Preise in Tagen |

Steht die Maus bei der Auslastung auf einem Gleis, nennt die untere Leiste den genauen Wert. Er mittelt die letzten Monate. Nach dem Laden eines Spielstands beginnt die Messung von vorn.

### Nachrichten

Angebot und Bedarf sind immer aktuell. Preise sind nur so neu wie die letzte Nachricht aus der Stadt:

- **Züge** nehmen bei der Abfahrt die Preise der Stadt mit und geben sie am nächsten Halt in einer anderen Stadt ab.
- **Die Postkutsche** fährt aus jeder Stadt zum nächsten eigenen Bahnhof in einer anderen Stadt, ein Tag je Feld (`postkutsche` in `daten/spiel/werte.txt`). Kommt sie an, fährt die nächste los. Ohne Züge sind Preise deshalb zwischen einer und zwei Fahrzeiten alt.

Der Bahnhof einer Stadt zählt für ihre eigenen Preise nur, solange es keinen anderen gibt. Ab 30 Tagen sind Preise grau: im Fenster der Stadt, auf der Karte der Nachfrage und beim besten Ziel. Bezahlt wird immer der echte Preis bei der Ankunft.

### Telegraf

Ab 1847 baut `D` Telegrafenleitungen ([Belege für das Jahr](telegraf.md)). Verbindet eine Leitung eine Stadt mit einem eigenen Bahnhof in einer anderen Stadt, sind ihre Preise immer aktuell. Liegt zwischen zwei Halteplätzen überall eine Leitung, dürfen Züge dort in gleicher Richtung hintereinander fahren.

Zum Balancieren stehen in `daten/spiel/werte.txt`: `telegraf_ab`, `leitung_gleis`, `leitung_feld` und `telegraf_abstand`. Zum schnellen Ausprobieren lässt sich `telegraf_ab` auf 1838 setzen, alte Spielstände passen dann nicht mehr.

### Jahresabschluss, Pleite und Hinweise

Am 1. Januar erscheint der Jahresabschluss als Zeitung, solange steht die Zeit. In Jahren ohne Einnahmen und Ausgaben entfällt sie.

Schulden kosten Zinsen (`schuldzins` in `daten/spiel/werte.txt`). Ist die Kasse beim Jahresabschluss im Minus, warnt die Zeitung. Ist sie es beim nächsten Abschluss immer noch, ist die Firma pleite und das Spiel zu Ende.

Links oben über der Karte erscheinen Hinweise: wenn ein Zug kein Gleis zum nächsten Halt findet oder seit 60 Tagen auf freie Strecke wartet, wenn die Kasse ins Minus rutscht und wenn es in einem Jahr ohne Zeitung eine neue Lok gibt. Dazu kommen neue Bahnhöfe der Gegner, Pleiten, Übernahmen und eine Warnung, wenn ein Gegner deine Aktien kauft. Ein Klick öffnet bei Zügen deren Fenster, bei einem Bahnhof springt die Karte dorthin. Nach zehn Sekunden verschwindet der Hinweis von selbst.

### Bank

`F` öffnet die Bank. Oben steht die Konjunktur, links der Firmenwert mit seinen Teilen, rechts die Anleihen.

- **Konjunktur:** fünf Stufen von Krise bis Hochkonjunktur, zu Neujahr höchstens eine Stufe Unterschied. Je Stufe ändern sich alle Preise um 10 Prozent und der Zins für neue Anleihen um 1 Prozent.
- **Anleihen:** je 25.000 Taler, höchstens 20 Stück und höchstens die Hälfte des Firmenwerts. Der Zins bleibt so, wie er bei der Ausgabe war. Zurückzahlen geht jederzeit.
- **Firmenwert:** Kasse, die Hälfte der Baukosten von Gleisen und Bahnhöfen, der Verkaufswert der Züge, fünf Jahresgewinne und Aktien anderer Firmen, abzüglich der Anleihen. Er entscheidet über den Sieg.

Alle Werte stehen am Ende von `daten/spiel/werte.txt`. In der Zeitung zählen Anleihen und der Handel mit Aktien nicht zum Ergebnis, denn beides ist kein Gewinn.

### Börse

`O` öffnet die Börse. Oben stehen alle Firmen mit Kurs, unten die angeklickte: wem sie gehört und was Aktien kosten.

- **Aktien:** 100 je Firma, zu Beginn alle frei. Der Kurs folgt jeden Monat dem Firmenwert. Je mehr Aktien vergeben sind, desto teurer wird die nächste, dazu kommen 5 Prozent Spesen (`spesen`).
- **Grenzen:** je Firma höchstens 20 Aktien im Jahr (`aktien_jahr`) und höchstens 50 eigene.
- **Dividende:** zu Neujahr 10 Prozent des Betriebsgewinns (`dividende`), auch von dir an deine Aktionäre.
- **Übernahme:** ab 51 Aktien. Du zahlst die übrigen Aktionäre aus und bekommst Kasse, Strecken, Züge, Aktien und Anleihen der Firma.
- **Gegner:** Auf der Stufe „Schwer“ können sie auch dich übernehmen, dann ist das Spiel zu Ende. Bei je zehn deiner Aktien warnt ein Hinweis. Mit 50 eigenen Aktien bist du sicher.

Ab wann und wie viele Aktien ein Gegner kauft, steht in den letzten drei Spalten von `daten/spiel/gegner.txt`.

### Szenario

Links neben „Neues Spiel“ steht „Szenario“, ein Klick wechselt zu „Freies Spiel“. Das Szenario läuft von 1838 bis 1914 in drei Etappen (bis 1850, 1880 und 1914) mit neun Aufgaben und zusammen 100 Punkten.

`E` öffnet die Aufgaben. Am Ende jeder Etappe erscheinen sie von selbst, 1914 folgt die Auswertung. Verpasste Aufgaben kosten nur Punkte. Ereignisse wie der Gründerkrach oder eine neue Zeche stehen in der Zeitung ([Quellen](phase4-quellen.md)).

Etappen, Aufgaben, Punkte und Ereignisse stehen in `daten/karte/szenario.txt`. Ganze Partien bis 1914 rechnet dieser Befehl durch, die Zahl ist die Anzahl der Partien je Strategie:

```bash
./bau/desktop/probespiel daten/spiel szenario 12
```

### Ziel und Rangliste

Im freien Spiel hat gewonnen, wem am 1. Januar 1880 die wertvollste Firma gehört. Das Jahr steht als `zieljahr` in `daten/spiel/werte.txt`.

`R` öffnet die Rangliste: Plätze, Firmenwert, Gewinn und Züge, darunter die Werte aller Firmen seit 1838 als Linien. Es zählt immer der Stand vom letzten 1. Januar, den Platz nennt auch die Zeitung. Am Zieltag erscheint nach der Zeitung die Auswertung, danach geht das Spiel weiter.

Zum schnellen Ausprobieren `zieljahr` zum Beispiel auf 1840 setzen und neu bauen. Spielstände gelten nur für die Werte, mit denen sie entstanden sind.

### Die Gegner

Neben „Neues Spiel“ steht die Zahl der Gegner. Jeder Klick zählt eins weiter: 1, 2, 3, ohne Gegner. Beim Programmstart ist es einer. Darunter steht ihre Stärke: Leicht, Mittel oder Schwer. Voreingestellt ist Leicht. Was sich je Stufe ändert, steht in `daten/spiel/werte.txt` unter `beginn_`, `pause_`, `zuege_` und `aktien_`:

```bash
vi daten/spiel/werte.txt
```

Nach einer Änderung neu bauen und ein neues Spiel beginnen, ältere Spielstände passen dann nicht mehr. Wie sich jemand schlägt, der nicht rechnet, zeigt dieses Programm (etwa anderthalb Minuten je Aufruf, die Zahlen sind Partien und Gegner):

```bash
./bau/desktop/probespiel daten/spiel gegen 4 1 leicht
```

| Gegner | Farbe | Charakter |
|---|---|---|
| Hagedorn | Violett | setzt auf Post und Passagiere, leiht selten |
| Osterloh | Orange | fährt gern Fracht, wächst langsam |
| Brinkmann | Türkis | baut schnell, auch mit geliehenem Geld |

Alle haben dasselbe Startkapital und dieselben Regeln wie du, je nach Stufe höchstens 4, 6 oder 12 Züge und kennen nur die Preise, die ihnen ein Zug oder die Postkutsche gebracht hat. Sie planen nacheinander, deshalb eröffnen sie ihre ersten Bahnhöfe in Abständen von einigen Monaten. Telegrafenleitungen bauen sie noch nicht.

Die Charaktere stehen in `daten/spiel/gegner.txt`, jede Spalte ist dort erklärt.

Ist ein Gegner zweimal hintereinander zu Neujahr im Minus, ist er pleite: Seine Züge verschwinden, und in der Börse (`O`) erscheint für ihn „Übernehmen“. Damit gehört dir sein ganzes Netz, für ein Viertel der Baukosten (`uebernahme`).

Wie gut sie untereinander zurechtkommen, zeigt dieses Programm, hier 40 Jahre auf der Karte von Rhein und Ruhr (Nummer 0, jede andere Nummer ergibt eine Zufallskarte). Mit `1` am Ende erscheint jedes Jahr. Eine weitere Zahl von 1 bis 3 lässt nur diesen Gegner spielen:

```bash
./bau/desktop/gegnerspiel daten/spiel 0 40
```

Am Ende jeder Zeile stehen Kurs und Aktien: frei, dann bei Gegner 1, 2 und 3. Davor nennt sie Kasse, Firmenwert, Erlöse, Züge, Anteil der Frachtwagen, Bahnhöfe, Gleise und Anleihen. „OHNE WEG“ oder „ALTE LOK“ am Zeilenende wäre ein Fehler.

### Züge

Züge, Taste `T` oder die Lok unten in der Werkzeugleiste:

1. **Kaufen:** „Zug kaufen“ in der Liste oder im Fenster eines Bahnhofs, dort eine Lok wählen.
2. **Wagen:** mit `+` und `-` zusammenstellen, dann „Umstellen“. Der Preis steht darüber. Ist die Zeile rot, ist der Zug voll beladen zu schwer und wird langsamer. Graue Waren bringen auf diesem Fahrplan nichts.
3. **Fahrplan:** auf „Fahrplan“ klicken, dann die Bahnhöfe der Reihe nach auf der Karte, zum Schluss „Fertig“. Danach die Zeit laufen lassen.

Umstellen und Verkaufen geht nur im Bahnhof. Ist der Zug unterwegs, wartet der Auftrag bis zum nächsten Halt. Ein Klick auf einen fahrenden Zug öffnet sein Fenster.

Die Liste zeigt den Gewinn je Zug, der Reiter „Strecken“ rechnet Züge mit gleichem Fahrplan zusammen. Der Unterhalt der Gleise ist nicht abgezogen. Das Kästchen vor dem Zug ist grün, wenn er fährt oder hält, grau, wenn er auf freie Strecke wartet, und rot, wenn er keinen Fahrplan oder kein Gleis zum Ziel hat.

Oben stehen Datum und Kasse. Unten steht, was unter der Maus liegt: Gelände oder Stadt mit Einwohnern und Betrieben. Auf der Karte haben Bahnhöfe ein Dach in der Farbe der Firma, an Ausweichstellen steht ein Signal. Fremde Schienen haben die Farbe ihrer Firma. Beladene Wagen zeigen ihre Fracht (Post gelb, Personenwagen hell, Kohle schwarz), leere sind braun. Je mehr Einwohner eine Stadt hat, desto mehr Häuser stehen dort. Bilder dazu: `docs/grafik.md`.

Beim Vergrößern des Fensters wächst das Bild nur in ganzen Stufen, der Rand bleibt schwarz. Beim Start gilt die Sprache des Systems. Eine andere Auswahl wird noch nicht gespeichert.

Ein Bildschirmfoto in eine Datei schreiben, hier auf Englisch mit Feld 122 / 122 in der Mitte, 8 Punkten je Feld und nach 200 Spieltagen:

```bash
./bau/desktop/eb_spiel --bild bau/spiel.bmp en 122 122 8 200
```

### Gründliche Prüfung

Baut zusätzlich mit Suche nach Speicher- und Rechenfehlern (nur Clang und GCC):

```bash
cmake --workflow --preset pruefen
```

### Prüfsummen

`pruefsumme` rechnet zehn Spieljahre ohne Bedienung, eine Zeile je Jahr mit Tick, Datum und Prüfsumme. Zur Halbzeit speichert es, löscht alles und lädt wieder, die Zeile `spielstand` zeigt Größe und Prüfsumme der Datei. Die Ausgabe muss auf jeder Plattform gleich sein. Der Vergleich mit `tests/referenz/pruefsumme.txt` läuft bei jedem Build automatisch mit.

```bash
./bau/desktop/pruefsumme
```

Weichen zwei Plattformen voneinander ab, hilft die Ausgabe je Tick. Die Angaben sind Startwert, Ticks und Schritt:

```bash
./bau/desktop/pruefsumme 1838 14400 1
```

### Speichern und Laden ausprobieren

Im Spiel geht das über das Menü. Dieses kleine Programm prüft dasselbe ohne Fenster. Es benutzt das große Testnetz mit 64 Zügen:

```bash
./bau/desktop/spielstand neu bau/probe.sav
```

Zehn Jahre weiterrechnen und wieder speichern:

```bash
./bau/desktop/spielstand weiter bau/probe.sav 10
```

Ob man zehn Jahre am Stück oder zweimal fünf Jahre rechnet, die Prüfsumme muss am Ende gleich sein. Anzeigen ohne Weiterrechnen:

```bash
./bau/desktop/spielstand zeigen bau/probe.sav
```

Ein Spielstand passt nur zu den Regeln und Spieldaten, mit denen er entstanden ist. Nach einer Änderung daran wird er mit einer Meldung abgelehnt.

### Karte ansehen

Schreibt die Karte von Rhein und Ruhr als Bild:

```bash
./bau/desktop/kartenbild bau/karte.bmp
```

Mit einer Zahl dahinter entsteht eine Zufallskarte, jede Zahl ergibt eine andere. Auf solchen Karten laufen die meisten Tests:

```bash
./bau/desktop/kartenbild bau/zufall.bmp 1838
```

### Karte ändern

| Datei | Inhalt |
|---|---|
| `daten/karte/staedte.txt` | Ort, Einwohner und Betriebe der 40 Städte |
| `daten/karte/gelaende.txt` | ein Zeichen je Feld: Ebene, Wald, Hügel, Berg, Fluss, Stadt |
| `daten/karte/hoehen.txt` | Höhe je Feld in Stufen zu 50 m |

```bash
vi daten/karte/staedte.txt
```

Danach neu bauen. Passt etwas nicht zusammen, nennt der Build Datei und Zeile. Ältere Spielstände lassen sich nach jeder Änderung an der Karte nicht mehr laden. Woher die Daten stammen, steht in [docs/phase4-quellen.md](phase4-quellen.md).

### Von vorn beginnen

Alle Build-Ergebnisse liegen in `bau/`. Der Ordner kann jederzeit gelöscht werden.

## Name und Version ändern

Beides steht nur in `daten/projekt.txt`:

```bash
vi daten/projekt.txt
```

Danach neu bauen.

## Texte und Schrift ändern

| Datei | Inhalt |
|---|---|
| `daten/texte/de.txt` | Deutsche Texte |
| `daten/texte/en.txt` | Englische Texte |
| `daten/texte/felder.txt` | Liste aller Texte mit dem Platz, den sie im Fenster haben |
| `daten/schrift/schrift.txt` | Pixelschrift, jedes `#` ist ein Punkt |

Zum Beispiel:

```bash
vi daten/texte/de.txt
```

Danach neu bauen. Der Build bricht mit Datei und Zeilennummer ab, wenn ein Text fehlt, zu breit ist, ein Zeichen nicht in der Schrift vorkommt oder ein Platzhalter wie `{1}` nicht passt. Ein neuer Text braucht einen Eintrag in allen drei Textdateien.

So sieht man Schrift und Texte als Bild:

```bash
./bau/desktop/textbild bau/texte.bmp
```

## Balancieren: Waren, Betriebe, Loks und Kosten

| Datei | Inhalt |
|---|---|
| `daten/spiel/waren.txt` | Preis, Wertverlust unterwegs, Wagenpreis, Gewicht, was Einwohner erzeugen und verbrauchen |
| `daten/spiel/betriebe.txt` | was Betriebe verbrauchen und herstellen |
| `daten/spiel/loks.txt` | Lokomotiven: Bauzeit und Tempo nach Quellen, der Rest sind Spielwerte |
| `daten/spiel/gegner.txt` | Charaktere der drei Gegner |
| `daten/spiel/werte.txt` | Startkapital, Baukosten, Unterhalt, Alterung, Zugtempo, Städtewachstum und Ähnliches |

Zum Beispiel:

```bash
vi daten/spiel/waren.txt
```

Was die Werte bedeuten, zeigt danach sofort und ohne neuen Build:

```bash
./bau/desktop/beispielspiel
```

Am Ende baut das Programm eine Beispielstrecke zwischen zwei Städten der Testkarte und zeigt die Kosten. Danach fahren dort Züge: Zu sehen sind die Fahrzeiten mit 0 bis 8 Wagen in beide Richtungen und wie viele Ankünfte ein zweiter Zug und eine Ausweichstelle im Jahr bringen. Steigung, Aufenthalt und Verkaufserlös stehen in `werte.txt`. Zum Schluss fahren zwei Züge zwanzig Jahre lang Waren: Zu sehen sind Erlöse, Unterhalt und Gewinn je Jahr, Angebot, Vorrat, Bedarf und Preise beider Städte, die gelieferten Ladungen und die Einwohner mit und ohne Bahn. Mit Kartennummer und Dateiname entsteht zusätzlich ein Bild, jede Nummer ergibt eine andere Karte:

```bash
./bau/desktop/beispielspiel daten/spiel 1838 bau/strecke.bmp
```

Ob das Spiel über viele Jahre aufgeht, zeigt `probespiel`. Es spielt sechs Spielweisen durch, jeweils 40 Jahre, das dauert etwa eine halbe Minute:

```bash
./bau/desktop/probespiel
```

| Spielweise | Was sie tut | Was herauskommen sollte |
|---|---|---|
| Nur die erste Strecke | baut einmal und schaut zu | nach wenigen Jahren bezahlt, der Gewinn sinkt mit dem Alter der Lok |
| Einsteiger | schließt jedes halbe Jahr höchstens eine Stadt an | wächst langsam, aber sicher |
| Ausbauer | baut, sobald das Geld reicht, und kauft neue Lokarten | wächst nach mageren ersten Jahren schneller |
| Verdichter | dazu immer mehr Züge auf der besten Strecke | verdient zu wenig, meist pleite |
| Waghals | gibt jeden Monat alles aus, ohne zu rechnen | pleite |

Die Spalte „warten“ zählt die Züge, die am Jahresende vor belegter Strecke stehen. Andere Karte, 20 Jahre, nur der Einsteiger (Spielweise 1, gezählt ab 0):

```bash
./bau/desktop/probespiel daten/spiel 42 20 1
```

Die sechs Spielweisen spielen ohne Gegner und schließen einfach die nächste Stadt an, ohne den Gewinn zu schätzen. Auf kargen Karten gehen sie deshalb manchmal pleite.

Ob mehrere Wege zum Ziel führen, zeigt dasselbe Programm mit `strategien`. Hier spielt ein rechnender Spieler gegen alle drei Gegner bis zum Zieljahr, einmal mit großem Netz, einmal mit Fracht, einmal an der Börse:

```bash
./bau/desktop/probespiel daten/spiel strategien
```

Bestanden hat eine Strategie, wenn sie auf mindestens drei der vier Testkarten (1838, 1, 2, 3) Platz 1 erreicht. Die Zahl hinter `strategien` stellt mehr Karten ein. Einzelne Partien schwanken stark, deshalb beim Balancieren lieber 36 Karten vergleichen, das dauert etwa 20 Sekunden:

```bash
./bau/desktop/probespiel daten/spiel strategien 36
```

Auf der Karte von Rhein und Ruhr spielt dasselbe mit `rheinruhr`. Die Karte bleibt gleich, nur der Zufall ändert sich von Partie zu Partie:

```bash
./bau/desktop/probespiel daten/spiel rheinruhr 12
```

Tippfehler werden mit Datei und Zeile gemeldet. Damit das Spiel selbst die neuen Werte benutzt, neu bauen. Eine neue Ware, ein neuer Betrieb oder eine neue Lok braucht zusätzlich einen Namen in `felder.txt`, `de.txt` und `en.txt`, siehe oben.

Die Tests rechnen mit einem eigenen, festen Datensatz in `tests/daten/`. Die Prüfsummen bleiben deshalb gleich, egal was in `daten/spiel/` steht. Bitte nur `daten/spiel/` ändern.

## Handbuch

Das Handbuch entsteht beim Build als PDF im Format A5, auf Deutsch und Englisch. Dazu wird einmalig Typst gebraucht, ohne Typst fehlen nur die PDFs:

```bash
brew install typst
```

Nach `cmake --workflow --preset desktop` ansehen:

```bash
open bau/desktop/handbuch/handbuch-de.pdf
```

```bash
open bau/desktop/handbuch/handbuch-en.pdf
```

Preise, Lokdaten und Beschriftungen liest das Handbuch aus `daten/`. Kapitel 3 „Die erste Strecke“ wird bei jedem Build Klick für Klick durchgespielt, daher stammen seine Bilder und Zahlen. Endet der Build mit „Handbuch, Kapitel 3, stimmt nicht mehr“, passt die Anleitung nicht mehr zum Spiel, etwa weil die erste Strecke nach einer Preisänderung Verlust macht. Die Meldung nennt den Schritt. Das Spiel selbst ist dann trotzdem schon gebaut.

Text ändern, je Kapitel eine Datei in `handbuch/de/` und `handbuch/en/`:

```bash
vi handbuch/de/03-erste-strecke.typ
```

Die Quellen für Kapitel 11 „Geschichte“ stehen in `handbuch/quellen.typ`.

Wie man Zahlen und Beschriftungen einsetzt, steht in [handbuch/LIESMICH.md](../handbuch/LIESMICH.md).

## Mac-Paket

```bash
./bauen.sh mac
```

Baut die App mit Symbol und eingebautem SDL3 und legt sie mit Handbuch, Anleitung und Lizenzen in ein Paket: `bau/pakete/dampf-und-telegraf-0.9-macos.dmg`. Sie ist für Macs ab macOS 12 gedacht, mit Apple-Chip oder Intel-Prozessor. Beim ersten Mal wird SDL3 aus dem Quelltext gebaut (16 MB Download). Gebraucht wird außerdem Typst für das Handbuch. Vor dem Packen laufen alle Tests, dazu ein Teil davon mit dem Intel-Programm (über Rosetta).

Die App ist nicht von Apple beglaubigt. Wie man sie zum ersten Mal öffnet, steht im Paket und im Handbuch. Vorlagen: [plattform/mac/](../plattform/mac/LIESMICH.md).

## Alle Pakete

```bash
./bauen.sh paket
```

Baut und prüft alle sieben Versionen und legt sieben Pakete, beide Handbücher und eine Liste mit Prüfsummen nach `bau/pakete/`. Das dauert etwa zehn Minuten.

```bash
./bauen.sh webseite
```

Schreibt die Projektseite nach `docs/` (`index.html`, `en.html`). Vorlagen liegen in `webseite/`.

## Pakete für Windows und Linux

```bash
./bauen.sh paket-windows
```

```bash
./bauen.sh paket-linux
```

Beide entstehen auf dem Mac und liegen danach in `bau/pakete/`: eine ZIP-Datei für Windows und je ein Archiv für Linux auf AMD64 und ARM64. Darin sind das Spiel mit Symbol, Handbuch, Anleitung und Lizenzen. Jedes Paket wird zur Probe ausgepackt und das Spiel daraus im Container getestet, ohne sichtbares Fenster. Der Test auf echten Rechnern steht in der Checkliste. Vorlagen: [plattform/windows/](../plattform/windows/LIESMICH.md) und [plattform/linux/](../plattform/linux/LIESMICH.md).

## Alle Versionen auf einmal

```bash
./bauen.sh alle
```

Baut und prüft macOS, Windows, Linux AMD64, Linux ARM64, Amiga OCS, Amiga AGA und Atari ST auf diesem Rechner. Es wird nichts hochgeladen. Am Ende muss `Alle sieben Versionen in Ordnung` stehen. Die Programme liegen dann in `bau/fertig/`.

Zusätzlich zu den Werkzeugen für Amiga und Atari ST (siehe unten) braucht man auf dem Mac den Compiler für Windows:

```bash
brew install mingw-w64
```

Beim ersten Aufruf werden rund 600 MB geladen und die Umgebungen für Linux und Windows eingerichtet. Das dauert einige Minuten. Einzeln geht es auch:

```bash
./bauen.sh windows
```

```bash
./bauen.sh linux-amd64
```

```bash
./bauen.sh linux-arm64
```

| Version | Wo geprüft | Nicht geprüft |
|---|---|---|
| macOS | auf diesem Rechner. Für andere Macs gibt es das [Mac-Paket](#mac-paket) | |
| Windows | in Wine, ohne sichtbares Fenster | echtes Windows |
| Linux AMD64, ARM64 | im Container mit Ubuntu 24.04, ohne sichtbares Fenster | Fenster, Maus und Tastatur auf einem echten Linux |

Unter Windows müssen `eb_spiel.exe` und `SDL3.dll` im selben Ordner liegen. Die Linux-Versionen brauchen Ubuntu 24.04, Debian 13 oder neuer.

### Abnahme: 50 Spieljahre

Baut und prüft alles wie oben und rechnet danach auf jeder Version 50 Spieljahre. Das dauert drei bis fünf Minuten, am Ende muss `Abnahme bestanden` stehen:

```bash
./bauen.sh abnahme
```

## Amiga und Atari ST

Prüfprogramm und Texttest laufen im Emulator, die Prüfsummen müssen dieselben sein wie am Desktop. Dazu kommt für beide das Spiel auf einer startfähigen Diskette, für den Amiga 1200 mit 256 Farben (AGA) eine eigene Diskette und ein fertiger Ordner für die Festplatte.

### Einmalig einrichten

Benötigt werden CMake, ein C-Compiler, Docker, für den Atari ST der Emulator Hatari und für den Amiga FS-UAE. Auf dem Mac:

```bash
brew install hatari fs-uae
```

Docker muss laufen. Beim ersten Aufruf werden die Compiler geladen (zusammen rund 400 MB). Kickstart- oder TOS-ROMs sind nicht nötig: `vamos` kommt ohne aus, Hatari nutzt das freie EmuTOS, FS-UAE das freie AROS. Ohne FS-UAE entfällt die Messung der Bildrate.

Unter Linux ist dieser Teil noch nicht geprüft. Liegt EmuTOS dort an einem anderen Ort, hilft die Variable `EB_EMUTOS` mit dem Pfad zur Datei.

### Bauen und prüfen

```bash
./bauen.sh amiga
```

```bash
./bauen.sh atari
```

Die Programme liegen in `bau/amiga/` und `bau/atari/`.

Beim Amiga erscheinen dabei bis zu elf Emulatorfenster, höchstens gut drei Minuten lang. Dort laufen die Kartenmessung, der Hinweis der 256-Farben-Version auf einem Amiga 500, der Start mit knappem Speicher und derselbe Bedienungstest wie auf dem Atari ST. Die Messwerte stehen in [docs/amiga.md](amiga.md) und [docs/phase5a.md](phase5a.md).

Beim Atari ST läuft alles ohne Fenster. Ein Bedienungstest spielt die erste Strecke mit Maus und Tasten und prüft das Bild Punkt für Punkt, einmal am Farbmonitor und einmal am Schwarzweiß-Monitor. Berichte liegen danach in `bau/atari/test/` und `bau/atari/test-sw/`. Ein Schritt der Simulation darf höchstens 20 ms dauern. Die Messwerte stehen in [docs/phase5a.md](phase5a.md).

### Amiga-Version ansehen

Nach `./bauen.sh amiga`:

```bash
./bauen.sh zeigen a500
```

```bash
./bauen.sh zeigen a1200
```

```bash
./bauen.sh zeigen aga
```

```bash
./bauen.sh zeigen aga-diskette
```

`a500` und `a1200` starten dieselbe Diskette `bau/amiga/spiel-ocs.adf`. Auf dem Amiga 500 dauert es etwa eine halbe Minute, bis die Sprachauswahl erscheint. Ein Klick ins Fenster übergibt die Maus an den Amiga, `F12` und `G` gibt sie wieder frei. Die Unterschiede zum Desktop stehen im [Bericht](phase5a.md). Gespielt wird auf einer Kopie in `bau/spielen/`, dort bleiben die Spielstände erhalten. `aga` startet die Version mit 256 Farben von einer Festplatte, das ist der Ordner `bau/spielen/aga/`, und `aga-diskette` dieselbe Version von ihrer Diskette `bau/amiga/spiel-aga.adf`. Danach das Fenster schließen.

### Atari-ST-Version ansehen

Nach `./bauen.sh atari`:

```bash
./bauen.sh zeigen st
```

Dasselbe am Schwarzweiß-Monitor:

```bash
./bauen.sh zeigen st-sw
```

Beide starten die Diskette `bau/atari/spiel.st`. Bis die Sprachauswahl erscheint, dauert es etwa eine halbe Minute. Die Bedienung ist fast dieselbe wie am Desktop, die Unterschiede stehen im [Bericht](phase5a.md). Gespielt wird auf einer Kopie in `bau/spielen/`, dort bleiben die Spielstände erhalten. Danach das Fenster schließen.

### Spielstände mit dem Desktop tauschen

`st`, `amiga` oder `aga-diskette` wählt die Diskette aus `bau/spielen/`, `aga` den Ordner der Festplatte. Möglich ist auch der Pfad eines anderen Abbilds oder Ordners. Vorhandene Spielstände werden nie überschrieben:

```bash
./bauen.sh austausch st zeigen
```

```bash
./bauen.sh austausch st bringen 1
```

```bash
./bauen.sh austausch st holen 1
```

### Probe mit dem ganzen Spiel

Misst Fenster, fahrende Züge und das Speichern auf Diskette, siehe die Berichte zu [Phase 5a](phase5a-machbarkeit.md) und [Phase 5b](phase5b-machbarkeit.md). Den Amiga 1200 misst sie mit 32 und mit 256 Farben. Vorher einmal `./bauen.sh desktop` ausführen. Dauert rund zehn Minuten:

```bash
./bauen.sh probe
```

### Das ganze Szenario bis 1914

Spielt mit dem echten Spiel von 1838 bis 1914: auf dem Atari ST einmal in Farbe von der Festplatte und einmal in Schwarzweiß von der Diskette, auf dem Amiga 500 von der Festplatte, alle mit 1 MB, dazu auf dem Amiga 1200 mit 256 Farben einmal von der Festplatte und einmal von der Diskette. Jedes Jahr muss die Prüfsumme dieselbe sein wie am Desktop. Für die Amigas erscheinen drei Fenster. Dauert rund zwölf Minuten:

```bash
./bauen.sh dauerlauf
```

Berichte liegen danach in `bau/dauerlauf/`, dazu drei Disketten mit einem Spielstand von 1876, wenn vorher `./bauen.sh alle` lief.

### Was die Prüfung nicht abdeckt

- `vamos` bildet nur Prozessor und Betriebssystem nach, keine Amiga-Hardware und kein echtes Tempo.
- Die Messung in FS-UAE läuft mit AROS, nicht mit dem echten Kickstart.
- `vamos` meldet Zugriffe auf ungerade Adressen nicht. Diesen Fehler findet für den gemeinsamen Code der Lauf in Hatari.

## Verzeichnisse

| Ordner | Inhalt |
|---|---|
| `kern/` | Spielregeln, reines C99, keine Systemaufrufe |
| `oberflaeche/` | Fenster, Karte, Eingabe, gemeinsam für alle Plattformen |
| `grafik/` | Grafik mit 256 Farben für Karte und Fenster am Desktop, umgerechnet auch für den Amiga 1200 |
| `ton/` | Geräusche und Titelmelodie, vom Programm selbst berechnet, siehe [docs/ton.md](ton.md) |
| `plattform/` | Anpassung an Desktop (`sdl/`), Amiga und Atari ST, gemeinsam für beide `alt/` |
| `daten/` | Name, Texte und Spieldaten als Textdateien |
| `werkzeuge/` | Umwandlung der Daten, Prüfprogramme |
| `handbuch/` | Quellen des PDF-Handbuchs (de, en) |
| `tests/` | Tests und Referenz-Prüfsummen |
| `docs/` | Berichte und Messwerte, dazu die Projektseite |
| `webseite/` | Vorlagen der Projektseite |
| `lizenzen/` | Lizenztexte für Inhalte und fremde Bestandteile, die GPL steht in `LICENSE` |

## Lizenz

| Teil | Lizenz | Ordner |
|---|---|---|
| Programm | [GPL-3.0-or-later](../LICENSE) | `kern/`, `oberflaeche/`, `plattform/`, `werkzeuge/`, `tests/`, der Programmcode in `grafik/`, `ton/` und `handbuch/`, `bauen.sh` und die Dateien zum Bauen |
| Grafik, Ton, Texte, Handbuch | [CC BY-SA 4.0](../lizenzen/CC-BY-SA-4.0.txt) | `daten/`, `docs/`, der Text in `handbuch/` und die Bilder und Töne, die das Programm erzeugt |

Fremde Bestandteile und was den Paketen beiliegen muss, stehen in [DRITTANBIETER.md](../DRITTANBIETER.md), ihre Lizenztexte in `lizenzen/`.
