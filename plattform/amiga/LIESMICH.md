Amiga-Version. Der Ablauf und der Bildaufbau des Spiels stehen gemeinsam mit dem Atari ST in `../alt/`.

- `geraet_amiga.c`, `eingabe.c`: Programmstart, Uhr, Maus und Tastatur (im Bildanfang-Interrupt)
- `leinwand_amiga.c`: Bildschirm, Blitter und Mauszeiger, Schnittstelle in `../alt/leinwand.h`
- `ocs/`, `aga/`: was sich zwischen den beiden Versionen unterscheidet
- `starter.c`: Startprogramm der AGA-Version. Prüft Prozessor und Grafikchips und lädt dann `spiel256`, sonst zeigt es einen Hinweis
- `startblock.S`: eigener Startcode der Disketten, ersetzt den von `xdftool`, der von Commodore stammt
- `wbstart.c`: startet ein Programm wie die Workbench, nur für den Test
- `testbild.c`: Testkarte aus Phase 0, nur noch für die Messung
- `datei_amiga.c`: Diskette und Festplatte, Diskettenwechsel, siehe `../alt/datei.h`
- `messung.c`, `probe_amiga.c`, `ramsperre.c`: Messung, Test und Nachstellen von knappem Speicher

`leinwand_amiga.o` muss zuerst gelinkt werden, sonst geht die Kennzeichnung für das Chip-RAM verloren. Messwerte in `docs/phase5a.md` und `docs/amiga.md`.
