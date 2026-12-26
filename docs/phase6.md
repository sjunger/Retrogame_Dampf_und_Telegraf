# Phase 6: Veröffentlichung

## Aufgabe 1: Rechtliches und Quellen (26.12.2026)

### Lizenztexte

- `LICENSE`: GNU GPL, Version 3, für das Programm („oder neuer“ steht in `README.md`)
- `lizenzen/CC-BY-SA-4.0.txt`: für Grafik, Ton, Texte und Handbuch
- `lizenzen/` enthält außerdem die Texte der fremden Bestandteile

Welcher Ordner unter welcher Lizenz steht, sagt `README.md`. Was jedem Paket beiliegen muss, sagt die Tabelle in `DRITTANBIETER.md`. Aufgabe 3 bis 5 richten sich danach.

### Fremder Startcode auf den Amiga-Disketten

Der Startblock, den `xdftool` auf eine Diskette schreibt, entspricht dem Original von Commodore. Eine Erlaubnis zum Weitergeben ist nicht bekannt. Alle Disketten bekommen deshalb jetzt einen eigenen Startblock (`plattform/amiga/startblock.S`). Er tut dasselbe, denn das Betriebssystem gibt vor, was er liefern muss, ist aber eigens geschrieben und anders aufgebaut.

Geprüft im Emulator mit AROS auf Amiga 500 und Amiga 1200. Mit einem echten Kickstart ist er noch nicht gelaufen, das zeigt erst der Test auf echten Geräten.

Nebenbei behoben: Die Amiga-Tests brachen mehrmals ab, weil der Container neue Dateien im gemeinsamen Ordner zu spät sah. Diskettenabbilder für die Bedienungstests und das Auslesen von Disketten gehen jetzt direkt durch die Leitung (`amiga_spielen`, `xdf_liste` und `xdf_lesen` in `bauen.sh`).

Bestanden sind danach `./bauen.sh amiga`, `./bauen.sh probe` (Amiga 1200 mit 32 Farben im zweiten Versuch, bekannter Hänger, siehe `docs/phase5b.md`) und die 30 Tests am Desktop. Der Dauerlauf bis 1914 ist mit dem neuen Startblock nicht wiederholt.

### Kapitel Geschichte

Die beiden offenen Stellen sind im Wortlaut nachgelesen und stimmen, siehe `docs/phase4-quellen.md`. Am Kapitel war nichts zu ändern.

## Aufgabe 3: Mac-Paket (26.12.2026)

`./bauen.sh mac` baut `bau/pakete/dampf-und-telegraf-0.9-macos.dmg` (rund 4,5 MB). Darin liegen die App, ein Verweis auf den Programme-Ordner, das Handbuch in beiden Sprachen, eine Anleitung zum ersten Öffnen und die Lizenzen.

| | vorher | jetzt |
|---|---|---|
| SDL3 | musste mit Homebrew installiert sein | steckt im Programm |
| Prozessor | nur Apple-Chip | Apple-Chip und Intel |
| macOS | ab 27.3 | ab 12 |
| Aussehen | Programmdatei ohne Symbol | App mit Symbol, Name je nach Sprache des Macs |

Älter als macOS 12 lässt das heutige Xcode nicht zu. Das Symbol ist das Erkennungsbild vom Blog, vergrößert auf 1024 Punkte. Die Version steht jetzt auf 0.9.

SDL3 wird aus dem Quelltext gebaut, der schon für die Linux-Versionen geladen war. `bauen.sh` prüft seine Prüfsumme und lädt ihn nur, wenn er fehlt.

### Geprüft

- Alle 31 Tests mit dem Teil für Apple-Chips
- Mit dem Teil für Intel, über Rosetta: gleiche Prüfsummen, Texte, Ansicht, Ton, ein ganzes Szenario bis 1914
- Selbsttest der fertigen App mit beiden Teilen, ohne sichtbares Fenster
- App aus dem Paket kopiert und mit beiden Teilen gestartet, mit einem eigenen Ordner für Spielstände. Sie läuft und wartet im Menü auf Eingaben. Das Fenster selbst wurde dabei nicht angesehen
- Das Programm braucht nur Bibliotheken, die jeder Mac mitbringt. Es steht kein Ordner des Rechners darin, auf dem es entstand

### Nicht geprüft

- Aussehen von App, Symbol und Paketfenster auf dem Bildschirm
- Ältere Versionen von macOS, das Paket nennt nur die Mindestversion
- Ein echter Mac mit Intel-Prozessor
- Der erste Start nach einem Download aus dem Netz. macOS weist die App ab, bis man sie freigibt, das bestätigt `spctl`. Die Anleitung dazu folgt der Beschreibung von Apple

### Selbst prüfen

1. `bau/pakete/dampf-und-telegraf-0.9-macos.dmg` doppelklicken. Ein Fenster zeigt App, Programme-Ordner, Handbuch, Anleitung und Lizenzen.
2. App auf `Applications` ziehen und dort starten. Auf diesem Mac kommt vermutlich keine Warnung, denn das Paket wurde nicht heruntergeladen.
3. Im Dock steht das Symbol mit der grünen Lok, und deine bisherigen Spielstände sind da.

## Aufgabe 4: Windows- und Linux-Pakete (26.12.2026)

| Paket in `bau/pakete/` | Für | Größe |
|---|---|---|
| `dampf-und-telegraf-0.9-windows.zip` | Windows 10 und 11, 64 Bit | 3,5 MB |
| `dampf-und-telegraf-0.9-linux-amd64.tar.gz` | Linux-PCs ab Ubuntu 24.04, Debian 13 | 3,1 MB |
| `dampf-und-telegraf-0.9-linux-arm64.tar.gz` | ARM-Rechner mit 64 Bit, gleiche Systeme | 2,9 MB |

Jedes enthält das Spiel mit Symbol, das Handbuch in beiden Sprachen, eine Anleitung und die Lizenzen. Installiert wird nichts: auspacken und starten. Unter Linux trägt `menue-eintrag.sh` das Spiel auf Wunsch ins Menü ein.

Windows zeigt beim ersten Start vermutlich eine Warnung, weil das Spiel nicht signiert ist. Die Anleitung erklärt sie.

### Geprüft

- Jedes Paket ausgepackt und das Spiel daraus im Selbsttest laufen lassen: Windows in Wine, Linux in Ubuntu 24.04, auch aus einem Ordner mit Leerzeichen im Namen
- Tests und Prüfsummen beider Versionen wie bisher
- Linux braucht nur die Grundbibliothek des Systems (glibc 2.38 oder neuer). Fenster und Ton sucht das Spiel beim Start
- Eintragen ins Menü und Austragen legen die richtigen Dateien an und entfernen sie wieder
- Kein Ordner und kein Benutzername dieses Rechners in den Programmen und Archiven

### Nicht geprüft

- **Beide Versionen mit sichtbarem Fenster auf echten Rechnern.** Bis dahin ist die Aufgabe nicht abgenommen.
- Echtes Windows, auch die Warnung beim ersten Start
- Linux mit Wayland oder X11, Grafiktreiber, Ton

## Beiname (26.12.2026)

Das Spiel heißt jetzt „Dampf & Telegraf: Rhein und Ruhr“, englisch „Steam & Telegraph: Rhine and Ruhr“. Der Beiname steht im Startbild, im Titel des Fensters und des Menüs und auf dem Handbuch. Die Namen von Dateien, Ordnern und Disketten bleiben, sonst fände das Spiel ältere Spielstände nicht mehr.

## Aufgabe 5: Amiga- und Atari-Pakete (26.12.2026)

| Paket in `bau/pakete/` | Für |
|---|---|
| `dampf-und-telegraf-0.9-amiga-ocs.zip` | Amiga 500 oder neuer, 1 MB, 32 Farben |
| `dampf-und-telegraf-0.9-amiga-aga.zip` | Amiga 1200 oder 4000, 2 MB Chip-RAM, 256 Farben |
| `dampf-und-telegraf-0.9-atari-st.zip` | Atari ST, 1 MB, Farb- oder Schwarzweiß-Monitor |

Jedes enthält die Diskette als Abbild, im Ordner `Festplatte` alles für den Start von der Festplatte, das Handbuch, eine Kurzanleitung in beiden Sprachen und die Lizenzen. Die Diskette ist Byte für Byte die, mit der die Prüfungen im Emulator gelaufen sind.

Von der Festplatte ist im Emulator nur die Fassung mit 256 Farben geprüft. Auf echten Geräten ist keines der drei Pakete gelaufen.

## Aufgabe 6: Handbuch (26.12.2026)

Kapitel 2 beschreibt die Pakete und den Start von der Festplatte, der Anhang nennt Copyright, Lizenz und Quellcode. Auf der Titelseite steht „Version 0.9“ statt „Entwurf“. Copyright und Projektadresse stehen nur in `daten/projekt.txt`, von dort kommen sie in Handbuch, Pakete und Projektseite.

## Aufgabe 7: Projektseite (26.12.2026)

`docs/index.html` (Deutsch) und `docs/en.html` (Englisch), geschrieben von `./bauen.sh webseite` aus den Vorlagen in `webseite/`. Sie liegen in `docs/`, weil GitHub Pages sie von dort direkt zeigen kann. Die Seiten kommen ohne Cookies, Programmcode und fremde Server aus. Angesehen am Mac in Breite für Rechner und Telefon.

## Aufgabe 8: Quellcode (26.12.2026)

`./bauen.sh quellcode` legt in `bau/quellcode/` die Fassung zum Veröffentlichen an: alle Dateien des letzten Commits ohne interne Notizen, als neues Repository mit einem einzigen Commit und einer anonymen E-Mail-Adresse. Das Werkzeug bricht ab, wenn es private Angaben oder tote Verweise findet. Wie man das Spiel baut, steht in `README.md` und ausführlich in `docs/entwicklung.md`.

## Aufgabe 9: Abnahme (26.12.2026)

`./bauen.sh paket` baut und prüft alle sieben Versionen und legt nach `bau/pakete/`: sieben Pakete, beide Handbücher und `SHA256SUMS.txt`.

### Geprüft

- Die öffentliche Fassung des Quellcodes aus einem frischen Klon in einem leeren Ordner gebaut: alle Pakete entstehen, alle Tests bestehen. Vorhanden waren dort nur die installierten Werkzeuge, die Compiler in Docker und zwei schon geladene SDL3-Archive
- Die Spielprogramme für Amiga und Atari ST aus dem Klon sind Byte für Byte dieselben wie die aus dem Projektordner
- Alle Versionen rechnen dieselben Prüfsummen wie bisher
- Beim zweiten Bau zählte die Liste der Prüfsummen sich selbst mit. Behoben, der Schritt danach zwanzigmal wiederholt

### Nicht geprüft

- Echte Geräte: Windows, Linux, Amiga, Atari ST
- Ein Mac, auf dem noch keine Werkzeuge installiert sind, und das erste Laden von Docker-Images und SDL3
- Die Warnung von macOS nach dem Herunterladen
- Alle Verweise der Projektseite auf GitHub, denn die Ziele gibt es erst nach dem Hochladen
