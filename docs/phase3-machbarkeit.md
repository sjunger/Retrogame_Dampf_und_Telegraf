# Phase 3, Aufgabe 1: Machbarkeit auf alten Geräten

Stand: 24.12.2026

## Ergebnis

**Gegner sind auf Atari ST und Amiga 500 machbar.** Die Wegsuche, das größte Risiko, braucht 8,5 statt rund 390 KB und passt in die erlaubte Rechenzeit. Zwei Dinge sind zu beachten:

- **Der Speicher der Spielwelt reichte nicht ganz.** Es fehlten gut 5 KB. Das Budget wurde deshalb um 16 KB erhöht, siehe unten.
- **Für alles Übrige bleiben rund 2 ms je Tick:** Entscheidungen der Gegner, Nachrichten, Telegraf und Börse zusammen.

Gemessen in Emulatoren, nicht auf echten Geräten.

## Wegsuche

Ein Gegner muss wissen, wo ein Gleis zwischen zwei Städten am günstigsten liegt. Die neue Suche (`kern/eb_wegsuche.c`) betrachtet nur ein Fenster von 64 x 64 Feldern und rechnet je Tick ein Feld weiter, neben dem laufenden Spiel.

| Gerät (im Emulator) | je Feld | Simulation je Tick | zusammen |
|---|---|---|---|
| Atari ST (Grenze 20 ms) | 2,1 ms | 16,0 ms | 18,1 ms |
| Amiga 500 | 2,3 ms | 21,7 ms | 23,9 ms |
| Amiga 1200, OCS-Version | 0,8 ms | 9,3 ms | 10,1 ms |
| Amiga 1200, AGA-Version | 1,7 ms | 16,1 ms | 17,8 ms |

Die Simulation ist der schwerste Fall mit 64 Zügen. Der Beginn einer Suche kostet auf dem Atari ST einmalig 16 ms.

- **Dauer:** Für einen Weg sucht sie auf der Karte 1838 im Mittel 511 Felder ab, das sind gut vier Spielmonate. Am Desktop waren es auf 20 Karten im Mittel 725 Felder, höchstens 3.555, also zweieinhalb Jahre. Gegner suchen deshalb nacheinander und planen voraus.
- **Güte:** 858 Wege auf 20 Karten wurden mit der großen Suche verglichen. Alle gefunden, höchstens 1,2 Prozent teurer als der günstigste.
- **Reichweite:** höchstens 52 Felder in jede Richtung. Von 8.000 Städten auf 200 Karten hatten nur 11 keine Nachbarstadt in Reichweite. Die lassen Gegner aus.
- **Fremde Gleise** überquert die Suche gerade und meidet dabei Weichen und Bahnhöfe. Bauen kann man das erst mit Aufgabe 5.

Alle sieben Versionen finden dieselben Wege. `./bauen.sh atari` bricht ab, wenn Simulation und Wegsuche zusammen über 20 ms liegen.

## Speicher

Vor der Erhöhung frei waren in der Spielwelt 17.120 von 212.992 Byte (208 KB). Der Bedarf von Phase 3, bis auf die Wegsuche geschätzt:

| Bereich | Byte | Annahme |
|---|---|---|
| Wegsuche | 8.720 | gemessen, eine Suche zur Zeit für alle Gegner |
| Telegrafenleitungen | 6.144 | ein Bit je Feld, der Besitzer steht schon auf der Karte |
| Bekannte Preise mit Alter | 2.880 | 4 Firmen, 40 Städte, ein Byte je Ware (Prozent vom Grundpreis) |
| Nachrichten mit der Postkutsche | 2.880 | ebenso, je Stadt eine Kutsche unterwegs |
| Nachrichten mit dem Zug | 1.152 | Preise der letzten Stadt, je Zug |
| Gegner, Börse, Bank | etwa 800 | Pläne, Aktien, Anleihen |
| **Summe** | **etwa 22.600** | **5.500 mehr als frei war** |

**Entschieden am 24.12.2026:** das Budget „Städte, Züge, Firmen, Kenntnisstand, Streckennetz“ steigt von 64 auf 80 KB, die ganze Spielwelt von 208 auf 224 KB. Damit bleiben rund 11 KB Reserve. Die Summe laut Spezifikation steigt auf dem Atari ST von 632 auf 648 KB, auf dem Amiga 500 von 728 auf 744 KB, bei 1.024 KB insgesamt. Neben dem Messprogramm sind auf dem Atari ST jetzt noch 440 KB frei.

**Verworfen:** ohne Erhöhung ginge es nur mit einer gröberen Wegsuche (spart 2 KB, Wege bis zu 8 Prozent teurer) und Leitungen nur entlang eigener Gleise. Das hätte die Regel „querfeldein teurer“ gestrichen.

## Grenzen der Spielwelt

| | Grenze | Bedarf |
|---|---|---|
| Knoten im Streckennetz | 384 | höchstens 133 für eine Firma mit allen 40 Städten, Gegner mit 12 Zügen schätzungsweise je 45 |
| Bahnhöfe | 96 | 40 für den Spieler, schätzungsweise 13 je Gegner |

Beides reicht für drei Gegner, zusammen etwa 270 Knoten und 80 Bahnhöfe.

## Offen

- **Spielstand:** Eine laufende Suche muss mit gespeichert werden, sonst rechnet das geladene Spiel anders weiter. So gebaut in Aufgabe 6, sie steht nur dann in der Datei, wenn gerade gesucht wird. Der Spielstand wächst dadurch um höchstens 9 KB.
- **Nicht geprüft:** echte Geräte, echte Karten. **Nachgemessen in Aufgabe 6:** mit einem planenden Gegner neben 60 Zügen 18,3 ms je Tick im Mittel. Dafür werden Züge, Zugfolge und Wegsuche auf dem Atari ST mit `-O3` übersetzt, das kostet 4 KB.
