# Bericht zu Phase 1: Spielkern

Stand: 23.12.2026

## Ergebnis

**Phase 1 ist bestanden.** Alle sieben Versionen rechnen 50 Spieljahre und haben an jedem Jahresende dieselbe Prüfsumme. Karte, Städte, Waren, Züge, Geld und Spielstand sind als Spielkern ohne Grafik fertig.

**Empfehlung: Phase 2 beginnen, den Prototyp am Desktop.** Ob das Spiel Spaß macht, zeigt sich erst dort.

Drei Punkte solltest du kennen:

- **Das Spiel ist noch viel zu leicht.** Die Beispielstrecke ist nach knapp anderthalb Jahren bezahlt.
- **Die alten Geräte haben wenig Reserve.** Der Atari ST braucht 16,0 von erlaubten 20 ms je Tick. Gegner, Telegraf und Börse kommen noch dazu.
- **Alle Messwerte stammen aus Emulatoren**, nicht von echten Geräten.

## Abnahme

Prüfen lässt sich alles mit einem Befehl, er dauert knapp drei Minuten:

```bash
./bauen.sh abnahme
```

Am Ende muss `Abnahme bestanden` stehen.

| Version | Prüfsumme nach 50 Jahren (1. Januar 1888) |
|---|---|
| macOS | `3525271C` |
| Windows (in Wine) | `3525271C` |
| Linux AMD64 | `3525271C` |
| Linux ARM64 | `3525271C` |
| Amiga OCS | `3525271C` |
| Amiga AGA | `3525271C` |
| Atari ST | `3525271C` |

Der Lauf ist kein Leerlauf. Vier Firmen betreiben 64 Züge, bauen zufällig um, ändern Fahrpläne und ersetzen Loks nach 15 Jahren durch die neueste Bauart. Im 25. Jahr wird das Spiel gespeichert, gelöscht und wieder geladen. Alle zehn Jahre nachgezählt, waren immer mehr als 45 der 64 Züge unterwegs.

Zusätzlich lief der Kern auf dem Mac mit Speicherprüfung auf sechs verschiedenen Karten durch den ganzen Spielzeitraum bis 1914, ohne Fehlermeldung.

## Was der Kern kann

| Bereich | Umfang |
|---|---|
| Bauen | Gleise in acht Richtungen, Bahnhöfe, Ausweichstellen, Abriss, Kostenvorschau |
| Züge | Fahrplan mit bis zu 6 Halten, 8 Wagen, kürzester Weg, Steigungen, Begegnung an Ausweichstellen |
| Städte | Angebot, Vorrat, Bedarf und Preis für 10 Waren, 8 Arten von Betrieben, Wachstum |
| Geld | Erlös nach Preis, Entfernung und Laufzeit, Unterhalt, Alterung, Zinsen, Jahresabschluss je Firma und je Zug |
| Spielstand | im gemessenen Testnetz rund 45 KB, auf allen Versionen gleich |

Alle Zahlen zum Balancieren stehen in `daten/spiel/`. Ihre Wirkung zeigt `./bau/desktop/beispielspiel`.

## Rechenzeit

Gemessen im schwersten Fall: 96 Bahnhöfe und 64 Züge, alle mit der schnellsten Lok. Bei normaler Geschwindigkeit laufen 10 Ticks pro Sekunde.

| Gerät (im Emulator) | je Tick im Mittel | längster Tick | einmalig nach Umbau | Anteil an der Rechenzeit |
|---|---|---|---|---|
| Atari ST (Grenze 20 ms) | 16,0 ms | 40 ms | 325 ms | 16 % |
| Amiga 500 | 21,7 ms | 60 ms | 400 ms | 22 % |
| Amiga 1200, OCS-Version | 9,3 ms | 20 ms | 120 ms | 9 % |
| Amiga 1200, AGA-Version | 16,3 ms | 40 ms | 260 ms | 16 % |

Mittelwerte über 1000 Ticks. Eine Grenze gilt bisher nur für den Atari ST.

**Zusammen mit dem Bild ist noch nichts gemessen.** Überschlagen bleiben beim schnellsten schrägen Verschieben auf dem Atari ST knapp 11 Bilder pro Sekunde (Ziel 10) und auf dem Amiga 500 knapp 23 (Ziel 25). Das ist der ungünstigste Fall in beiden Teilen zugleich.

## Speicher

| Bereich | Belegt | Budget |
|---|---|---|
| Spielwelt (Karte, Städte, Züge, Firmen, Streckennetz) | 190 KB | 208 KB |
| Programm mit Kern, Oberfläche, Texten und Testgrafik | rund 40 KB | 240 KB |

Das Budget der Spielwelt wurde in dieser Phase um 24 KB erhöht, weil das Streckennetz mehr Platz braucht als gedacht. Für den Kenntnisstand des Telegrafen und die Börse bleiben 18 KB. Auf dem Atari ST sind neben dem Messprogramm noch 508 KB frei, davon gehen später fertige Grafik, Ton und der Rest des Programms ab.

## Balancing

Zwei Züge auf der Beispielstrecke mit 44 Gleisstücken, in Taler:

| Variante | Gewinn 1844 | Gewinn 1862 | verdient nach etwa |
|---|---|---|---|
| Werte jetzt | 38444 | 37569 | 1,5 Jahren |
| Variante B: `entfernung` 80, `gleis_unterhalt` 50, Lok-Unterhalt 1500 | 13359 | 685 | 4 Jahren |

Variante B ist seit Phase 2, Aufgabe 4 eingetragen, der Unterhalt der übrigen Loks stieg im selben Verhältnis (mal 2,5). Endgültig beurteilen lässt sich das erst beim Spielen.

## Was in Phase 1 aufgefallen ist

- **Früh messen hat sich wieder gelohnt.** Die erste Fassung der Züge brauchte auf dem Atari ST 40 ms je Tick. Nach dem Umbau waren es 12.
- **Ausweichstellen und Fahrplan zählen.** Zwei Züge schaffen auf der Beispielstrecke 13 Ankünfte im Jahr, mit einer Ausweichstelle 22. Fahren sie hintereinander her, sind es nur 15. Das Spiel sollte das sichtbar machen.
- **Mehr Wagen bringen schwachen Loks wenig.** Über der Zugkraft wird der Zug so langsam, dass kaum mehr ankommt.

## Offen für die nächsten Phasen

- **Phase 2:** Fenster für Speichern und Laden, Rückgängig für Bauaufträge, Gewinn je Strecke (Vorschlag: Züge mit gleichem Fahrplan zusammenrechnen), Pleite einer Firma.
- **Phase 2:** Spielstände passen nur zu den Spieldaten, mit denen sie entstanden sind. Das kann beim Balancieren stören.
- **Vor dem Erscheinen:** Die Loks sind erfundene Testwerte. Bauarten und Jahre müssen anhand von Quellen geprüft werden.
- **Alte Geräte:** Bild und Simulation zusammen messen, die Pause nach dem Umbau verkürzen, falls sie beim Spielen stört.
- **Karte:** Betriebe liegen auf der Testkarte unabhängig vom Gelände. Das ändert sich mit der echten Karte von Rhein und Ruhr.

## Nicht geprüft

- Echte Geräte: Amiga 1200, NanoMig, MiSTeryNano
- Echtes Kickstart und TOS, verwendet wurden AROS und EmuTOS
- Echtes Windows (die Tests liefen in Wine) und echtes Linux mit sichtbarem Fenster
- Schreiben auf echte Disketten. Auf Amiga und Atari ST lief das Speichern bisher nur im Arbeitsspeicher.
