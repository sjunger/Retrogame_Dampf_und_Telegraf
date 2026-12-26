# Bericht zu Phase 3: Wirtschaft

Stand: 24.12.2026

## Ergebnis

**Alle elf Aufgaben sind gebaut, und die Abnahmebedingung ist im Probespiel erfüllt:** Drei Strategien führen zum Ziel, jede auf mindestens drei der vier Testkarten. Ob es Spaß macht, entscheidet die Spielrunde mit der Checkliste.

Drei Punkte vorab:

- **Die Fracht brauchte neue Werte.** Mit den alten gewann sie nur auf 9 von 36 Karten, mit den neuen auf 33.
- **Das große Netz ist die stärkste Strategie,** vielleicht zu stark: Es gewann auf allen 36 Karten, meist mit mehrfachem Vorsprung.
- **Der Telegraf brachte dem Probespieler kaum etwas.** Das ist der schwächste Punkt der neuen Regeln, siehe unten.

## Die Abnahme

Ein rechnendes Programm spielt gegen alle drei Gegner, von 1838 bis zum 1. Januar 1880. Es kennt nur, was auch der Mensch im Spiel sieht, und hält sich an dieselben Regeln. Gewonnen heißt: Platz 1 am Zieltag. Die vier Testkarten standen vor der ersten Messung fest.

| Strategie | Testkarten 1838, 1, 2, 3 | 36 Karten | Firmenwert 1880 (36 Karten) |
|---|---|---|---|
| Großes Netz mit Post und Passagieren | 4 von 4 | 36 | 5,0 bis 12,9 Millionen |
| Fracht mit Betrieben | 3 von 4 | 33 | 1,6 bis 6,6 Millionen |
| Börse mit Übernahmen | 3 von 4 | 31 | 2,2 bis 8,5 Millionen |

So wird nachgerechnet:

```bash
./bau/desktop/probespiel daten/spiel strategien
```

**Was die Strategien unterscheidet:** Beim Netz kommt bei jedem Zug mindestens die Hälfte des geschätzten Erlöses aus Post und Passagieren, bei der Fracht mindestens die Hälfte aus Waren der Betriebe. An der Börse kauft der Spieler selbst höchstens zehn Züge und steckt den Rest in Aktien und Übernahmen. In 35 von 36 Partien hat er mindestens einen Gegner übernommen.

**Wie sicher das ist:** Einzelne Partien hängen am Zufall. Schon kleine Änderungen drehen Sieg und Niederlage auf einer Karte. Verlässlich ist der Anteil über 36 Karten, nicht das Ergebnis einer einzelnen. Die Börse verliert zum Beispiel auf der Startkarte 1838 gegen Brinkmann.

## Balancing

Geändert ist nur die Fracht, in `daten/spiel/waren.txt` und `betriebe.txt`. Die erste Lok zog mit vollem Tempo nur vier Wagen Kohle, aber sieben Wagen Post, und die Betriebe lieferten zu wenig für volle Züge.

| Ware | Preis vorher | Preis jetzt | Tonnen vorher | Tonnen jetzt |
|---|---|---|---|---|
| Kohle | 400 | 500 | 15 | 10 |
| Eisenerz | 420 | 500 | 16 | 10 |
| Stahl | 900 | 1000 | 16 | 10 |
| Wolle | 500 | 650 | 8 | 7 |
| Textilien | 900 | 1100 | 9 | 7 |
| Getreide | 450 | 550 | 12 | 9 |
| Lebensmittel | 650 | 750 | 12 | 9 |
| Maschinen | 1400 | 1500 | 14 | 10 |

| Betrieb | vorher, je Monat | jetzt |
|---|---|---|
| Zeche | 6 Kohle | 9 |
| Erzgrube | 4 Eisenerz | 7 |
| Schäferei | 3 Wolle | 6 |
| Bauernhof | 4 Getreide | 7 |
| Hütte | 4 Kohle + 4 Erz zu 4 Stahl | 6 + 6 zu 7 |
| Weberei | 3 Wolle zu 2 Textilien | 5 zu 4 |
| Mühle | 4 Getreide zu 3 Lebensmitteln | 6 zu 5 |
| Maschinenfabrik | 3 Stahl zu 2 Maschinen | 5 zu 4 |

### Wirkung

- **Fracht:** gewinnt auf 33 statt 9 von 36 Karten, bei gleicher Spielweise, und geht nicht mehr pleite (vorher 5-mal).
- **Netz:** gewinnt wie vorher immer, kommt aber auf ein Drittel mehr Firmenwert (im Mittel 7,8 statt 5,8 Millionen), weil es Fracht als Beiladung mitnimmt.
- **Börse:** praktisch unverändert (31 und 32 von 36).
- **Osterloh,** der Frachtgegner, ist stärker geworden: Unter sich gespielt gibt es ihn 1880 noch auf 5 statt 1 von 12 Karten.
- **Einsteiger** aus Phase 2 (ohne Gegner, schließt stur die nächste Stadt an): nach 20 Jahren auf den meisten von zwölf Karten mehr Geld als vorher, aber auf 2 statt 1 Karte pleite.

## Was dabei aufgefallen ist

- **Eigene Aktien kosten spät ein Vermögen.** Wer erst reagiert, wenn ein Gegner kauft, zahlt Millionen. Wer sie im ersten Jahr kauft, dem fehlt das Geld für Strecken. Beides steht jetzt im Handbuch, Kapitel 10.
- **Übernahmen besser nacheinander.** Seit der Probespieler erst eine Firma ganz übernimmt und sich rechtzeitig selbst schützt, gewinnt er an der Börse öfter: auf 11 statt 9 von 12 Karten, noch mit den alten Werten gemessen.
- **Karte 5** aus den Probespielen von Aufgabe 10 ist in Ordnung. Dort gingen nur die einfachen Spielweisen pleite, weil sie bauen, ohne zu rechnen. Hagedorn allein kommt dort auf 4 Millionen.
- **Der Telegraf:** Mit Leitungen hat der Probespieler am Ende rund 1 Prozent mehr Firmenwert und gewinnt fast gleich oft (Netz je 36, Fracht 33 und 31 von 36 Karten). Das kann Zufall sein. Vermutlich liegt es an seiner Spielweise: Er kauft keine zweiten Züge für dieselbe Ware, baut viele Ausweichstellen und plant vorsichtig mit üblichen Preisen. Ob Menschen mehr davon haben, zeigt die Spielrunde.

## Was gebaut wurde

| Aufgabe | Ergebnis |
|---|---|
| 1 Machbarkeit | Wegsuche und Speicher auf dem Atari ST gemessen, [Bericht](phase3-machbarkeit.md) |
| 2 Bank | Konjunktur, Anleihen, Firmenwert |
| 3 Kenntnisstand | Preise kommen mit Zug oder Postkutsche und altern |
| 4 Telegraf | Leitungen ab 1847, vierte Karte, dichtere Zugfolge ([Quellen](telegraf.md)) |
| 5 Mehrere Firmen | Kreuzungen, gemeinsame Städte, Aufteilung der Züge |
| 6 und 7 Gegner | drei Charaktere, Anzahl im Startmenü wählbar |
| 8 Börse | Aktien, Dividenden, Übernahmen, auch des Spielers |
| 9 Ziel | Rangliste, Verlauf, Auswertung am 1. Januar 1880 |
| 10 Handbuch | Kapitel 7 bis 10 in Deutsch und Englisch |
| 11 Balancing | rechnender Probespieler, neue Frachtwerte, Checkliste, dieser Bericht |

## Prüfungen

Stand der letzten Prüfung: 24.12.2026.

| Was | Ergebnis |
|---|---|
| 50 Spieljahre auf allen sieben Versionen (`./bauen.sh abnahme`) | gleiche Prüfsumme `B9596135` |
| Tests auf macOS, Linux AMD64 und ARM64 | alle 15 bestanden |
| Windows in Wine | alle 7 Prüfungen bestanden, `probespiel` läuft dort nicht mit |
| Suche nach Speicher- und Rechenfehlern (macOS) | bestanden, die drei Strategien auf allen vier Testkarten |
| Kapitel 3 des Handbuchs, Klick für Klick durchgespielt | geht auf |
| Atari ST im Emulator, je Tick im Mittel, erlaubt sind 20 ms | 18,0 ms, mit Wegsuche 19,9, mit Gegnern 19,2 |

Die Regeln im Kern haben sich in Aufgabe 11 nicht geändert, deshalb auch nicht die Prüfsummen.

Die Abnahme brauchte vier Anläufe, während der Rechner mit anderen Programmen stark ausgelastet war:

- Ein Test hing an den Frachtwerten in `daten/spiel`. Er benutzt jetzt die festen Testdaten.
- Das Prüfskript hielt unter Last den Lauf des Atari-Emulators zu früh für beendet, und das Zeitlimit für den Amiga war zu knapp. Beides ist behoben.
- Einmal blieb die Messung für den Amiga 1200 (AGA) beim Schreiben der Ergebnisdatei stehen. Die Ursache ist nicht geklärt. Zehn Wiederholungen liefen fehlerfrei.

## Offen

- **Netz zu stark?** Erst nach der Spielrunde ändern. Ein Mensch rechnet nicht jede Strecke durch und dürfte weniger Vorsprung haben.
- **Nutzen des Telegrafen,** ebenso nach der Spielrunde.
- **Amiga und Atari ST:** Die Regeln laufen dort und passen in Zeit und Speicher, spielbar ist dort noch nichts.
- **Overlays auf dem Amiga AGA** sind weiter ungeklärt, siehe [Bericht zu Phase 2](phase2.md).

## Nicht geprüft

- Ob Gegner, Börse und Ziel Spaß machen und wie schwer das Spiel für Menschen ist
- Eine vollständige Partie bis 1880 von Hand
- Echtes Windows und Linux mit sichtbarem Fenster, echte Amigas und Atari ST
- Strategien gegen nur einen oder zwei Gegner
