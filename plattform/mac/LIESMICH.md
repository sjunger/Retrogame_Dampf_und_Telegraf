Vorlagen für die Mac-App und das Paket. Das Programm selbst ist das aus `../sdl/`.

- `Info.plist.in`: Beschreibung der App für macOS. Name, Version und Kennung kommen aus `daten/projekt.txt`
- `InfoPlist.strings.in`: Name der App je Sprache
- `liesmich.txt.in`: Anleitung im Paket, beide Sprachen in einer Datei

CMake füllt sie im Bau `mac` aus, `./bauen.sh mac` setzt daraus die App und das Paket zusammen. Das Symbol zeichnet `werkzeuge/programmsymbol.c`.
