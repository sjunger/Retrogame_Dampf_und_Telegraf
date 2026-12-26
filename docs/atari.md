# Messwerte Atari ST (Phase 0, Aufgabe 7)

Gemessen am 23.12.2026 in Hatari 2.6.1 mit EmuTOS 1.4, als Atari ST mit 68000 bei 8 MHz und 1 MB Speicher. **Bildrate und Speicher beschreiben die Testkarte von damals.** Das Spiel baut das Bild inzwischen anders auf, siehe [Phase 5a](phase5a.md).

## Bildrate

Ziel sind mindestens 10 Bilder pro Sekunde. Die Karte verschiebt sich punktgenau, der Ausschnitt ist 320 × 174 Punkte groß.

| Verschieben, Punkte je Bild | Bilder/s | Zeichnen im Mittel | höchstens |
|---|---|---|---|
| waagerecht 4 | 14,0 | 63 ms | 90 ms |
| senkrecht 4 | 14,3 | 56 ms | 65 ms |
| schräg 4 | 14,2 | 62 ms | 70 ms |
| schräg 7 | 12,9 | 66 ms | 70 ms |
| schräg 16 | 12,8 | 63 ms | 70 ms |

Der Atari ST kann Bilder nicht per Hardware verschieben, die CPU setzt jedes Bild neu zusammen. Zwei Folgen für später:

- Während des Verschiebens ist die CPU fast ausgelastet. Simulation und Züge müssen in die übrige Zeit passen oder die Bildrate sinkt.
- Jede *verschiedene* Kachel im Bild kostet Zeit, geschätzt 0,3 ms. Die Testgrafik hat 24. Mit deutlich mehr verschiedenen Kacheln sinkt die Bildrate in Richtung 10. Nachgemessen in Phase 4: höchstens 48 verschiedene Kacheln im Bild, siehe [Quellen und Machbarkeit](phase4-quellen.md).

Ohne Verschieben wird nur der Mauszeiger neu gezeichnet.

## Speicher

| | Belegt | Budget laut Spezifikation |
|---|---|---|
| Bildschirm, doppelt gepuffert | 64.808 Byte (63,3 KB) | 64 KB |
| Kacheln mit Zwischenspeicher | 9.728 Byte | 100 KB |
| Programm mit Texten in beiden Sprachen und Schrift | 19 KB | 240 KB |
| Karte und Testsimulation | 146 KB | 184 KB |

Neben dem Messprogramm sind auf dem Gerät mit 1 MB noch rund 590 KB frei.

## Geprüft

- Sechs Kartenausschnitte, darunter beide Kartenecken, Punkt für Punkt mit der Karte verglichen: keine Abweichung.
- Bedienung mit den Bytes, die Tastatur und Maus senden: Pfeil rechts, `L`, Zeiger, Ziehen, Loslassen, `Esc`.
- Start der Diskette, `L`, zwei Pfeiltasten und `Esc` von Hand im Emulator. Danach läuft das Betriebssystem weiter.

## Nicht geprüft

- Echte Geräte und echtes TOS, auch nicht MiSTeryNano.
- Die Maus über den emulierten Mausanschluss, nur die Auswertung ihrer Daten.
- Atari STE, TT und Falcon. Für den Schwarzweiß-Monitor gibt es seit Phase 5a eine eigene Fassung, siehe [phase5a.md](phase5a.md).
