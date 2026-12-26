# Bericht zu Phase 4: Inhalt

Stand: 25.12.2026

## Ergebnis

**Alle zehn Aufgaben sind gebaut, und die drei Abnahmebedingungen sind im Probespiel erfüllt.** Ob das Spiel gefällt und Spaß macht, entscheidet die Spielrunde mit der Checkliste.

| Bedingung | Ergebnis |
|---|---|
| Das Szenario ist von 1838 bis 1914 durchspielbar | ja, auf allen drei Stufen durch die echte Oberfläche gespielt |
| Kein Text fehlt in einer der beiden Sprachen | ja, der Build bricht sonst ab |
| Die drei Strategien führen auch auf der echten Karte zum Ziel | ja, jede auf 4 von 4 Testpartien |

Drei Punkte vorab:

- **Die Gegner sind jetzt in drei Stufen wählbar.** Beim Spielen waren sie zu stark. Voreingestellt ist „Leicht“, „Schwer“ sind genau die bisherigen Gegner.
- **Das Szenario ist für einen rechnenden Spieler leicht:** Das große Netz holt fast immer alle 100 Punkte. Für Menschen ist das nicht gemessen.
- **Wer auf die Börse setzt, verpasst meist die Aufgabe „Telegraf“.** Diese Strategie baut im Probespiel keine Leitungen.

## Stufen der Gegner

Startkapital, Preise und Regeln sind auf jeder Stufe gleich. Es ändert sich nur, wie die Gegner spielen:

| Stufe | Erste Planung | Pause zwischen zwei Planungen | Züge je Gegner | Aktien |
|---|---|---|---|---|
| Leicht | nach 2 Jahren | 1 Jahr | 4 | kaufen nur eigene |
| Mittel | nach 1 Jahr | ein halbes Jahr | 6 | auch die anderer Gegner |
| Schwer | sofort | 20 Tage | 12 | auch die des Spielers, bis zur Übernahme |

Gemessen mit einem „Einsteiger“: Er schließt jedes halbe Jahr stur die nächste Stadt an und rechnet nicht. Freies Spiel auf der echten Karte, Firmenwert in 1000 Talern, erst seiner, dann der des stärksten Gegners:

| Stufe | Gegner | 1850 | 1860 | 1880 | 1880 vorn |
|---|---|---|---|---|---|
| Leicht | 1 | 261 / 644 | 943 / 1010 | 3948 / 2790 | 5 von 6 |
| Leicht | 3 | 326 / 634 | 874 / 1342 | 2946 / 3118 | 3 von 6 |
| Mittel | 1 | 230 / 795 | 740 / 1690 | 3141 / 4198 | 1 von 6 |
| Mittel | 3 | 146 / 778 | 368 / 1673 | 1212 / 3934 | 0 von 6 |
| Schwer | 1 | 135 / 1148 | 318 / 2241 | 1158 / 7434 | 0 von 4 |
| Schwer | 3 | 97 / 1304 | 85 / 1809 | 0 / 6939 | 0 von 4 |

Auf „Schwer“ gegen drei wurde der Einsteiger in allen vier Partien übernommen oder ging pleite. Auf den anderen Stufen geschah das nie. Es sind nur wenige Partien je Zeile, der Abstand zwischen den Stufen ist trotzdem deutlich.

**Auch auf „Leicht“ liegen die Gegner in den ersten zwanzig Jahren meist vorn,** denn sie rechnen ihre ersten Strecken durch. Ist das noch zu entmutigend, lassen sich `beginn_leicht`, `pause_leicht` und `zuege_leicht` in `daten/spiel/werte.txt` ändern.

Nachrechnen, etwa anderthalb Minuten (4 Partien, 1 Gegner):

```bash
./bau/desktop/probespiel daten/spiel gegen 4 1 leicht
```

## Die drei Strategien auf der echten Karte

Freies Spiel gegen alle drei Gegner auf „Schwer“ bis 1880. Gewonnen heißt: Platz 1 am Zieltag. Es ist immer dieselbe Karte, nur der Zufall ist ein anderer.

| Strategie | Testpartien | 36 Partien |
|---|---|---|
| Großes Netz mit Post und Passagieren | 4 von 4 | 36 |
| Fracht mit Betrieben | 4 von 4 | 35 |
| Börse mit Übernahmen | 4 von 4 | 34 |

Auf „Leicht“ und „Mittel“ gewinnt jede Strategie alle 12 gespielten Partien. Auf den Zufallskarten sind es auf „Schwer“ 36, 33 und 32 von 36.

```bash
./bau/desktop/probespiel daten/spiel rheinruhr
```

## Das Szenario

Punkte von 100 nach 36 Partien, gegen drei Gegner:

| Strategie | Leicht | Schwer | Was am häufigsten fehlt (Schwer) |
|---|---|---|---|
| Großes Netz | 100 | 100 | fast nichts |
| Fracht | 100 | 89 | „1914 wertvollste Firma“ in 24 von 36 Partien |
| Börse | 83 | 83 | „20 Städte am Telegrafen“ in 33 von 36, „Köln–Dortmund“ in 18 |

Nachrechnen für „Fracht“, wenige Sekunden (4 Partien; die zweite Zahl wählt die Strategie: 0 Netz, 1 Fracht, 2 Börse):

```bash
./bau/desktop/probespiel daten/spiel szenario 4 1 schwer
```

**Werte geändert habe ich am Szenario nicht:** Alle Strategien kommen ans Ende, keine geht pleite, und keine Aufgabe ist unerreichbar.

**Durch die Oberfläche gespielt:** Ein neuer Test spielt alle 76 Jahre wie im echten Spiel, auf „Leicht“ und „Schwer“ deutsch, auf „Mittel“ englisch. Er legt jede Zeitung weg, sieht drei Etappen und eine Auswertung, speichert automatisch und lädt 1876 einen Spielstand. Das Ergebnis ist genau dasselbe wie ohne Oberfläche.

## Was gebaut wurde

| Aufgabe | Ergebnis |
|---|---|
| 1 bis 4 Quellen, Karte, Loks, Szenario | [Quellen](phase4-quellen.md) |
| 5 Stilprobe | [drei Entwürfe](stilprobe.md), gewählt ist die Modellbahn |
| 6 und 7 Grafik | [Karte und Oberfläche](grafik.md) |
| 8 Ton | [Geräusche und Titelmelodie](ton.md) |
| 9 Texte und Handbuch | zwölf Kapitel in Deutsch und Englisch, Geschichte mit Quellen |
| 10 Balancing | Stufen der Gegner, Durchlauf bis 1914, Checkliste, dieser Bericht |

## Prüfungen

Stand der letzten Prüfung: 25.12.2026.

| Was | Ergebnis |
|---|---|
| 50 Spieljahre auf allen sieben Versionen (`./bauen.sh abnahme`) | gleiche Prüfsumme `B0B8F8C3` |
| Tests auf macOS, Linux AMD64 und ARM64 | alle 20 bestanden |
| Windows in Wine | alle Prüfungen bestanden |
| Suche nach Speicher- und Rechenfehlern (macOS) | bestanden |
| Atari ST im Emulator, je Tick im Mittel, erlaubt sind 20 ms | 18,0 ms, mit Wegsuche 19,9, mit Gegnern 19,2 |
| Atari ST und Amiga 500, Testkarte verschieben | mindestens 12 und 29 Bilder je Sekunde |

Die Prüfsummen der sieben Versionen rechnen mit Stufe „Schwer“. „Leicht“ und „Mittel“ prüfen die Tests am Desktop, nicht auf Amiga und Atari ST.

Regeln und Spielstand haben sich geändert (Regelstand 18), deshalb gibt es neue Referenz-Prüfsummen. **Ältere Spielstände lassen sich nicht mehr laden.** Auf „Schwer“ verlaufen die verglichenen Partien genau wie vorher.

## Offen

- **Netz zu stark, Telegraf ohne großen Nutzen:** beides seit Phase 3 bekannt, erst nach der Spielrunde ändern.
- **Quellen:** Zwei Stellen im Kapitel Geschichte vor der Veröffentlichung im Original nachlesen, siehe [Quellen](phase4-quellen.md).
- **Lizenz des Projekts** ist noch nicht festgelegt.
- **Amiga und Atari ST:** Die Regeln laufen dort, spielbar ist dort noch nichts. Das kommt in Phase 5.

## Nicht geprüft

- Ob Schwierigkeit, Grafik und Ton gefallen
- Eine vollständige Partie bis 1914 von Hand
- Echtes Windows und Linux mit sichtbarem Fenster und Ton, echte Amigas und Atari ST
- Der englische Text durch jemanden mit Englisch als Muttersprache
