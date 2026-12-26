# Dampf & Telegraf: Rhein und Ruhr

*[English below](#steam--telegraph-rhine-and-ruhr)*

Eine freie Eisenbahn-Wirtschaftssimulation für macOS, Windows, Linux, Amiga und Atari ST. Du baust ab 1838 Strecken zwischen Rhein und Ruhr, fährst Kohle, Stahl und Reisende und hältst dich an der Börse gegen bis zu drei Konkurrenten. Preise kennst du nur so schnell, wie Nachrichten reisen: Darum geht es beim Telegrafen.

![Der Beginn am 1. Januar 1838](docs/bilder/start-de.png)

## Spielen

Fertige Pakete und das Handbuch als PDF liegen unter [Releases](https://github.com/sjunger/Retrogame_Dampf_und_Telegraf/releases).

| Für | Voraussetzung |
|---|---|
| Mac | macOS 12 oder neuer, Apple-Chip oder Intel |
| Windows | Windows 10 oder 11, 64 Bit |
| Linux | ab Ubuntu 24.04 oder Debian 13, AMD64 oder ARM64 |
| Amiga | Amiga 500 mit 1 MB (32 Farben) oder Amiga 1200 (256 Farben) |
| Atari ST | 1 MB, Farb- oder Schwarzweiß-Monitor |

Version 0.9 ist eine Testversion. Windows, Linux, Amiga und Atari ST sind automatisch oder im Emulator geprüft, aber noch nicht auf echten Geräten. Fehler bitte unter [Issues](https://github.com/sjunger/Retrogame_Dampf_und_Telegraf/issues) melden: mit Gerät, Version und dem, was du zuletzt getan hast.

## Selbst bauen

Auf dem Mac, für macOS:

```bash
brew install cmake sdl3
```

```bash
cmake --workflow --preset desktop
```

```bash
./bau/desktop/eb_spiel
```

Alles Weitere, auch die anderen Versionen, steht in [docs/entwicklung.md](docs/entwicklung.md). Der Spielkern ist reines C99 und rechnet auf allen Geräten gleich, vom Atari ST bis zum Mac.

## Mitwirkende

- Stefan Junger: Idee, Entscheidungen, Spieltests
- Claude (KI von Anthropic, mit Claude Code): Programm, Grafik, Ton, Texte und Handbuch

## Lizenz

Copyright 2026 Stefan Junger

| Teil | Lizenz | Ordner |
|---|---|---|
| Programm | [GPL-3.0-or-later](LICENSE) | `kern/`, `oberflaeche/`, `plattform/`, `werkzeuge/`, `tests/`, der Programmcode in `grafik/`, `ton/` und `handbuch/`, `bauen.sh` und die Dateien zum Bauen |
| Grafik, Ton, Texte, Handbuch | [CC BY-SA 4.0](lizenzen/CC-BY-SA-4.0.txt) | `daten/`, `docs/`, `webseite/`, der Text in `handbuch/` und die Bilder und Töne, die das Programm erzeugt |

Fremde Bestandteile stehen in [DRITTANBIETER.md](DRITTANBIETER.md).

---

# Steam & Telegraph: Rhine and Ruhr

A free railway business simulation for macOS, Windows, Linux, Amiga and Atari ST. Starting in 1838, you build lines between the Rhine and the Ruhr, carry coal, steel and passengers, and hold your own on the stock exchange against up to three rivals. You learn prices only as fast as news travels: that is what the telegraph is for.

![Buying a locomotive](docs/bilder/kauf-en.png)

**Play:** Packages and the PDF manual are under [Releases](https://github.com/sjunger/Retrogame_Dampf_und_Telegraf/releases). The game is in English and German, press `L` to switch. The packages use the German name of the game for files and folders.

**Requires:** macOS 12, Windows 10 (64-bit), Ubuntu 24.04 or Debian 13 or later; an Amiga 500 with 1 MB, an Amiga 1200, or an Atari ST with 1 MB.

**Test version:** Windows, Linux, Amiga and Atari ST have been tested automatically or in an emulator, but not on real machines yet. Please report bugs under [Issues](https://github.com/sjunger/Retrogame_Dampf_und_Telegraf/issues), in English or German.

**Build:** see the commands above. The [developer documentation](docs/entwicklung.md), comments and identifiers are in German.

**Credits:** Stefan Junger (idea, decisions, play-testing), Claude, an AI by Anthropic, using Claude Code (program, graphics, sound, texts and manual).

**Licence:** Copyright 2026 Stefan Junger. Program: GPL-3.0-or-later. Graphics, sound, texts and manual: CC BY-SA 4.0. Third-party parts: [DRITTANBIETER.md](DRITTANBIETER.md).
