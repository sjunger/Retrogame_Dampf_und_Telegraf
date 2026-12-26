# Fremde Bestandteile

Jede Bibliothek, Grafik und Schrift aus fremder Quelle wird hier eingetragen, bevor sie verwendet wird.

## Im Spiel enthalten

| Name | Version | Verwendung | Lizenz | Herkunft |
|---|---|---|---|---|
| SDL3 | ab 3.4, geprüft mit 3.4.22 | Fenster, Grafik, Eingabe und Ton am Desktop | Zlib, einzelne Dateien BSD, MIT und ähnlich | https://libsdl.org/ |
| libnix | aus dem Amiga-Image unten | C-Laufzeit der Amiga-Versionen (`-mcrt=nix13`) | gemeinfrei laut README des Projekts, im Startcode stehen nur die Namen der Autoren | https://github.com/AmigaPorts/libnix |
| MinGW-w64 Laufzeit | 14.0.0 | Startcode der Windows-Version | ZPL-2.1 und gemeinfreie Teile | https://www.mingw-w64.org/ |
| libcmini | 0.55, Stand 361deb26 | C-Bibliothek der Atari-Version | LGPL-2.1 | https://github.com/freemint/libcmini |
| libgcc | 16.2 (Amiga, Windows), 13.3 (Atari, Linux) | Rechenroutinen des Compilers | GPL-3.0 mit GCC Runtime Library Exception | https://gcc.gnu.org/ |

### Was jedem Paket beiliegen muss

Die Texte liegen in `lizenzen/`, die GPL in `LICENSE`. Zu jedem Paket gehören die GPL, `CC-BY-SA-4.0.txt` und die Zeile aus dieser Tabelle:

| Paket | Fremde Teile im Programm | Dazu in den Ordner `lizenzen/` |
|---|---|---|
| macOS | SDL3 (fest eingebunden) | `SDL3.txt`, `SDL3-Bestandteile.txt` |
| Windows | SDL3, MinGW-w64, libgcc | `SDL3.txt`, `SDL3-Bestandteile.txt`, `MinGW-w64.txt`, `GCC-exception-3.1.txt` |
| Linux | SDL3 (fest eingebunden), libgcc | `SDL3.txt`, `SDL3-Bestandteile.txt`, `GCC-exception-3.1.txt` |
| Amiga | libnix, libgcc | `GCC-exception-3.1.txt` |
| Atari ST | libcmini, libgcc | `LGPL-2.1.txt`, `GCC-exception-3.1.txt` |

Auf den Disketten selbst ist dafür kein Platz nötig, die Texte liegen im Paket daneben. Welche Teile eingebunden sind, wurde am 26.12.2026 geprüft: Amiga OCS und Atari ST mit der Liste des Linkers, Windows an den eingetragenen Kennungen und Bibliotheken. Die Dateien in SDL3 wurden stichprobenartig durchgesehen, nicht vollständig.

Der Startblock der Amiga-Disketten ist eigener Code (`plattform/amiga/startblock.S`). Der Startblock, den `xdftool` mitbringt, entspricht dem Original von Commodore und wird nicht verwendet.

Hinweis zu libcmini: Die LGPL verlangt, dass man das Programm mit einer geänderten Bibliothek neu erstellen kann. Mit offenem Quellcode ist das erfüllt.

## Kartendaten

Daraus ist die Karte in `daten/karte/` entstanden. Die Rohdaten selbst liegen nicht im Projekt.

| Name | Version | Verwendung | Lizenz | Herkunft |
|---|---|---|---|---|
| ETOPO 2022 | 15 Bogensekunden, Ausschnitt Rhein und Ruhr, sha256:09bcc674… | Höhen und Geländearten | CC0 | https://doi.org/10.25921/fd45-gt74 |
| Natural Earth | Flüsse 1:10 Mio., Welt und Europa, geladen am 24.12.2026 | Rhein, Ruhr, Lippe, Mosel, Ems, Weser, Fulda | gemeinfrei | https://www.naturalearthdata.com/ |

## Im Handbuch enthalten

Die Schriften sind Teil von Typst und werden in die PDFs eingebettet, jeweils nur die benutzten Zeichen. Für Dokumente verlangt die Open Font License keinen beigelegten Lizenztext. Das Handbuch nennt die Schriften trotzdem.

| Name | Verwendung | Lizenz | Herkunft |
|---|---|---|---|
| Libertinus Serif | Text | SIL Open Font License 1.1 | https://github.com/alerque/libertinus |
| DejaVu Sans Mono | Dateinamen | Bitstream-Vera-Lizenz, Ergänzungen gemeinfrei | https://dejavu-fonts.github.io/ |
| New Computer Modern Math | Aufzählungspunkte | GUST Font License | https://ctan.org/pkg/newcomputermodern |

## Nur zum Bauen

Diese Werkzeuge werden nicht mit ausgeliefert.

| Name | Geprüfte Version | Verwendung | Lizenz | Herkunft |
|---|---|---|---|---|
| CMake | 4.5.2 | Build | BSD-3-Clause | https://cmake.org/ |
| amigadev/crosstools | `m68k-amigaos`, sha256:d8e88860… | Docker-Image mit Amiga-Compiler GCC 16.2 | GCC: GPL-3.0-or-later, für das Image selbst keine Angabe gefunden | https://hub.docker.com/r/amigadev/crosstools |
| amitools (`vamos`) | 0.8.1.dev229, im Image enthalten | Amiga-Programme ohne Grafik ausführen | GPL-2.0-or-later | https://github.com/cnvogelg/amitools |
| Ubuntu | 24.04 (AMD64, ARM64) | Grundlage der Images für Atari, Linux und Wine | verschiedene freie Lizenzen | https://hub.docker.com/_/ubuntu |
| m68k-atari-mintelf | GCC 13.3.0, binutils 2.42 | Atari-Compiler | GPL-3.0-or-later | https://launchpad.net/~vriviere/+archive/ubuntu/mintelf |
| Hatari | 2.6.1 | Atari-ST-Emulator | GPL-2.0-or-later | https://www.hatari-emu.org/ |
| EmuTOS | 1.4, bei Hatari enthalten | freies Betriebssystem für Hatari | GPL-2.0-or-later | https://emutos.sourceforge.io/ |
| FS-UAE | 3.2.35 | Amiga-Emulator | GPL-2.0-or-later | https://fs-uae.net/ |
| AROS | Kickstart-Ersatz, bei FS-UAE enthalten | freies Betriebssystem für FS-UAE | AROS Public License 1.1 | https://aros.org/ |
| libmpeg2 | 0.5.1 | wird von FS-UAE benötigt | GPL-2.0-or-later | https://libmpeg2.sourceforge.io/ |
| MinGW-w64 | 14.0.0, GCC 16.2.0 | Compiler für die Windows-Version | GCC: GPL-3.0-or-later | https://www.mingw-w64.org/ |
| Wine | 9.0 (Ubuntu-Paket) | Windows-Version ohne Windows testen | LGPL-2.1-or-later | https://www.winehq.org/ |
| Typst | 0.15.1 | setzt das Handbuch | Apache-2.0 | https://typst.app/ |
