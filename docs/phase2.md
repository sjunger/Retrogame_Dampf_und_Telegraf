# Bericht zu Phase 2: Prototyp am Desktop

Stand: 24.12.2026

## Ergebnis

**Der Prototyp ist fertig gebaut. Die Abnahme steht noch aus:** Ob eine Stunde Spielen Spaß macht, entscheidet die Spielrunde mit der Checkliste.

Drei Punkte vorab:

- **Der Einstieg ist jetzt etwas schwerer.** Die erste Strecke ist nach drei bis vier Jahren bezahlt, vorher nach zwei bis drei.
- **Spätestens nach 30 bis 40 Jahren ist Geld kein Problem mehr,** wenn man regelmäßig ausbaut. Dagegen helfen Gegner, Börse und Konjunktur, also Phase 3.
- **Bisher hat nur ein Programm gespielt, kein Mensch.** Es findet Rechenfehler und unspielbare Werte, aber keinen Spaß.

## Was gebaut wurde

| Aufgabe | Ergebnis |
|---|---|
| 1 Karte und Zeit | 40 Städte, fahrende Züge, drei Zoomstufen, Pause und drei Geschwindigkeiten |
| 2 Bauen | Gleise ziehen mit Kostenvorschau, Bahnhöfe, Ausweichstellen, Abriss, Rückgängig |
| 3 Stadt und Bahnhof | Angebot, Vorrat, Bedarf, Preise, bestes Ziel je Ware |
| 4 Züge | Kaufen, Wagen, Fahrplan auf der Karte, Gewinn je Zug und je Strecke |
| 5 Speichern | Startmenü, acht Plätze, drei automatische |
| 6 Geld und Meldungen | Jahresabschluss als Zeitung, Pleite nach zwei Jahren im Minus, Hinweise |
| 7 Karten | Angebot, Nachfrage, Auslastung |
| 8 Handbuch | PDF in Deutsch und Englisch, Kapitel 3 wird bei jedem Build durchgespielt |
| 9 Balancing | Probespieler, neue Werte, Checkliste, dieser Bericht |

## Balancing

Das neue Programm `probespiel` spielt ganze Partien in fünf Spielweisen. Aufruf und Bedeutung stehen im [README](../README.md#balancieren-waren-betriebe-loks-und-kosten). Verglichen wurden mehrere Wertesätze, je 40 Jahre auf vier Karten.

### Geändert

| Wert | vorher | jetzt |
|---|---|---|
| `entfernung`: ab so vielen Feldern gibt es den vollen Preis | 80 | 100 |
| Preis Kohle | 250 | 400 |
| Preis Eisenerz | 280 | 420 |
| Preis Stahl | 650 | 900 |
| Preis Wolle | 450 | 500 |
| Preis Textilien | 800 | 900 |
| Preis Getreide | 350 | 450 |
| Preis Lebensmittel | 600 | 650 |
| Preis Maschinen | 1100 | 1400 |

Kurze Strecken bringen dadurch weniger. Die höheren Güterpreise gleichen das für Fracht aus, sonst käme man auf kargen Karten kaum voran. Post, Passagiere, Baukosten und Loks sind unverändert.

### Wirkung

Spanne über die vier Karten, Beträge in Taler:

| Spielweise | vorher | jetzt |
|---|---|---|
| Nur die erste Strecke: bezahlt nach | 2 bis 3 Jahren | 3 bis 4 Jahren |
| Nur die erste Strecke: Gewinn im 40. Jahr | 5.000 bis 11.000 | −2.000 bis 6.000 |
| Einsteiger (jedes halbe Jahr höchstens eine Stadt): Kasse nach 20 Jahren | 505.000 bis 1.152.000 | 55.000 bis 389.000 |
| Ausbauer (jeden Monat, dazu neue Loks): Kasse nach 20 Jahren | 756.000 bis 2.651.000 | 19.000 bis 1.010.000 |
| Verdichter (immer mehr Züge auf der besten Strecke) | Pleite nach 12 bis 16 Jahren | Pleite nach 12 bis 37 Jahren |
| Waghals (gibt alles aus, ohne zu rechnen) | Pleite nach 12 bis 33 Jahren | Pleite nach 12 bis 18 Jahren |

Das passt zum Ziel: Wer mit Bedacht baut, kommt voran. Wer nur zuschaut, dessen Gewinn versiegt mit der alternden Lok. Wer blind kauft, geht pleite.

### Was dabei aufgefallen ist

- **Mehr Züge auf derselben Strecke lohnen sich selten.** Sie teilen sich dasselbe Angebot und warten aufeinander. Das kann Einsteiger überraschen. Handbuch und Karte „Angebot“ weisen darauf hin, das Spiel selbst warnt nicht.
- **Post und Passagiere bleiben das Hauptgeschäft,** auch mit teurerer Fracht. Der Probespieler setzt zwei Drittel bis drei Viertel der Wagen dafür ein, denn Post und Passagiere gibt es in jeder Stadt, die passenden Betriebe nicht.
- **Die Karte entscheidet mit.** Auf der kargsten der vier Karten hat der Einsteiger nach zehn Jahren 28.000 Taler und 6 Züge, auf der besten 39.000 Taler und 14 Züge. „Neues Spiel“ beginnt immer auf derselben Karte (Nummer 1838).

Der Probespieler wählt Wagen nach einer Faustregel, legt nur Fahrpläne mit zwei Halten an und plant keine Lieferketten. Ein Mensch dürfte besser abschneiden.

## Prüfungen

Stand der letzten Prüfung: 24.12.2026.

| Was | Ergebnis |
|---|---|
| Alle sieben Versionen bauen, zehn Jahre rechnen | gleiche Prüfsumme `E72568B6` |
| 50 Spieljahre auf allen sieben Versionen (`./bauen.sh abnahme`) | gleiche Prüfsumme `AC01F022` |
| Tests auf macOS, Linux AMD64 und ARM64 | alle 10 bestanden |
| Windows in Wine | alle 7 Prüfungen bestanden, `probespiel` läuft dort nicht mit |
| Tests mit Suche nach Speicher- und Rechenfehlern (macOS) | alle 10 bestanden |
| Selbsttest des Programms mit eingespielter Maus und Tastatur | bestanden |
| Kapitel 3 des Handbuchs, Klick für Klick durchgespielt | geht auf |
| Atari ST im Emulator, je Tick im Mittel | 16,0 ms, erlaubt sind 20 ms |
| Karte verschieben im Emulator, Bilder je Sekunde | Amiga 500: 29, Amiga 1200: 50 (OCS) und 29 (AGA), Atari ST: 12 |

Die Prüfsummen entstehen mit den festen Testdaten und ändern sich durch das Balancing nicht.

## Offen für die nächsten Phasen

- **Phase 3:** Overlays auf dem Amiga AGA. Die Spezifikation verlangt alle, die Messung für die Auslastung braucht dort aber über 500 KB. Bitte vor der Umsetzung klären.
- **Alte Geräte:** Bild und Simulation gemeinsam messen, dazu die Bildrate auf dem Atari ST mit richtiger Grafik.
- **Mac-Version:** Sie braucht noch das SDL3 von Homebrew und läuft deshalb nicht ohne Weiteres auf anderen Macs.
- **Vor dem Erscheinen:** echte Lokomotiven mit Quellen, Lizenzen der Handbuchschriften nachsehen (bisher aus dem Gedächtnis eingetragen).

## Nicht geprüft

- Ob das Spiel Spaß macht und wie es sich mit Maus oder Trackpad anfühlt
- Lesbarkeit auf einem echten Bildschirm und im Ausdruck
- Echtes Windows und Linux mit sichtbarem Fenster
- Echte Amigas und Atari ST. Spielbar ist dort noch nichts, nur die Karte lässt sich verschieben
- Fenster in 320 × 200: Die Bedienung ist automatisch geprüft, angesehen hat sie dort niemand
