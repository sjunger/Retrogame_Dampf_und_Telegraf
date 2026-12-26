Quellen des PDF-Handbuchs in [Typst](https://typst.app/), je eine Ausgabe in `de/` und `en/`.

| Datei | Inhalt |
|---|---|
| `handbuch.typ` | Titelseite, Inhaltsverzeichnis, Reihenfolge der Kapitel |
| `vorlage.typ` | Aussehen und Hilfen für die Kapitel |
| `daten.typ` | liest Preise, Loks, Waren und Texte aus `daten/` |
| `quellen.typ` | Quellen für Kapitel 11, im Text mit `#q("name")` |
| `de/`, `en/` | ein Kapitel je Datei, in beiden Ordnern dieselben Namen |

Zahlen und Beschriftungen aus dem Spiel nie von Hand in ein Kapitel schreiben:

| Schreibweise | Ergebnis |
|---|---|
| `#wert("bahnhof")` | Zahl aus `daten/spiel/werte.txt` |
| `#knopf("TXT_ZUG_KAUFEN")` | Beschriftung aus `daten/texte/`, in der Sprache der Ausgabe |
| `#erlebt("gleis")` | Zahl aus dem durchgespielten Kapitel 3 |
| `#bild("gleis", [Text])` | Bild aus dem Spiel |
| `#bildpaar("amiga", "atari", [Text])` | zwei Bilder nebeneinander, hier von Amiga und Atari ST (`altkarte_amiga handbuch`, mit 256 Farben `altkarte_aga handbuch`) |
| `#lokbild(0)` | Lok von der Seite, Nummer wie in `daten/spiel/loks.txt` |
| `#aufgabe-bis(1)` | Tag, an dem die erste Etappe des Szenarios endet |
| `#ereignis-jahr("weltkrise")` | Jahr aus `daten/karte/szenario.txt` |

Die Bilder, die Zahlen für Kapitel 3 und die Ertragstabelle in Kapitel 10 erzeugt `werkzeuge/handbuchbilder.c`. Es spielt das Kapitel bei jedem Build durch.
Ändert sich dort ein Schritt, müssen Programm und Kapitel zusammen geändert werden.

Die Ratschläge in Kapitel 10 gelten nur für die jetzigen Werte in `daten/spiel/`. Die wichtigsten Voraussetzungen prüft das Kapitel selbst (`#assert`): Stimmt eine nicht mehr, bricht der Build ab, und der Text muss angepasst werden.
