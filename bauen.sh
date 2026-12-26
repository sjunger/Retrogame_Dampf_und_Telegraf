#!/bin/sh
# Baut und prüft eine Version:
#   ./bauen.sh desktop | linux-amd64 | linux-arm64 | windows | amiga | atari | alle
# Baut und prüft alle und rechnet danach 50 Spieljahre: ./bauen.sh abnahme
# Misst das ganze Spiel auf Amiga und Atari ST samt Diskette: ./bauen.sh probe
# Spielt das Szenario auf Amiga 500, Amiga 1200 und Atari ST bis 1914: ./bauen.sh dauerlauf
# Baut das Paket für den Mac, für Apple-Chips und Intel: ./bauen.sh mac
# Baut nur die Pakete für Windows oder Linux: ./bauen.sh paket-windows | paket-linux
# Baut alles für die Veröffentlichung nach bau/pakete/: ./bauen.sh paket
# Schreibt die Projektseite nach docs/: ./bauen.sh webseite
# Legt die Fassung des Quellcodes zum Hochladen an: ./bauen.sh quellcode
# Startet die Version für alte Geräte im Emulator:
#   ./bauen.sh zeigen a500 | a1200 | aga | aga-diskette | st | st-sw
# Spielstände zwischen Diskette oder Festplatte und Desktop kopieren:
#   ./bauen.sh austausch st | amiga | aga | aga-diskette | ABBILD | ORDNER   zeigen | holen PLATZ | bringen PLATZ
set -eu
cd "$(dirname "$0")"

AMIGA_IMAGE="amigadev/crosstools@sha256:d8e88860061b6acdf5262e372e576b494e072a39cea139b333ce571895a01ea4"
ATARI_IMAGE="eb-atari:1"
WINE_IMAGE="eb-wine:1"
SDL_VERSION="3.4.22"
SDL_WINDOWS="https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL3-devel-$SDL_VERSION-mingw.tar.gz"
SDL_QUELLE="https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL3-$SDL_VERSION.tar.gz"
SDL_QUELLE_SHA256="60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"
SDL_WINDOWS_SHA256="ae41d22d9ce52214e9d691415caaa1205d9e3eedd0a903a87b0202dba73975c0"
REFERENZ="tests/referenz/pruefsumme.txt"

abbruch() {
    echo "FEHLER: $*" >&2
    exit 1
}

docker_pruefen() {
    docker info >/dev/null 2>&1 || abbruch "Docker läuft nicht. Bitte Docker starten."
}

# Startet einen Befehl im Container, ohne Netz und mit den Rechten des Aufrufers
im_container() {
    docker run --rm --network none --user "$(id -u):$(id -g)" --env HOME=/tmp \
        --volume "$PWD:/projekt" --workdir /projekt "$@"
}

vergleichen() { # Name, Datei mit der Ausgabe
    if cmp -s "$2" "$REFERENZ"; then
        echo "$1: Prüfsummen gleich ($(tail -1 "$2"))"
    else
        diff "$REFERENZ" "$2" || true
        abbruch "$1: Prüfsummen weichen von der Referenz ab"
    fi
}

# Rechenzeit der Simulation, laut Bericht zu Phase 0 höchstens 20 ms je Tick
TICK_GRENZE="${EB_TICK_GRENZE:-20000}"
tick_pruefen() { # Name, Datei mit den Messwerten
    zeit=$(sed -n 's/^Simulation: \([0-9]*\) Mikrosekunden je Tick$/\1/p' "$2")
    [ -n "$zeit" ] || abbruch "$1: Rechenzeit je Tick fehlt in $2"
    [ "$zeit" -le "$TICK_GRENZE" ] \
        || abbruch "$1: $zeit Mikrosekunden je Tick, erlaubt sind $TICK_GRENZE"
    echo "Messung $1: $zeit Mikrosekunden je Tick, erlaubt sind $TICK_GRENZE"
    # Die Wegsuche der Gegner untersucht nebenher ein Feld je Tick
    suche=$(sed -n 's/^Wegsuche: \([0-9]*\) Mikrosekunden je Feld.*/\1/p' "$2")
    [ -n "$suche" ] || abbruch "$1: Rechenzeit der Wegsuche fehlt in $2"
    [ $((zeit + suche)) -le "$TICK_GRENZE" ] \
        || abbruch "$1: mit Wegsuche $((zeit + suche)) Mikrosekunden je Tick, erlaubt sind $TICK_GRENZE"
    echo "Messung $1: mit Wegsuche $((zeit + suche)) Mikrosekunden je Tick"
    # Ein Gegner, der plant, sucht und baut, neben 60 fahrenden Zügen
    gegner=$(sed -n 's/^Mit Gegner: \([0-9]*\) Mikrosekunden je Tick.*/\1/p' "$2")
    [ -n "$gegner" ] || abbruch "$1: Rechenzeit mit Gegner fehlt in $2"
    [ "$gegner" -le "$TICK_GRENZE" ] \
        || abbruch "$1: mit Gegner $gegner Mikrosekunden je Tick, erlaubt sind $TICK_GRENZE"
    echo "Messung $1: mit Gegner $gegner Mikrosekunden je Tick"
}

# Findet die Wegsuche dieselben Wege wie auf allen anderen Versionen?
wege_pruefen() { # Name, Datei mit den Messwerten
    grep -q '^Wegsuche: .*Wege: in Ordnung' "$2" || abbruch "$1: Wegsuche findet andere Wege, siehe $2"
}

# Texte und Schrift auf diesem Rechner umwandeln. "alle" erledigt das vorab.
daten() {
    [ -n "${EB_DATEN_FERTIG:-}" ] || cmake --workflow --preset daten
}

texttest_pruefen() { # Name, Datei mit der Ausgabe
    if grep -aq 'texttest ok' "$2" && ! grep -aq 'FEHLER' "$2"; then
        echo "$1: Texttest in Ordnung"
    else
        grep -a 'FEHLER' "$2" || true
        abbruch "$1: Texttest fehlgeschlagen, siehe $2"
    fi
}

desktop() {
    cmake --workflow --preset desktop
}

# Baut ein Image aus werkzeuge/docker, falls es noch fehlt
image_bereitstellen() { # Name, Plattform, Vorlage
    docker image inspect "$1" >/dev/null 2>&1 \
        || docker build --platform "$2" -t "$1" -f "werkzeuge/docker/$3.Dockerfile" werkzeuge/docker
}

linux() { # amd64 oder arm64
    docker_pruefen
    image_bereitstellen "eb-linux-$1:1" "linux/$1" linux
    im_container --platform "linux/$1" "eb-linux-$1:1" cmake --workflow --preset "linux-$1"
    im_container --platform "linux/$1" "eb-linux-$1:1" \
        "bau/linux-$1/pruefsumme" > "bau/linux-$1/pruefsumme.txt"
    vergleichen "Linux $1" "bau/linux-$1/pruefsumme.txt"
}

# SDL3 für den Mac einmalig aus dem Quelltext bauen: fest eingebunden, für beide
# Prozessoren und auch für ältere Versionen von macOS
MAC_AB="12.0"
sdl_mac_bauen() {
    ziel="bau/fremd/SDL3-mac"
    [ "$(cat "$ziel/fertig" 2>/dev/null)" != "$SDL_VERSION $MAC_AB" ] || return 0
    echo "SDL3 $SDL_VERSION wird für den Mac gebaut, einmalig etwa eine Minute"
    archiv="bau/fremd/SDL3-$SDL_VERSION.tar.gz"
    mkdir -p bau/fremd/SDL3-quelle
    [ -f "$archiv" ] || curl -fsSL -o "$archiv" "$SDL_QUELLE"
    echo "$SDL_QUELLE_SHA256  $archiv" | shasum -a 256 -c - >/dev/null \
        || abbruch "SDL3: Prüfsumme von $archiv stimmt nicht"
    tar xzf "$archiv" -C bau/fremd/SDL3-quelle --strip-components=1
    # Ohne prefix-map stünde der Ordner dieses Rechners im Programm
    {
        cmake --fresh -S bau/fremd/SDL3-quelle -B bau/fremd/SDL3-mac-bau -DCMAKE_BUILD_TYPE=Release \
            "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" "-DCMAKE_OSX_DEPLOYMENT_TARGET=$MAC_AB" \
            "-DCMAKE_C_FLAGS=-ffile-prefix-map=$PWD/=" "-DCMAKE_OBJC_FLAGS=-ffile-prefix-map=$PWD/=" \
            -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF "-DCMAKE_INSTALL_PREFIX=$PWD/$ziel" \
            && cmake --build bau/fremd/SDL3-mac-bau -j "$(sysctl -n hw.ncpu)" \
            && cmake --install bau/fremd/SDL3-mac-bau
    } > bau/fremd/mac-sdl.log 2>&1 || abbruch "SDL3 lässt sich nicht bauen, siehe bau/fremd/mac-sdl.log"
    echo "$SDL_VERSION $MAC_AB" > "$ziel/fertig"
}

# Dieselben Prüfungen mit dem Teil für Intel, auf Apple-Chips über Rosetta
mac_intel_pruefen() {
    if ! arch -x86_64 /usr/bin/true 2>/dev/null; then
        echo "ACHTUNG: Der Teil für Intel bleibt ungeprüft, Rosetta fehlt"
        return 0
    fi
    arch -x86_64 bau/mac/pruefsumme > bau/mac/pruefsumme-intel.txt
    vergleichen "macOS Intel" bau/mac/pruefsumme-intel.txt
    for test in "test_text" "test_ansicht" "test_ton" "test_durchspielen 2 0"; do
        # Absichtlich ohne Anführungszeichen: Programm und Angaben
        arch -x86_64 bau/mac/$test > bau/mac/test-intel.txt 2>&1 \
            || abbruch "macOS Intel: $test fehlgeschlagen, siehe bau/mac/test-intel.txt"
    done
    echo "macOS Intel: Tests in Ordnung"
}

# Die fertige App prüfen, bevor sie ins Paket kommt
mac_pruefen() { # App
    programm="$1/Contents/MacOS/eb_spiel"
    plutil -lint -s "$1/Contents/Info.plist" || abbruch "macOS: Info.plist ist fehlerhaft"
    codesign --verify --deep --strict "$1" || abbruch "macOS: Signatur ist ungültig"
    for teil in arm64 x86_64; do
        lipo "$programm" -verify_arch $teil || abbruch "macOS: Der Teil für $teil fehlt"
        ab=$(vtool -arch $teil -show-build "$programm" | sed -n 's/^ *minos //p')
        [ "$ab" = "$MAC_AB" ] || abbruch "macOS: $teil läuft erst ab $ab statt $MAC_AB"
    done
    # Nur Bibliotheken, die jeder Mac mitbringt
    fremd=$(otool -L "$programm" | grep '^	' | grep -v '^	/usr/lib/\|^	/System/Library/' || true)
    [ -z "$fremd" ] || abbruch "macOS: Das Programm braucht fremde Bibliotheken:$fremd"
    ! strings -a "$programm" | grep -q "$HOME" || abbruch "macOS: Im Programm steht ein Ordner dieses Rechners"
    # Der Selbsttest schreibt in die App, deshalb mit einer Kopie
    rm -rf bau/mac/probe.app
    ditto "$1" bau/mac/probe.app
    for teil in arm64 x86_64; do
        arch -$teil /usr/bin/true 2>/dev/null || continue
        SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software \
            arch -$teil bau/mac/probe.app/Contents/MacOS/eb_spiel --selbsttest \
            || abbruch "macOS: Selbsttest der App fehlgeschlagen ($teil)"
    done
    rm -rf bau/mac/probe.app
}

mac() {
    [ "$(uname)" = Darwin ] || abbruch "Das Paket für den Mac entsteht nur auf einem Mac."
    command -v typst >/dev/null || abbruch "Typst fehlt, ohne Handbuch gibt es kein Paket."
    sdl_mac_bauen
    cmake --workflow --preset mac
    mac_intel_pruefen
    name=$(sed -n 's/^name_de = //p' daten/projekt.txt)
    name_en=$(sed -n 's/^name_en = //p' daten/projekt.txt)
    version=$(sed -n 's/^version = //p' daten/projekt.txt)
    kennung=$(sed -n 's/^kennung = //p' daten/projekt.txt)
    inhalt="bau/mac/paket"
    app="$inhalt/$name.app"
    rm -rf bau/mac/paket bau/mac/symbol.iconset
    mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$inhalt/Lizenzen" bau/mac/symbol.iconset

    # Symbol in allen Größen, die macOS kennt
    bau/mac/programmsymbol mac bau/mac/symbol.png || abbruch "Das Symbol lässt sich nicht zeichnen"
    for groesse in 16 32 128 256 512; do
        doppelt=$((2 * groesse))
        sips -z $groesse $groesse bau/mac/symbol.png \
            --out bau/mac/symbol.iconset/icon_${groesse}x$groesse.png >/dev/null
        sips -z $doppelt $doppelt bau/mac/symbol.png \
            --out bau/mac/symbol.iconset/icon_${groesse}x$groesse@2x.png >/dev/null
    done
    iconutil -c icns bau/mac/symbol.iconset -o "$app/Contents/Resources/symbol.icns"

    cp bau/mac/mac/Info.plist "$app/Contents/"
    cp -R bau/mac/mac/de.lproj bau/mac/mac/en.lproj "$app/Contents/Resources/"
    cp bau/mac/eb_spiel "$app/Contents/MacOS/"
    strip -x "$app/Contents/MacOS/eb_spiel"
    # Ohne Zertifikat, also ohne Namen. Apple-Chips starten nur Signiertes
    codesign --force --sign - "$app"
    mac_pruefen "$app"

    cp bau/mac/mac/liesmich.txt "$inhalt/Zuerst lesen - Read me first.txt"
    cp bau/mac/handbuch/handbuch-de.pdf "$inhalt/Handbuch.pdf"
    cp bau/mac/handbuch/handbuch-en.pdf "$inhalt/Manual.pdf"
    cp LICENSE "$inhalt/Lizenzen/GPL-3.0.txt"
    cp lizenzen/CC-BY-SA-4.0.txt lizenzen/SDL3.txt lizenzen/SDL3-Bestandteile.txt "$inhalt/Lizenzen/"
    ln -s /Applications "$inhalt/Applications"
    mkdir -p bau/pakete
    paket="bau/pakete/$kennung-$version-macos.dmg"
    hdiutil create -quiet -ov -fs HFS+ -format UDZO -volname "$name / $name_en" -srcfolder "$inhalt" "$paket" \
        || abbruch "Das Paket lässt sich nicht schreiben"
    hdiutil verify -quiet "$paket" || abbruch "Das Paket ist beschädigt"
    echo "Mac-Paket: $paket, ab macOS $MAC_AB, für Apple-Chips und Intel"
}

# --- Projektseite und Quellcode ---

webseite() {
    [ -f bau/desktop/handbuch/startbild-de.png ] || desktop
    for seite in index.html en.html; do
        cmake "-DVORLAGE=$PWD/webseite/$seite.in" "-DZIEL=$PWD/docs/$seite" -P werkzeuge/ausfuellen.cmake
    done
    cp webseite/stil.css docs/
    touch docs/.nojekyll
    # sips packt die Bilder, die Werkzeuge schreiben sie ungepackt
    for sprache in de en; do
        for bild in startbild start netz fahrt kauf zeitung boerse aga amiga atari atari-sw; do
            sips -s format png "bau/desktop/handbuch/$bild-$sprache.png" \
                --out "docs/bilder/$bild-$sprache.png" >/dev/null || abbruch "Bild $bild-$sprache fehlt"
        done
    done
    sips -s format png "bau/desktop/handbuch/titel.png" --out docs/bilder/titel.png >/dev/null
    bau/desktop/programmsymbol linux 128 bau/symbol.png
    sips -s format png bau/symbol.png --out docs/bilder/symbol.png >/dev/null
    echo "Projektseite: docs/index.html und docs/en.html"
}

quellcode() {
    python3 -I werkzeuge/quellcode.py bau/quellcode || abbruch "Der Quellcode ist noch nicht bereit"
}

# --- Pakete für Windows und Linux ---

angabe() { # Name in daten/projekt.txt
    sed -n "s/^$1 = //p" daten/projekt.txt
}

# Handbuch und Lizenzen, die jedem dieser Pakete beiliegen
beilagen() { # Ordner, fremde Lizenztexte ...
    beilagen_ziel=$1
    shift
    mkdir -p "$beilagen_ziel/Lizenzen"
    cp bau/desktop/handbuch/handbuch-de.pdf "$beilagen_ziel/Handbuch.pdf"
    cp bau/desktop/handbuch/handbuch-en.pdf "$beilagen_ziel/Manual.pdf"
    cp LICENSE "$beilagen_ziel/Lizenzen/GPL-3.0.txt"
    for text in CC-BY-SA-4.0 GCC-exception-3.1 "$@"; do
        cp "lizenzen/$text.txt" "$beilagen_ziel/Lizenzen/"
    done
}

# Steht etwas über diesen Rechner im Programm?
privates_pruefen() { # Name, Programm
    ! strings -a "$2" | grep -q "$HOME" || abbruch "$1: Im Programm steht ein Ordner dieses Rechners"
}

handbuch_fuer_pakete() {
    command -v typst >/dev/null || abbruch "Typst fehlt, ohne Handbuch gibt es kein Paket."
    [ -n "${EB_DATEN_FERTIG:-}" ] || desktop
}

# Zeilenenden und Kennung für UTF-8, wie sie jeder Editor unter Windows versteht
texte_fuer_windows() { # Ordner
    find "$1" -name '*.txt' | while read -r text; do
        awk 'NR == 1 { printf "\357\273\277" } { sub(/\r$/, ""); printf "%s\r\n", $0 }' "$text" > bau/text.tmp
        mv bau/text.tmp "$text"
    done
}

zip_packen() { # Ordner, darin zu packen, Paket
    rm -f "$3"
    (cd "$1" && zip -q -r -X "$OLDPWD/$3" "$2") || abbruch "$3 lässt sich nicht schreiben"
}

# Amiga und Atari ST: Diskette, Ordner für die Festplatte und Anleitung. Ausgepackt wird
# meist auf einem PC, deshalb als ZIP und mit Texten für Windows
alt_packen() { # ocs, aga oder st
    name=$(angabe name_de)
    kennung=$(angabe kennung)
    rm -rf bau/alt-packen
    case "$1" in
        ocs) system=amiga-ocs; gebaut=bau/amiga/spiel-ocs.adf; farben=32
             geraet_de="Amiga 500 oder neuer mit 1 MB Speicher."
             geraet_en="an Amiga 500 or later with 1 MB of memory." ;;
        aga) system=amiga-aga; gebaut=bau/amiga/spiel-aga.adf; farben=256
             geraet_de="Amiga 1200 oder 4000 (AGA) mit 2 MB Chip-RAM."
             geraet_en="an Amiga 1200 or 4000 (AGA) with 2 MB of chip RAM." ;;
        *) system=atari-st; gebaut=bau/atari/spiel.st; farben=; geraet_de=; geraet_en= ;;
    esac
    [ -f "$gebaut" ] || abbruch "$gebaut fehlt, bitte zuerst ./bauen.sh alle ausführen"
    ordner="$kennung-$(angabe version)-$system"
    ziel="bau/alt-packen/$ordner"
    mkdir -p "$ziel/Festplatte" bau/pakete
    cp "$gebaut" "$ziel/"
    if [ "$1" = st ]; then
        vorlage=plattform/atari/liesmich.txt.in
        mkdir "$ziel/Festplatte/SPIEL"
        cp bau/atari/SPIEL.PRG bau/atari/TEXTE_DE.DAT bau/atari/TEXTE_EN.DAT bau/atari/TITEL.BLD \
            bau/atari/TITEL_SW.BLD "$ziel/Festplatte/SPIEL/"
        beilagen "$ziel" LGPL-2.1
    else
        vorlage=plattform/amiga/liesmich.txt.in
        if [ "$1" = aga ]; then
            aga_kopieren "$ziel/Festplatte/$name"
        else
            ocs_kopieren "$ziel/Festplatte/$name"
        fi
        cp bau/amiga/Ordner.info "$ziel/Festplatte/$name.info"
        beilagen "$ziel"
    fi
    cmake "-DVORLAGE=$PWD/$vorlage" "-DZIEL=$PWD/$ziel/Zuerst lesen - Read me first.txt" \
        "-DDISKETTE=$(basename "$gebaut")" "-DFARBEN=$farben" "-DGERAET_DE=$geraet_de" \
        "-DGERAET_EN=$geraet_en" -P werkzeuge/ausfuellen.cmake
    texte_fuer_windows "$ziel"
    paket="bau/pakete/$ordner.zip"
    zip_packen bau/alt-packen "$ordner" "$paket"
    # Auspacken und vergleichen: Die Diskette muss die geprüfte sein
    rm -rf bau/alt-probe
    mkdir bau/alt-probe
    unzip -q "$paket" -d bau/alt-probe
    cmp "bau/alt-probe/$ordner/$(basename "$gebaut")" "$gebaut" \
        && diff -r "bau/alt-probe/$ordner" "$ziel" || abbruch "$paket ist beschädigt"
    echo "Paket: $paket"
}

# Alle Pakete, beide Handbücher und eine Liste mit Prüfsummen
paket() {
    command -v typst >/dev/null || abbruch "Typst fehlt, ohne Handbuch gibt es kein Paket."
    alle
    export EB_DATEN_FERTIG=1
    rm -rf bau/pakete
    mkdir -p bau/pakete
    mac > bau/mac.log 2>&1 & macbau=$!
    windows_packen
    linux_packen amd64
    linux_packen arm64
    alt_packen ocs
    alt_packen aga
    alt_packen st
    wait "$macbau" || abbruch "Das Mac-Paket ist nicht fertig geworden, siehe bau/mac.log"
    anfang="bau/pakete/$(angabe kennung)-$(angabe version)"
    cp bau/desktop/handbuch/handbuch-de.pdf "$anfang-handbuch-de.pdf"
    cp bau/desktop/handbuch/handbuch-en.pdf "$anfang-manual-en.pdf"
    # Nur die Pakete: Die Liste selbst entsteht schon, während die Namen gesucht werden
    (cd bau/pakete && shasum -a 256 "$kennung"-* > SHA256SUMS.txt \
        && shasum -a 256 -c SHA256SUMS.txt) || abbruch "Die Prüfsummen stimmen nicht"
    anzahl=$(find bau/pakete -type f | wc -l | tr -d ' ')
    [ "$anzahl" -eq 10 ] || abbruch "In bau/pakete liegen $anzahl statt 10 Dateien"
    echo "Alle Pakete liegen in bau/pakete/"
}

paket_windows() {
    docker_pruefen
    handbuch_fuer_pakete
    windows
    windows_packen
}

windows_packen() {
    name=$(angabe name_de)
    paket="bau/pakete/$(angabe kennung)-$(angabe version)-windows.zip"
    rm -rf bau/windows/packen
    ziel="bau/windows/packen/$name"
    mkdir -p "$ziel" bau/pakete
    x86_64-w64-mingw32-strip -o "$ziel/$name.exe" bau/windows/eb_spiel.exe
    cp bau/windows/SDL3.dll "$ziel/"
    beilagen "$ziel" SDL3 SDL3-Bestandteile MinGW-w64
    cp bau/windows/paket/liesmich.txt "$ziel/Zuerst lesen - Read me first.txt"
    texte_fuer_windows "$ziel"
    privates_pruefen Windows "$ziel/$name.exe"
    zip_packen bau/windows/packen "$name" "$paket"
    # So prüfen, wie es ankommt: auspacken und von dort starten
    rm -rf bau/windows/probe
    mkdir bau/windows/probe
    unzip -q "$paket" -d bau/windows/probe
    COPYFILE_DISABLE=1 tar cf - -C bau/windows/probe "$name" \
        | im_container -i --platform linux/amd64 --env NAME="$name" \
            --env SDL_VIDEO_DRIVER=dummy --env SDL_RENDER_DRIVER=software "$WINE_IMAGE" sh -ec '
            mkdir /tmp/probe
            tar xf - -C /tmp/probe
            cp -r /opt/wine /tmp/wine
            export WINEPREFIX=/tmp/wine
            timeout 120 wine "/tmp/probe/$NAME/$NAME.exe" --selbsttest' \
        || abbruch "Windows: Das Spiel aus dem Paket besteht den Selbsttest nicht"
    echo "Windows-Paket: $paket, ausgepackt und in Wine geprüft"
}

linux_packen() { # amd64 oder arm64
    kennung=$(angabe kennung)
    ordner="$kennung-$(angabe version)"
    paket="bau/pakete/$ordner-linux-$1.tar.gz"
    rm -rf "bau/linux-$1/packen"
    ziel="bau/linux-$1/packen/$ordner"
    mkdir -p "$ziel" bau/pakete
    im_container --platform "linux/$1" "eb-linux-$1:1" \
        sh -ec 'strip -o /tmp/spiel "$1" && cat /tmp/spiel' sh "bau/linux-$1/eb_spiel" > "$ziel/$kennung"
    cp "bau/linux-$1/paket/menue-eintrag.sh" "$ziel/"
    chmod 755 "$ziel/$kennung" "$ziel/menue-eintrag.sh"
    cp "bau/linux-$1/paket/liesmich.txt" "$ziel/Zuerst lesen - Read me first.txt"
    bau/daten/programmsymbol linux 256 "$ziel/symbol.png"
    beilagen "$ziel" SDL3 SDL3-Bestandteile
    privates_pruefen "Linux $1" "$ziel/$kennung"
    # Ohne den Benutzernamen dieses Rechners und ohne Zusätze von macOS
    COPYFILE_DISABLE=1 tar --no-xattrs --uid 0 --gid 0 --uname root --gname root \
        -czf "$paket" -C "bau/linux-$1/packen" "$ordner"
    im_container -i --platform "linux/$1" --env ORDNER="$ordner" --env KENNUNG="$kennung" \
        --env SDL_VIDEO_DRIVER=dummy --env SDL_RENDER_DRIVER=software "eb-linux-$1:1" sh -ec '
        mkdir "/tmp/mit leer"
        cd "/tmp/mit leer"
        tar xzf -
        cd "$ORDNER"
        "./$KENNUNG" --selbsttest
        # Nur die Grundbibliotheken, alles andere sucht das Spiel erst beim Start
        fremd=$(ldd "./$KENNUNG" | grep -v "linux-vdso\|libc.so\|libm.so\|ld-linux" || true)
        [ -z "$fremd" ] || { echo "Fremde Bibliotheken: $fremd"; exit 1; }
        neu=$(objdump -T "./$KENNUNG" | grep -o "GLIBC_[0-9.]*" | sort -Vu | tail -1)
        [ "$neu" = GLIBC_2.38 ] || { echo "Braucht $neu statt GLIBC_2.38"; exit 1; }
        ./menue-eintrag.sh
        grep -qx "Exec=\"$PWD/$KENNUNG\"" "/tmp/.local/share/applications/$KENNUNG.desktop"
        ./menue-eintrag.sh entfernen
        [ ! -e "/tmp/.local/share/applications/$KENNUNG.desktop" ]' < "$paket" \
        || abbruch "Linux $1: Das Spiel aus dem Paket besteht die Prüfung nicht"
    echo "Linux-Paket: $paket, ausgepackt und geprüft"
}

paket_linux() {
    docker_pruefen
    handbuch_fuer_pakete
    daten
    # Als eigene Aufrufe, damit jeder Fehler seinen Lauf beendet
    export EB_DATEN_FERTIG=1
    "$0" paket-linux-teil amd64 & p1=$!
    "$0" paket-linux-teil arm64 & p2=$!
    ergebnis=0
    wait "$p1" || ergebnis=1
    wait "$p2" || ergebnis=1
    [ "$ergebnis" -eq 0 ] || abbruch "Mindestens ein Linux-Paket ist nicht fertig geworden"
}

# SDL3 für Windows einmalig laden, mit fest vorgegebener Prüfsumme
sdl_windows_laden() {
    [ ! -f "bau/fremd/SDL3-$SDL_VERSION/fertig" ] || return 0
    mkdir -p "bau/fremd/SDL3-$SDL_VERSION"
    curl -fsSL -o bau/fremd/sdl-mingw.tar.gz "$SDL_WINDOWS"
    echo "$SDL_WINDOWS_SHA256  bau/fremd/sdl-mingw.tar.gz" | shasum -a 256 -c - \
        || abbruch "SDL3 für Windows: Prüfsumme des Downloads stimmt nicht"
    tar xzf bau/fremd/sdl-mingw.tar.gz -C "bau/fremd/SDL3-$SDL_VERSION" --strip-components=1
    touch "bau/fremd/SDL3-$SDL_VERSION/fertig"
}

# Bauen mit MinGW auf diesem Rechner, testen mit Wine im Container
windows() {
    docker_pruefen
    command -v x86_64-w64-mingw32-gcc >/dev/null || abbruch "MinGW-w64 ist nicht installiert."
    sdl_windows_laden
    daten
    cmake --workflow --preset windows
    image_bereitstellen "$WINE_IMAGE" linux/amd64 wine
    im_container --platform linux/amd64 "$WINE_IMAGE" sh werkzeuge/windows_testen.sh \
        || abbruch "Windows: Mindestens ein Test ist fehlgeschlagen"
    vergleichen "Windows (Wine)" bau/windows/pruefsumme.txt
}

amiga() {
    docker_pruefen
    daten
    im_container --entrypoint make "$AMIGA_IMAGE" -f plattform/amiga/Makefile
    # 1 MB Speicher und 4 KB Stack wie beim Start auf einem Amiga 500
    im_container --entrypoint vamos "$AMIGA_IMAGE" -S -C 68000 -m 1024 -s 4 \
        bau/amiga/pruefsumme-ocs > bau/amiga/ocs.txt
    vergleichen "Amiga OCS (68000)" bau/amiga/ocs.txt
    im_container --entrypoint vamos "$AMIGA_IMAGE" -S -C 68020 -m 2048 -s 4 \
        bau/amiga/pruefsumme-aga > bau/amiga/aga.txt
    vergleichen "Amiga AGA (68020)" bau/amiga/aga.txt
    im_container --entrypoint vamos "$AMIGA_IMAGE" -S -C 68000 -m 1024 -s 4 \
        bau/amiga/texttest-ocs > bau/amiga/texttest-ocs.txt || true
    texttest_pruefen "Amiga OCS (68000)" bau/amiga/texttest-ocs.txt
    im_container --entrypoint vamos "$AMIGA_IMAGE" -S -C 68020 -m 2048 -s 4 \
        bau/amiga/texttest-aga > bau/amiga/texttest-aga.txt || true
    texttest_pruefen "Amiga AGA (68020)" bau/amiga/texttest-aga.txt
    diskette
    messen
}

# Startfähige Disketten: spiel-ocs.adf für alle Amigas, spiel-aga.adf mit 256
# Farben für den Amiga 1200. Dazu der Ordner für die Festplatte des Amiga 1200
diskette() {
    # Der Name der Diskette steht auf der Workbench unter ihrem Icon
    name=$(sed -n 's/^name_de = //p' daten/projekt.txt)
    bau/daten/amigasymbol daten/symbole/diskette.txt diskette bau/amiga/Disk.info
    bau/daten/amigasymbol daten/symbole/diskette.txt programm bau/amiga/spiel.info
    bau/daten/amigasymbol daten/symbole/diskette.txt ordner bau/amiga/Ordner.info
    # Erst im Container fertigstellen, dann kopieren: Eine auf dem Mac gelöschte
    # Datei ist im Container manchmal noch kurz sichtbar
    im_container --env NAME="$name" --entrypoint sh "$AMIGA_IMAGE" -ec '
        echo spiel > /tmp/startup-sequence
        n=0
        t=bau/daten/erzeugt
        until [ -s bau/amiga/Disk.info ] && [ -s bau/amiga/spiel.info ] \
            && [ -s $t/texte_de.dat ] && [ -s $t/texte_en.dat ] && [ -s $t/titel_amiga.bld ] \
            && [ -s $t/titel_aga.bld ] || [ $n -ge 10 ]; do
            sleep 1
            n=$((n + 1))
        done
        gemeinsam() { # Abbild, Programm, Titelbild
            xdftool $1 create + format "$NAME" + boot write /projekt/bau/amiga/startblock \
                + write $2 spiel + write bau/amiga/spiel.info spiel.info \
                + write bau/amiga/Disk.info Disk.info \
                + write $t/texte_de.dat TEXTE_DE.DAT + write $t/texte_en.dat TEXTE_EN.DAT \
                + write $3 TITEL.BLD \
                + makedir s + write /tmp/startup-sequence s/startup-sequence
        }
        gemeinsam /tmp/ocs.adf bau/amiga/spiel-ocs $t/titel_amiga.bld
        gemeinsam /tmp/aga.adf bau/amiga/spiel-aga $t/titel_aga.bld
        xdftool /tmp/aga.adf write bau/amiga/spiel256 spiel256
        # Ist auf der Diskette angekommen, was darauf soll?
        xdftool /tmp/aga.adf read spiel256 /tmp/zurueck
        cmp /tmp/zurueck bau/amiga/spiel256
        cp /tmp/ocs.adf bau/amiga/spiel-ocs.adf
        cp /tmp/aga.adf bau/amiga/spiel-aga.adf'
    echo "Amiga: Disketten bau/amiga/spiel-ocs.adf und bau/amiga/spiel-aga.adf erzeugt"
}

ocs_kopieren() { # Ordner
    mkdir -p "$1"
    cp bau/amiga/spiel-ocs "$1/spiel"
    cp bau/amiga/spiel.info "$1/"
    cp bau/daten/erzeugt/texte_de.dat "$1/TEXTE_DE.DAT"
    cp bau/daten/erzeugt/texte_en.dat "$1/TEXTE_EN.DAT"
    cp bau/daten/erzeugt/titel_amiga.bld "$1/TITEL.BLD"
}

# Alles, was die Fassung mit 256 Farben auf einer Festplatte braucht
aga_kopieren() { # Ordner
    mkdir -p "$1"
    cp bau/amiga/spiel-aga "$1/spiel"
    cp bau/amiga/spiel256 bau/amiga/spiel.info "$1/"
    cp bau/daten/erzeugt/texte_de.dat "$1/TEXTE_DE.DAT"
    cp bau/daten/erzeugt/texte_en.dat "$1/TEXTE_EN.DAT"
    cp bau/daten/erzeugt/titel_aga.bld "$1/TITEL.BLD"
}

# Misst Bildrate, Speicher und Bedienung in FS-UAE, alle Geräte gleichzeitig.
# Dabei erscheinen für einige Sekunden Fenster.
messen() {
    if ! command -v fs-uae >/dev/null; then
        echo "Amiga: Messung übersprungen, FS-UAE ist nicht installiert"
        return
    fi
    emulator_messen a500-ocs messung-ocs --amiga-model=A500 --chip-memory=512 --slow-memory=512 & m1=$!
    emulator_messen a1200-ocs messung-ocs --amiga-model=A1200 & m2=$!
    emulator_messen a1200-aga messung-aga --amiga-model=A1200 & m3=$!
    # Der Test braucht selbst 84 KB mehr als das Spiel
    # Einmal von Diskette, einmal von der Festplatte
    amiga_spielen a500 diskette "570 380" --amiga-model=A500 --chip-memory=512 --slow-memory=1024 & m4=$!
    amiga_spielen a1200 festplatte "" --amiga-model=A1200 & m5=$!
    amiga_starten & m6=$!
    amiga_spielen a1200-aga aga "" --amiga-model=A1200 & m7=$!
    amiga_spielen a1200-aga-diskette aga-diskette "" --amiga-model=A1200 & m8=$!
    amiga_aga_starten & m9=$!
    fehler=0
    wait "$m1" || fehler=1
    wait "$m2" || fehler=1
    wait "$m3" || fehler=1
    wait "$m4" || fehler=1
    wait "$m5" || fehler=1
    wait "$m6" || fehler=1
    wait "$m7" || fehler=1
    wait "$m8" || fehler=1
    wait "$m9" || fehler=1
    [ "$fehler" -eq 0 ] || abbruch "Amiga: Messung fehlgeschlagen"
}

# Startet das zuletzt gebaute Programm sichtbar in FS-UAE oder Hatari
zeigen() { # a500, a1200, aga, aga-diskette, st oder st-sw (Schwarzweiß-Monitor)
    if [ "${1:-}" = st ] || [ "${1:-}" = st-sw ]; then
        monitor=rgb
        [ "$1" = st ] || monitor=mono
        command -v hatari >/dev/null || abbruch "Hatari ist nicht installiert."
        [ -f bau/atari/spiel.st ] || abbruch "Bitte zuerst ./bauen.sh atari ausführen."
        emutos=$(emutos_finden)
        spieldiskette bau/atari/spiel.st
        : > bau/atari/zeigen.cfg
        hatari --configfile bau/atari/zeigen.cfg --tos "$emutos" --machine st --cpulevel 0 \
            --cpuclock 8 --compatible on --memsize 1 --monitor $monitor --window --confirm-quit no \
            --protect-floppy off --disk-a bau/spielen/spiel.st > bau/atari/zeigen.log 2>&1
        return
    fi
    command -v fs-uae >/dev/null || abbruch "FS-UAE ist nicht installiert."
    case "${1:-}" in
        # Das freie Kickstart braucht rund 310 KB mehr als das echte, deshalb
        # hat dieser Amiga 1,5 MB
        a500) set -- "$1" --amiga-model=A500 --chip-memory=512 --slow-memory=1024 ;;
        a1200|aga|aga-diskette) set -- "$1" --amiga-model=A1200 ;;
        *) abbruch "Aufruf: ./bauen.sh zeigen a500 | a1200 | aga | aga-diskette | st | st-sw" ;;
    esac
    ordner="$PWD/bau/amiga/zeigen"
    mkdir -p "$ordner/platte/s" "$ordner/fsuae"
    [ -f bau/amiga/spiel-ocs.adf ] && [ -f bau/amiga/spiel-aga.adf ] \
        || abbruch "Bitte zuerst ./bauen.sh amiga ausführen."
    if [ "$1" = aga ]; then
        # Der Ordner ist die Festplatte. Spielstände darin bleiben erhalten
        platte="$PWD/bau/spielen/aga"
        mkdir -p "$platte/s"
        aga_kopieren "$platte"
        echo spiel > "$platte/s/startup-sequence"
        shift
        set -- --hard-drive-0="$platte" "$@"
    else
        abbild=spiel-ocs.adf
        [ "$1" != aga-diskette ] || abbild=spiel-aga.adf
        shift
        spieldiskette "bau/amiga/$abbild"
        set -- --floppy-drive-0="$PWD/bau/spielen/$abbild" --writable-floppy-images=1 "$@"
    fi
    fs-uae --base-dir="$ordner/fsuae" --kickstart-file=internal --fullscreen=0 \
        --window-width=960 --window-height=757 "$@" > "$ordner/fsuae.log" 2>&1
}

# --- Disketten zum Spielen und Austausch von Spielständen ---

# xdftool im Container, für Disketten des Amiga
xdf() {
    im_container --entrypoint xdftool "$AMIGA_IMAGE" "$@"
}

# Lesen geht durch die Leitung: Über den gemeinsamen Ordner sieht der Container
# eben geschriebene Abbilder manchmal zu spät
xdf_liste() { # Abbild
    im_container -i --entrypoint sh "$AMIGA_IMAGE" -ec \
        'cat > /tmp/t.adf; xdftool /tmp/t.adf list' < "$1"
}
xdf_lesen() { # Abbild, Name auf der Diskette, Ziel
    im_container -i --env DATEI="$2" --entrypoint sh "$AMIGA_IMAGE" -ec \
        'cat > /tmp/t.adf; xdftool /tmp/t.adf read "$DATEI" /tmp/aus >&2; cat /tmp/aus' < "$1" > "$3"
}

# Alle drei arbeiten mit Abbildern innerhalb des Projektordners. Ein Ordner gilt
# als Festplatte des Amiga 1200, dort zählt Groß und klein nicht
im_ordner() { # Ordner, Name: der Pfad, auch wenn es die Datei noch nicht gibt
    gefunden=$(find "$1" -maxdepth 1 -type f -iname "$2" | head -1)
    echo "${gefunden:-$1/$2}"
}

disk_staende() { # Abbild: Nummern der belegten Plätze
    # Erst lesen, dann auswerten: Ein Lesefehler darf nicht wie "leer" aussehen
    if [ -d "$1" ]; then
        ls "$1" | tr 'a-z' 'A-Z' | sed -n 's/^STAND\([1-8]\)\.SAV$/\1/p' | sort
        return
    fi
    case "$1" in
        *.st) inhalt=$(bau/daten/stdiskette liste "$1") || return 1 ;;
        *) inhalt=$(xdf_liste "$1") || return 1 ;;
    esac
    printf '%s\n' "$inhalt" | tr 'a-z' 'A-Z' | sed -n 's/^ *STAND\([1-8]\)\.SAV .*/\1/p' | sort
}

disk_lesen() { # Abbild, Name, Ziel
    if [ -d "$1" ]; then
        cp "$(im_ordner "$1" "$2")" "$3"
        return
    fi
    case "$1" in
        *.st) bau/daten/stdiskette lesen "$1" "$2" "$3" ;;
        *) xdf_lesen "$1" "$2" "$3" ;;
    esac
}

disk_schreiben() { # Abbild, Name, Quelle
    case "$1" in
        *.st) bau/daten/stdiskette schreiben "$1" "$2" "$3" ;;
        *) xdf "$1" write "$3" "$2" ;;
    esac
}

# Gespielt wird auf einer Kopie in bau/spielen/. Ist inzwischen eine neue Fassung
# gebaut, kommen die Spielstände der alten Diskette auf die neue.
spieldiskette() { # gebautes Abbild
    kopie="bau/spielen/$(basename "$1")"
    mkdir -p bau/spielen
    if [ -f "$kopie" ]; then
        [ "$1" -nt "$kopie" ] || return 0
        case "$1" in *.adf) docker_pruefen ;; esac
        neu="bau/spielen/neu-$(basename "$1")"
        cp "$1" "$neu"
        belegt=$(disk_staende "$kopie") || abbruch "$kopie lässt sich nicht lesen"
        for i in $belegt; do
            disk_lesen "$kopie" "STAND$i.SAV" bau/spielen/stand.tmp \
                && disk_schreiben "$neu" "STAND$i.SAV" bau/spielen/stand.tmp \
                || abbruch "Spielstand $i passt nicht auf die neue Diskette. Die alte ist unverändert: $kopie"
        done
        mv "$neu" "$kopie"
    else
        cp "$1" "$kopie"
    fi
}

# Hier legt das Spiel am Desktop seine Spielstände ab
desktop_ordner() {
    name=$(sed -n 's/^name_de = //p' daten/projekt.txt)
    case "$(uname)" in
        Darwin) echo "${EB_SPIELSTAENDE:-$HOME/Library/Application Support/$name}" ;;
        *) echo "${EB_SPIELSTAENDE:-${XDG_DATA_HOME:-$HOME/.local/share}/$name}" ;;
    esac
}

# Kopiert immer auf den ersten freien Platz und ersetzt nie einen Spielstand
austausch() { # st, amiga, aga, aga-diskette, ein Abbild oder Ordner, dann zeigen, holen oder bringen, Platz
    hilfe="Aufruf: ./bauen.sh austausch st | amiga | aga | aga-diskette | ABBILD | ORDNER   zeigen | holen PLATZ | bringen PLATZ"
    case "${1:-}" in
        st) abbild=bau/spielen/spiel.st ;;
        amiga) abbild=bau/spielen/spiel-ocs.adf ;;
        aga) abbild=bau/spielen/aga ;;
        aga-diskette) abbild=bau/spielen/spiel-aga.adf ;;
        *.st|*.adf) abbild=$1 ;;
        *) abbild=${1%/}; [ -d "$abbild" ] || abbruch "$hilfe" ;;
    esac
    [ -e "$abbild" ] || abbruch "$abbild gibt es nicht. Zuerst ./bauen.sh zeigen ausführen."
    [ -x bau/daten/stdiskette ] && [ -x bau/daten/standpruefer ] || daten >/dev/null
    case "$abbild" in *.adf) docker_pruefen ;; esac
    ordner=$(desktop_ordner)
    mkdir -p bau/austausch
    was="der Diskette"
    if [ -d "$abbild" ]; then
        t=$abbild
        was="der Festplatte"
    else
        t="bau/austausch/disk.${abbild##*.}"
        cp "$abbild" "$t"
    fi
    auf_diskette=$(disk_staende "$t") || abbruch "$abbild lässt sich nicht lesen"
    case "${2:-}" in
        zeigen)
            echo "Auf $was, $abbild:"
            for i in $auf_diskette; do
                disk_lesen "$t" "STAND$i.SAV" bau/austausch/stand.tmp
                echo "  Platz $i: $(bau/daten/standpruefer zeigen bau/austausch/stand.tmp 2>&1)"
            done
            echo "Desktop $ordner:"
            for i in 1 2 3 4 5 6 7 8; do
                [ ! -f "$ordner/stand$i.sav" ] \
                    || echo "  Platz $i: $(bau/daten/standpruefer zeigen "$ordner/stand$i.sav" 2>&1)"
            done
            return ;;
        holen|bringen) ;;
        *) abbruch "$hilfe" ;;
    esac
    case "${3:-}" in [1-8]) ;; *) abbruch "$hilfe" ;; esac
    if [ "$2" = holen ]; then
        echo "$auf_diskette" | grep -q "$3" || abbruch "Auf $was ist Platz $3 leer"
        disk_lesen "$t" "STAND$3.SAV" bau/austausch/stand.tmp
    else
        [ -f "$ordner/stand$3.sav" ] || abbruch "Am Desktop ist Platz $3 leer"
        cp "$ordner/stand$3.sav" bau/austausch/stand.tmp
    fi
    inhalt=$(bau/daten/standpruefer zeigen bau/austausch/stand.tmp) || abbruch "Es wurde nichts kopiert"
    ziel=
    for i in 1 2 3 4 5 6 7 8; do
        if [ "$2" = holen ]; then
            [ -e "$ordner/stand$i.sav" ] || { ziel=$i; break; }
        else
            echo "$auf_diskette" | grep -q "$i" || { ziel=$i; break; }
        fi
    done
    [ -n "$ziel" ] || abbruch "Am Ziel sind alle acht Plätze belegt"
    if [ "$2" = holen ]; then
        mkdir -p "$ordner"
        cp bau/austausch/stand.tmp "$ordner/stand$ziel.sav"
        echo "Am Desktop jetzt auf Platz $ziel: $inhalt"
    else
        if [ -d "$t" ]; then
            cp -n bau/austausch/stand.tmp "$t/STAND$ziel.SAV" || abbruch "Es wurde nichts kopiert"
        else
            disk_schreiben "$t" "STAND$ziel.SAV" bau/austausch/stand.tmp || abbruch "Es wurde nichts kopiert"
        fi
        # Zurücklesen, erst dann das Abbild ersetzen
        disk_lesen "$t" "STAND$ziel.SAV" bau/austausch/zurueck.tmp
        cmp -s bau/austausch/stand.tmp bau/austausch/zurueck.tmp || abbruch "Es wurde nichts kopiert"
        if [ ! -d "$t" ]; then
            cp "$t" "$abbild.neu"
            mv "$abbild.neu" "$abbild"
        fi
        echo "Auf $was jetzt auf Platz $ziel: $inhalt"
    fi
}

# Lässt FS-UAE höchstens $1 Sekunden laufen, ohne Ton und so schnell wie möglich.
# Danach: Ordner, dann Einstellungen für FS-UAE
fsuae_kurz() {
    grenze=$1
    o=$2
    shift 2
    mkdir -p "$o/fsuae"
    fs-uae --base-dir="$o/fsuae" --kickstart-file=internal \
        --warp-mode=1 --fullscreen=0 --window-width=360 --window-height=284 \
        --audio-driver=dummy --volume=0 --automatic-input-grab=0 --initial-input-grab=0 \
        "$@" > "$o/fsuae.log" 2>&1 & emulator=$!
    sekunden=0
    while kill -0 "$emulator" 2>/dev/null && [ "$sekunden" -lt "$grenze" ]; do
        sleep 1
        sekunden=$((sekunden + 1))
    done
    kill "$emulator" 2>/dev/null || true
    wait "$emulator" 2>/dev/null || true
}

# Spielstand vom Desktop für die Bedienungstests, dort muss er sich laden lassen.
# Mit EB_STAND=Datei einer von einem anderen Gerät
stand_vom_desktop() { # Ziel
    if [ -n "${EB_STAND:-}" ]; then
        cp "$EB_STAND" "$1"
        bau/daten/standpruefer zeigen "$1" > "$1.txt" || return 1
    else
        bau/daten/standpruefer neu "$1" 200 > "$1.txt" || return 1
    fi
    sed -n 's/.*Prüfsumme //p' "$1.txt"
}

# Liest der Test den Stand vom Desktop richtig, und der Desktop seinen?
stand_vergleichen() { # Name, TEST.TXT, Prüfsumme von STAND1, STAND2 vom Gerät
    [ "$(tr -d '\r' < "$2" | sed -n 's/^Pruefsumme STAND1: //p')" = "$3" ] || {
        echo "FEHLER: $1 lädt den Spielstand vom Desktop nicht richtig, siehe $2"
        return 1
    }
    soll=$(tr -d '\r' < "$2" | sed -n 's/^Pruefsumme STAND2: //p' | tail -1)
    bau/daten/standpruefer zeigen "$4" | grep -q "Prüfsumme $soll" || {
        echo "FEHLER: Der Desktop lädt den Spielstand von $1 nicht richtig, siehe $4"
        return 1
    }
    echo "Austausch $1: Spielstände in beide Richtungen in Ordnung"
}

# Spielt "Die erste Strecke" mit Maus und Tasten und vergleicht jedes Bild. Mit
# "diskette" startet der Test von einer Diskette, sonst von einem Ordner als
# Festplatte. "aga" und "aga-diskette" sind die Fassung mit 256 Farben, so
# gestartet, wie es die Workbench tut. Auf der Festplatte liegt sie in einem
# eigenen Ordner, dort müssen auch die Spielstände landen.
amiga_spielen() { # Name, diskette, festplatte, aga oder aga-diskette, Zahlen für die Ramsperre oder "", Einstellungen
    name=$1
    art=$2
    sperre=$3
    shift 3
    ordner="$PWD/bau/amiga/test-$name"
    ort="$ordner/platte"
    # Nur leeren: Einen neu angelegten Ordner sieht der Container manchmal nicht
    mkdir -p "$ordner/platte/s"
    find "$ordner" -type f -delete
    dateien="spieltest ramsperre"
    cp bau/amiga/spieltest bau/amiga/ramsperre "$ordner/platte/"
    cp bau/daten/erzeugt/texte_de.dat "$ordner/platte/TEXTE_DE.DAT"
    cp bau/daten/erzeugt/texte_en.dat "$ordner/platte/TEXTE_EN.DAT"
    cp bau/daten/erzeugt/titel_amiga.bld "$ordner/platte/TITEL.BLD"
    summe=$(stand_vom_desktop "$ordner/platte/STAND1.SAV") || return 1
    printf 'ramsperre %s\nspieltest\n' "$sperre" > "$ordner/platte/s/startup-sequence"
    case "$art" in aga*)
        rm -f "$ordner/platte/spieltest"
        aga_kopieren "$ordner/platte"
        cp bau/amiga/spieltest-aga "$ordner/platte/spiel256"
        cp bau/amiga/wbstart "$ordner/platte/"
        dateien="spiel spiel256 wbstart ramsperre"
        printf 'ramsperre\nwbstart spiel\n' > "$ordner/platte/s/startup-sequence" ;;
    esac
    if [ "$art" = aga ]; then
        ort="$ordner/platte/Spiele"
        mkdir -p "$ort"
        for datei in spiel spiel256 spiel.info TEXTE_DE.DAT TEXTE_EN.DAT TITEL.BLD STAND1.SAV; do
            mv "$ordner/platte/$datei" "$ort/"
        done
        printf 'ramsperre\nwbstart Spiele/spiel\n' > "$ordner/platte/s/startup-sequence"
    fi
    case "$art" in *diskette)
        printf 'floppy0 %s\0floppy0 %s\0' "$ordner/test.adf" "$ordner/zwei.adf" \
            > "$ordner/platte/ABBILDER"
        # Die Dateien gehen direkt durch die Leitung hinein und heraus: Über den
        # gemeinsamen Ordner sieht der Container neue und gelöschte manchmal zu spät
        tar -C "$ordner/platte" --no-xattrs -cf - $dateien TEXTE_DE.DAT TEXTE_EN.DAT TITEL.BLD STAND1.SAV \
            ABBILDER s/startup-sequence | im_container -i --env DATEIEN="$dateien" --entrypoint sh "$AMIGA_IMAGE" -ec '
            mkdir /tmp/ein /tmp/aus
            cd /tmp/ein
            tar xf -
            {
                xdftool /tmp/aus/zwei.adf create + format zwei
                cp /tmp/aus/zwei.adf /tmp/aus/zwei-vorher.adf
                t=/tmp/aus/test.adf
                xdftool $t create + format test + boot write /projekt/bau/amiga/startblock
                for d in $DATEIEN; do xdftool $t write $d; done
                xdftool $t write TEXTE_DE.DAT + write TEXTE_EN.DAT + write TITEL.BLD + write STAND1.SAV \
                    + write ABBILDER \
                    + makedir s + write s/startup-sequence s/startup-sequence
            } >&2
            tar -C /tmp/aus -cf - .' > "$ordner/abbilder.tar" || return 1
        tar -C "$ordner" -xf "$ordner/abbilder.tar" || return 1
        for datei in $dateien s/startup-sequence; do
            rm -f "$ordner/platte/$datei"
        done
        # Nur mit einer Festplatte nimmt der Emulator Befehle des Tests entgegen.
        # Gestartet wird trotzdem von der Diskette.
        fsuae_kurz 600 "$ordner" --floppy-drive-0="$ordner/test.adf" --writable-floppy-images=1 \
            --hard-drive-0="$ordner/platte" --hard-drive-0-priority=-10 "$@"
        for datei in TEST.TXT STAND2.SAV; do
            xdf_lesen "bau/amiga/test-$name/test.adf" $datei "bau/amiga/test-$name/platte/$datei" || return 1
        done
        if ! grep -q '^Diskettenwechsel geprueft' "$ordner/platte/TEST.TXT" \
            || ! cmp -s "$ordner/zwei.adf" "$ordner/zwei-vorher.adf"; then
            echo "FEHLER: Amiga $name: Diskettenwechsel fehlerhaft, siehe $ordner"
            return 1
        fi ;;
    *)
        fsuae_kurz 600 "$ordner" --hard-drive-0="$ordner/platte" "$@"
        # Beim Beenden sichert das Spiel auf der Festplatte von selbst
        bau/daten/standpruefer zeigen "$ort/AUTO1.SAV" > /dev/null || {
            echo "FEHLER: Amiga $name: kein lesbarer automatischer Spielstand in $ort"
            return 1
        } ;;
    esac
    ergebnis="$ort/TEST.TXT"
    zehntel=$(sed -n 's/^Langsamstes Verschieben: \([0-9]*\)\.\([0-9]\).*/\1\2/p' "$ergebnis" 2>/dev/null)
    # Mit 256 Farben zählt die nahe Karte, festgelegt sind mindestens 10 Bilder je Sekunde
    nah=$(sed -n 's/^Langsamstes, nahe Karte: \([0-9]*\)\.\([0-9]\).*/\1\2/p' "$ergebnis" 2>/dev/null)
    grenze=0
    case "$art" in aga*) grenze=100 ;; esac
    if ! grep -q '^Alles in Ordnung' "$ergebnis" 2>/dev/null || [ "${zehntel:-0}" -lt 35 ] \
        || [ "${nah:-0}" -lt "$grenze" ]; then
        echo "FEHLER: Bedienungstest Amiga $name: fehlerhaft oder zu langsam, siehe $ergebnis"
        return 1
    fi
    stand_vergleichen "Amiga $name" "$ergebnis" "$summe" "$ort/STAND2.SAV" || return 1
    echo "Bedienungstest Amiga $name: in Ordnung, $(sed -n 's/^Langsamstes/langsamstes/p' "$ergebnis")"
}

# Startet das Spiel mit so viel freiem Speicher, wie ein Amiga 500 mit 1 MB
# mindestens haben sollte: 450 KB und 370 KB Chip-RAM am Stück. Es muss laufen,
# bis der Emulator beendet wird.
amiga_starten() {
    ordner="$PWD/bau/amiga/test-start"
    rm -rf "$ordner"
    mkdir -p "$ordner/platte/s"
    cp bau/amiga/spiel-ocs "$ordner/platte/spiel"
    cp bau/amiga/ramsperre "$ordner/platte/"
    cp bau/daten/erzeugt/titel_amiga.bld "$ordner/platte/TITEL.BLD"
    printf 'failat 100\nramsperre 450 370\necho >SYS:ANFANG x\nspiel\necho >SYS:ENDE x\n' \
        > "$ordner/platte/s/startup-sequence"
    fsuae_kurz 25 "$ordner" --hard-drive-0="$ordner/platte" --amiga-model=A500 --chip-memory=512 --slow-memory=1024
    if [ ! -f "$ordner/platte/ANFANG" ] || [ -f "$ordner/platte/ENDE" ]; then
        echo "FEHLER: Das Spiel startet nicht auf einem Amiga 500 mit 1 MB, siehe $ordner"
        return 1
    fi
    echo "Starttest Amiga 500: in Ordnung mit 450 KB und 370 KB Chip-RAM"
}

# Die Fassung mit 256 Farben: Auf dem Amiga 1200 muss die fertige Diskette laufen,
# bis der Emulator beendet wird, auch wenn eine Workbench schon Speicher belegt.
# Auf einem Amiga 500 muss der Hinweis erscheinen, aus der Shell und von der
# Workbench gestartet, danach geht es normal weiter. Ebenso auf einem Amiga 1200
# mit zu wenig Speicher.
amiga_aga_starten() {
    for geraet in voll a1200 a500; do
        z="$PWD/bau/amiga/test-start-aga-$geraet"
        mkdir -p "$z/platte/s"
        find "$z/platte" -type f -delete
        aga_kopieren "$z/platte"
        cp bau/amiga/ramsperre bau/amiga/wbstart "$z/platte/"
    done
    a="$PWD/bau/amiga/test-start-aga-a1200"
    v="$PWD/bau/amiga/test-start-aga-voll"
    # Eine Kopie der fertigen Diskette, die mitschreibt, wie weit sie kommt
    printf 'failat 100\nramsperre 0 1400\necho >SYS:ANFANG x\nspiel\necho >SYS:ENDE x\n' > "$a/platte/s/startup-sequence"
    im_container --entrypoint sh "$AMIGA_IMAGE" -ec '
        cd bau/amiga
        n=0
        until [ -s test-start-aga-a1200/platte/s/startup-sequence ] || [ $n -ge 10 ]; do
            sleep 1
            n=$((n + 1))
        done
        cp spiel-aga.adf /tmp/t.adf
        xdftool /tmp/t.adf delete s/startup-sequence + write ramsperre \
            + write test-start-aga-a1200/platte/s/startup-sequence s/startup-sequence
        cp /tmp/t.adf test-start-aga-a1200/test.adf' || return 1
    fsuae_kurz 60 "$a" --floppy-drive-0="$a/test.adf" --writable-floppy-images=1 --amiga-model=A1200 & a1=$!
    printf 'failat 100\nramsperre 0 1200\nspiel >SYS:SHELL\nwbstart >SYS:WORKBENCH spiel taste\necho >SYS:ENDE x\n' \
        > "$v/platte/s/startup-sequence"
    fsuae_kurz 60 "$v" --hard-drive-0="$v/platte" --amiga-model=A1200 & a2=$!
    printf 'failat 100\nramsperre\nspiel >SYS:SHELL\nwbstart >SYS:WORKBENCH spiel taste\necho >SYS:ENDE x\n' \
        > "$z/platte/s/startup-sequence"
    fsuae_kurz 40 "$z" --hard-drive-0="$z/platte" --amiga-model=A500 --chip-memory=512 --slow-memory=512
    if ! grep -aq 'Amiga 1200' "$z/platte/SHELL" || ! grep -aq 'in Ordnung' "$z/platte/WORKBENCH" \
        || [ ! -f "$z/platte/ENDE" ]; then
        echo "FEHLER: Der Hinweis auf dem Amiga 500 fehlt, siehe $z"
        return 1
    fi
    wait "$a1" "$a2" || true
    if ! grep -aq 'spiel256' "$v/platte/SHELL" || ! grep -aq 'in Ordnung' "$v/platte/WORKBENCH" \
        || [ ! -f "$v/platte/ENDE" ]; then
        echo "FEHLER: Der Hinweis auf zu wenig Speicher fehlt, siehe $v"
        return 1
    fi
    inhalt=$(xdf_liste bau/amiga/test-start-aga-a1200/test.adf)
    if ! echo "$inhalt" | grep -q ANFANG || echo "$inhalt" | grep -q ENDE; then
        echo "FEHLER: Die Diskette mit 256 Farben startet nicht auf dem Amiga 1200, siehe $a"
        return 1
    fi
    echo "Starttest 256 Farben: in Ordnung, Amiga 1200 spielt von Diskette mit 1400 KB freiem Speicher, sonst erscheint der Hinweis"
}

emulator_messen() { # Name, Programm, Einstellungen für FS-UAE
    name=$1
    ordner="$PWD/bau/amiga/messen-$name"
    rm -rf "$ordner"
    mkdir -p "$ordner/platte/s" "$ordner/fsuae"
    cp "bau/amiga/$2" "$ordner/platte/messung"
    cp bau/amiga/ramsperre "$ordner/platte/"
    printf 'ramsperre\nmessung\n' > "$ordner/platte/s/startup-sequence"
    shift 2
    fs-uae --base-dir="$ordner/fsuae" --kickstart-file=internal \
        --hard-drive-0="$ordner/platte" --warp-mode=1 --fullscreen=0 \
        --window-width=360 --window-height=284 --audio-driver=dummy --volume=0 \
        --automatic-input-grab=0 --initial-input-grab=0 --stdout=1 "$@" \
        > "$ordner/fsuae.log" 2>&1 & emulator=$!
    # Das Messprogramm beendet den Emulator selbst, sonst nach 5 Minuten.
    # So lange dauert es nur, wenn der Rechner nebenher viel zu tun hat.
    sekunden=0
    while kill -0 "$emulator" 2>/dev/null && [ "$sekunden" -lt 300 ]; do
        sleep 1
        sekunden=$((sekunden + 1))
    done
    kill "$emulator" 2>/dev/null || true
    wait "$emulator" 2>/dev/null || true
    ergebnis="$ordner/platte/messung.txt"
    if ! grep -q '^fertig' "$ergebnis" 2>/dev/null; then
        echo "FEHLER: Messung $name ohne Ergebnis, siehe $ordner/fsuae.log"
        return 1
    fi
    bilder=$(sed -n 's/.*: \([0-9]*\) Bilder\/s.*/\1/p' "$ergebnis" | sort -n | head -1)
    if [ "$bilder" -lt 25 ] || ! grep -q '^Bedienung: in Ordnung' "$ergebnis"; then
        echo "FEHLER: Messung $name: $bilder Bilder/s oder Bedienung fehlerhaft, siehe $ergebnis"
        return 1
    fi
    wege_pruefen "$name" "$ergebnis"
    echo "Messung $name: mindestens $bilder Bilder/s, Bedienung in Ordnung"
}

emutos_finden() {
    for datei in "${EB_EMUTOS:-}" /opt/homebrew/opt/hatari/share/hatari/tos.img \
        /usr/local/opt/hatari/share/hatari/tos.img /usr/share/hatari/tos.img; do
        if [ -n "$datei" ] && [ -f "$datei" ]; then
            echo "$datei"
            return
        fi
    done
    abbruch "EmuTOS nicht gefunden. Pfad mit EB_EMUTOS angeben."
}

# Startet ein Programm aus bau/atari im emulierten Atari ST ohne sichtbares Fenster.
# 8 MHz, 1 MB. Endet nach der angegebenen Zahl von Bildern (50 pro Sekunde).
hatari_starten() { # Programm, Bilder
    konfiguration="bau/atari/$1.cfg"
    : > "$konfiguration"
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy hatari \
        --configfile "$konfiguration" --tos "$emutos" \
        --machine st --cpulevel 0 --cpuclock 8 --compatible on --memsize 1 \
        --sound off --fast-forward on --frameskips 50 --confirm-quit no \
        --harddrive bau/atari --protect-hd on --auto "C:\\$1" \
        --conout 2 --run-vbls "$2"
}

# Wie hatari_starten, hört aber auf, sobald die letzte Zeile da ist
hatari_bis() { # Programm, höchstens so viele Bilder, letzte Zeile, Protokoll
    : > "$4" # sonst steht dort bei viel Last noch die letzte Zeile vom vorigen Mal
    hatari_starten "$1" "$2" > "$4" 2>&1 & lauf=$!
    while kill -0 "$lauf" 2>/dev/null; do
        if grep -aq "$3" "$4"; then
            sleep 1
            pkill -P "$lauf" 2>/dev/null || true # Hatari selbst, nicht nur die Hülle
            kill "$lauf" 2>/dev/null || true
            wait "$lauf" 2>/dev/null || true
            return 0
        fi
        sleep 2
    done
    wait "$lauf"
}

# Nur die Zeilen des Prüfprogramms aus dem Hatari-Protokoll, ohne Steuerzeichen
atari_zeilen() { # Protokoll
    tr -d '\r' < "$1" \
        | grep -aoE '(regelstand|startwert|rechnen|spielstand|tick|gegner) [0-9]+( [0-9.]+)?( [0-9A-F]{8})?$' || true
}

atari() {
    docker_pruefen
    command -v hatari >/dev/null || abbruch "Hatari ist nicht installiert."
    daten
    emutos=$(emutos_finden)
    if ! docker image inspect "$ATARI_IMAGE" >/dev/null 2>&1; then
        docker build --platform linux/amd64 -t "$ATARI_IMAGE" \
            -f werkzeuge/docker/atari.Dockerfile werkzeuge/docker
    fi
    im_container --platform linux/amd64 "$ATARI_IMAGE" make -f plattform/atari/Makefile
    cp bau/daten/erzeugt/texte_de.dat bau/atari/TEXTE_DE.DAT
    cp bau/daten/erzeugt/texte_en.dat bau/atari/TEXTE_EN.DAT
    cp bau/daten/erzeugt/titel_st.bld bau/atari/TITEL.BLD
    cp bau/daten/erzeugt/titel_sw.bld bau/atari/TITEL_SW.BLD
    bau/daten/stdiskette bau/atari/spiel.st AUTO bau/atari/SPIEL.PRG \
        -- bau/atari/TEXTE_DE.DAT bau/atari/TEXTE_EN.DAT bau/atari/TITEL.BLD bau/atari/TITEL_SW.BLD
    echo "Atari ST: Diskette bau/atari/spiel.st erzeugt"
    # Gleichzeitig starten: Gemessen wird emulierte Zeit, die Läufe stören sich nicht
    hatari_bis PRUEF.TOS "${EB_BILDER:-150000}" "$(tail -1 "$REFERENZ" | cut -c1-12)" bau/atari/hatari.log &
    pruefung=$!
    atari_spielen test rgb TITEL.BLD 50 & spieltest=$!
    atari_spielen test-sw mono TITEL_SW.BLD 35 & swtest=$!
    atari_messen
    # Nie abbrechen, solange der andere Lauf noch in sein Protokoll schreibt
    wait "$spieltest" || { wait "$pruefung" || true; abbruch "Atari ST: Bedienungstest fehlgeschlagen, siehe bau/atari/test/TEST.TXT"; }
    wait "$swtest" || { wait "$pruefung" || true; abbruch "Atari ST, Schwarzweiß: Bedienungstest fehlgeschlagen, siehe bau/atari/test-sw/TEST.TXT"; }
    wait "$pruefung" \
        || abbruch "Hatari endete mit Fehler, siehe bau/atari/hatari.log"
    atari_zeilen bau/atari/hatari.log > bau/atari/st.txt
    vergleichen "Atari ST (68000)" bau/atari/st.txt
    hatari_starten TEXTTEST.TOS 1500 > bau/atari/texttest.log 2>&1 \
        || abbruch "Hatari endete mit Fehler, siehe bau/atari/texttest.log"
    texttest_pruefen "Atari ST (68000)" bau/atari/texttest.log
}

# Misst die Rechenzeit der Simulation in Hatari
atari_messen() {
    hatari_bis MESSUNG.TOS 12000 '^fertig' bau/atari/messung.log \
        || abbruch "Hatari endete mit Fehler, siehe bau/atari/messung.log"
    tr -d '\r' < bau/atari/messung.log | sed -n '/^Speicher des/,/^fertig/p' > bau/atari/messung.txt
    grep -q '^fertig' bau/atari/messung.txt \
        || abbruch "Atari ST: Messung ohne Ergebnis, siehe bau/atari/messung.log"
    tick_pruefen "Atari ST" bau/atari/messung.txt
    wege_pruefen "Atari ST" bau/atari/messung.txt
    grep -q '^Muster fuer Schwarzweiss: in Ordnung' bau/atari/messung.txt \
        || abbruch "Atari ST: Die Muster für Schwarzweiß stimmen nicht, siehe bau/atari/messung.txt"
}

# Spielt das echte Spiel mit Tastatur- und Mausbytes, siehe
# plattform/alt/spieltest.c. Bericht in bau/atari/<Ordner>/
atari_spielen() { # Ordner, Monitor von Hatari, Titelbild, Zehntel Bilder je Sekunde mindestens
    z=bau/atari/$1
    mkdir -p $z
    rm -f $z/TEST.TXT $z/STAND2.SAV
    printf 'x' > $z/EMULATOR
    summe=$(stand_vom_desktop $z/STAND1.SAV) || return 1
    bau/daten/stdiskette $z/test.st AUTO bau/atari/TEST.PRG -- $z/EMULATOR \
        bau/atari/TEXTE_DE.DAT bau/atari/TEXTE_EN.DAT bau/atari/$3 $z/STAND1.SAV
    : > $z/st.cfg
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy hatari --configfile $z/st.cfg --tos "$emutos" \
        --machine st --cpulevel 0 --cpuclock 8 --compatible on --memsize 1 --monitor "$2" --sound off \
        --fast-forward on --frameskips 50 --confirm-quit no --disk-a $z/test.st \
        --protect-floppy off --natfeats on --run-vbls 60000 > $z/st.log 2>&1 || true
    bau/daten/stdiskette lesen $z/test.st TEST.TXT $z/TEST.TXT || return 1
    grep -q '^Alles in Ordnung' $z/TEST.TXT || return 1
    zehntel=$(sed -n 's/^Langsamstes Verschieben: \([0-9]*\)\.\([0-9]\).*/\1\2/p' $z/TEST.TXT)
    if [ "${zehntel:-0}" -lt "$4" ]; then
        echo "FEHLER: Atari ST ($2): Die Karte verschiebt sich zu langsam, siehe $z/TEST.TXT"
        return 1
    fi
    bau/daten/stdiskette lesen $z/test.st STAND2.SAV $z/STAND2.SAV || return 1
    stand_vergleichen "Atari ST" $z/TEST.TXT "$summe" $z/STAND2.SAV || return 1
    echo "Bedienungstest Atari ST ($2): in Ordnung, $(sed -n 's/^Langsamstes/langsamstes/p' $z/TEST.TXT)"
}

# Machbarkeitsprobe für Phase 5a: baut Disketten für echte Geräte nach bau/probe/
# und lässt dieselben Programme in den Emulatoren laufen. Auf deren Disketten
# liegt zusätzlich die Datei EMULATOR: Dann beendet die Probe den Emulator selbst.
probe() {
    docker_pruefen
    command -v hatari >/dev/null || abbruch "Hatari ist nicht installiert."
    command -v fs-uae >/dev/null || abbruch "FS-UAE ist nicht installiert."
    daten
    emutos=$(emutos_finden)
    # Nur leeren: Einen neu angelegten Ordner sieht der Container manchmal nicht
    mkdir -p bau/probe/emulator
    find bau/probe -type f -delete
    im_container --platform linux/amd64 "$ATARI_IMAGE" make -f plattform/atari/Makefile \
        bau/atari/PROBE.PRG & p1=$!
    im_container --entrypoint make "$AMIGA_IMAGE" -f plattform/amiga/Makefile \
        bau/amiga/probe bau/amiga/probe-aga bau/amiga/ramsperre bau/amiga/startblock & p2=$!
    wait "$p1" || abbruch "Atari ST: Probe lässt sich nicht bauen"
    wait "$p2" || abbruch "Amiga: Probe lässt sich nicht bauen"
    printf 'x' > bau/probe/emulator/EMULATOR
    bau/daten/stdiskette bau/probe/probe-atari.st AUTO bau/atari/PROBE.PRG
    bau/daten/stdiskette bau/probe/emulator/st.st AUTO bau/atari/PROBE.PRG -- bau/probe/emulator/EMULATOR
    im_container --entrypoint sh "$AMIGA_IMAGE" -ec '
        z=bau/probe/emulator
        # Neue Ordner und Dateien vom Mac sind im Container manchmal noch nicht
        # sichtbar: kurz warten, kleine Dateien gleich hier schreiben
        n=0
        until [ -s $z/st.st ] && [ -s bau/probe/probe-atari.st ] || [ $n -ge 10 ]; do
            sleep 1
            n=$((n + 1))
        done
        echo probe > /tmp/start-geraet
        echo ramsperre > /tmp/start-emulator
        echo probe >> /tmp/start-emulator
        printf x > /tmp/EMULATOR
        xdftool /tmp/geraet.adf create + format probe + boot write /projekt/bau/amiga/startblock \
            + write bau/amiga/probe probe \
            + makedir s + write /tmp/start-geraet s/startup-sequence
        xdftool /tmp/emulator.adf create + format probe + boot write /projekt/bau/amiga/startblock \
            + write bau/amiga/probe probe + write bau/amiga/ramsperre ramsperre \
            + write /tmp/EMULATOR EMULATOR \
            + makedir s + write /tmp/start-emulator s/startup-sequence
        cp /tmp/geraet.adf bau/probe/probe-amiga.adf
        cp /tmp/emulator.adf $z/a500.adf
        cp /tmp/emulator.adf $z/a1200.adf
        # Dieselbe Messung mit 256 Farben, nur für den Amiga 1200
        for d in geraet emulator; do
            xdftool /tmp/$d.adf delete probe + write bau/amiga/probe-aga probe
        done
        cp /tmp/geraet.adf bau/probe/probe-aga.adf
        cp /tmp/emulator.adf $z/a1200-aga.adf'
    echo "Disketten für echte Geräte: bau/probe/probe-atari.st, probe-amiga.adf und probe-aga.adf (nur Amiga 1200)"
    echo "Die Messung im Emulator dauert einige Minuten. Dabei erscheinen drei Fenster."
    probe_atari & p1=$!
    # AROS belegt rund 310 KB mehr als das echte Kickstart 1.3. Zum Ausgleich gibt
    # es mehr vom gleich langsamen Speicher, das Tempo bleibt dabei echt.
    probe_amiga a500 --amiga-model=A500 --chip-memory=512 --slow-memory=1024 & p2=$!
    probe_amiga a1200 --amiga-model=A1200 & p3=$!
    probe_amiga a1200-aga --amiga-model=A1200 & p4=$!
    ergebnis=0
    wait "$p1" || ergebnis=1
    wait "$p2" || ergebnis=1
    wait "$p3" || ergebnis=1
    wait "$p4" || ergebnis=1
    for name in st a500 a1200 a1200-aga; do
        datei="bau/probe/$name.txt"
        if ! grep -q '^Alles in Ordnung' "$datei" 2>/dev/null; then
            echo "FEHLER: Probe $name ohne gutes Ergebnis, siehe $datei"
            ergebnis=1
            continue
        fi
        # Der Desktop muss den Spielstand von der Diskette lesen können
        soll=$(sed -n 's/^Pruefsumme nach dem Laden: //p' "$datei" | tr -d '\r')
        if bau/desktop/spielstand zeigen "bau/probe/$name.sav" | grep -q "$soll"; then
            echo "Probe $name: in Ordnung, Spielstand am Desktop lesbar, Werte in $datei"
        else
            echo "FEHLER: Probe $name: Der Desktop liest den Spielstand nicht"
            ergebnis=1
        fi
    done
    [ "$ergebnis" -eq 0 ] || abbruch "Probe fehlgeschlagen"
}

probe_atari() {
    z=bau/probe/emulator
    : > $z/st.cfg
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy hatari --configfile $z/st.cfg --tos "$emutos" \
        --machine st --cpulevel 0 --cpuclock 8 --compatible on --memsize 1 --sound off \
        --fast-forward on --frameskips 50 --confirm-quit no --disk-a $z/st.st \
        --protect-floppy off --natfeats on --run-vbls 60000 > $z/st.log 2>&1 || true
    bau/daten/stdiskette lesen $z/st.st PROBE.TXT bau/probe/st.txt
    bau/daten/stdiskette lesen $z/st.st PROBE.SAV bau/probe/st.sav
}

# Das AROS im Emulator verliert selten einen seiner Tasks und bleibt dann beim
# nächsten Diskettenzugriff stehen (docs/phase5b.md). Nur dafür gibt es einen
# zweiten Versuch: Mit den Dateien des ersten auf der Diskette läuft alles zu
# anderen Zeiten ab. Ein schlechtes Ergebnis wird nicht wiederholt.
probe_amiga() { # Name, Einstellungen für FS-UAE
    probe_amiga_lauf "$@" && return 0
    echo "ACHTUNG: Probe $1 blieb ohne Ergebnis stehen, zweiter Versuch"
    probe_amiga_lauf "$@"
}

probe_amiga_lauf() { # Name, Einstellungen für FS-UAE
    name=$1
    shift
    case $name in
        a1200*) grenze=240 ;;
        *) grenze=600 ;;
    esac
    z="$PWD/bau/probe/emulator"
    mkdir -p "$z/$name"
    vorher=$(grep -ao fertig "$z/$name.adf" | wc -l)
    fs-uae --base-dir="$z/$name" --kickstart-file=internal --floppy-drive-0="$z/$name.adf" \
        --uae-collision-level=full \
        --writable-floppy-images=1 --warp-mode=1 --fullscreen=0 --window-width=360 \
        --window-height=284 --audio-driver=dummy --volume=0 --automatic-input-grab=0 \
        --initial-input-grab=0 "$@" > "$z/$name.log" 2>&1 & emulator=$!
    sekunden=0
    while kill -0 "$emulator" 2>/dev/null && [ "$sekunden" -lt "$grenze" ]; do
        sleep 1
        sekunden=$((sekunden + 1))
        # Nicht jeder Emulator beendet sich nach der Messung selbst
        if [ "$(grep -ao fertig "$z/$name.adf" | wc -l)" -gt "$vorher" ]; then
            sleep 3
            break
        fi
    done
    kill "$emulator" 2>/dev/null || true
    wait "$emulator" 2>/dev/null || true
    im_container --entrypoint sh "$AMIGA_IMAGE" -ec "
        xdftool bau/probe/emulator/$name.adf read PROBE.TXT bau/probe/$name.txt
        xdftool bau/probe/emulator/$name.adf read PROBE.SAV bau/probe/$name.sav"
}

# Alle Versionen gleichzeitig, Ausgaben getrennt in bau/*.log
alle() {
    mkdir -p bau
    daten > bau/daten.log 2>&1 || { cat bau/daten.log; abbruch "Texte oder Schrift sind fehlerhaft"; }
    export EB_DATEN_FERTIG=1
    ergebnis=0
    "$0" desktop > bau/desktop.log 2>&1 & p_desktop=$!
    "$0" linux-amd64 > bau/linux-amd64.log 2>&1 & p_amd64=$!
    "$0" linux-arm64 > bau/linux-arm64.log 2>&1 & p_arm64=$!
    "$0" windows > bau/windows.log 2>&1 & p_windows=$!
    "$0" amiga > bau/amiga.log 2>&1 & p_amiga=$!
    "$0" atari > bau/atari.log 2>&1 & p_atari=$!
    wait "$p_desktop" || ergebnis=1
    wait "$p_amd64" || ergebnis=1
    wait "$p_arm64" || ergebnis=1
    wait "$p_windows" || ergebnis=1
    wait "$p_amiga" || ergebnis=1
    wait "$p_atari" || ergebnis=1
    grep -h -E ': Fehler: |^Austausch|tests passed|tests failed|Prüfsummen|Texttest|[a-z]*test [A-Z]|Test [a-z]* in Ordnung|Messung|Diskette|FEHLER' bau/desktop.log bau/linux-amd64.log \
        bau/linux-arm64.log bau/windows.log bau/amiga.log bau/atari.log || true
    [ "$ergebnis" -eq 0 ] || abbruch "Mindestens eine Version ist fehlgeschlagen, siehe bau/*.log"
    sammeln
    echo "Alle sieben Versionen in Ordnung, die Dateien liegen in bau/fertig/"
}

# Abnahme von Phase 1: 50 Spieljahre, auf jeder Version dieselben Prüfsummen
ABNAHME_WERTE="1838 72000 1440"
abnahme() {
    "$0" alle
    emutos=$(emutos_finden)
    REFERENZ=tests/referenz/abnahme.txt
    mkdir -p bau/abnahme
    echo "50 Spieljahre auf allen Versionen, das dauert etwa vier Minuten"
    # shellcheck disable=SC2086
    {
        bau/desktop/pruefsumme $ABNAHME_WERTE > bau/abnahme/macos.txt & p1=$!
        im_container --platform linux/amd64 eb-linux-amd64:1 bau/linux-amd64/pruefsumme \
            $ABNAHME_WERTE > bau/abnahme/linux-amd64.txt & p2=$!
        im_container --platform linux/arm64 eb-linux-arm64:1 bau/linux-arm64/pruefsumme \
            $ABNAHME_WERTE > bau/abnahme/linux-arm64.txt & p3=$!
        im_container --platform linux/amd64 "$WINE_IMAGE" sh -c "cp -r /opt/wine /tmp/wine
            export WINEPREFIX=/tmp/wine
            wine bau/windows/pruefsumme.exe $ABNAHME_WERTE 2>/dev/null | tr -d '\r'" \
            > bau/abnahme/windows.txt & p4=$!
        im_container --entrypoint vamos "$AMIGA_IMAGE" -S -C 68000 -m 1024 -s 4 \
            bau/amiga/pruefsumme-ocs $ABNAHME_WERTE > bau/abnahme/amiga-ocs.txt & p5=$!
        im_container --entrypoint vamos "$AMIGA_IMAGE" -S -C 68020 -m 2048 -s 4 \
            bau/amiga/pruefsumme-aga $ABNAHME_WERTE > bau/abnahme/amiga-aga.txt & p6=$!
        hatari_bis ABNAHME.TOS "${EB_ABNAHME_BILDER:-700000}" "$(tail -1 "$REFERENZ" | cut -c1-12)" bau/abnahme/hatari.log & p7=$!
    }
    for p in "$p1" "$p2" "$p3" "$p4" "$p5" "$p6" "$p7"; do
        wait "$p" || echo "Ein Lauf endete mit Fehler, der Vergleich zeigt welcher"
    done
    atari_zeilen bau/abnahme/hatari.log > bau/abnahme/atari-st.txt
    ergebnis=0
    for version in macos linux-amd64 linux-arm64 windows amiga-ocs amiga-aga atari-st; do
        (vergleichen "50 Jahre, $version" "bau/abnahme/$version.txt") || ergebnis=1
    done
    [ "$ergebnis" -eq 0 ] || abbruch "Abnahme nicht bestanden"
    echo "Abnahme bestanden: 50 Spieljahre auf allen sieben Versionen gleich"
}

# --- Abnahme von Phase 5a: das ganze Szenario auf den alten Geräten ---

# Liest das Ergebnis eines Laufs und vergleicht den letzten Spielstand
lauf_pruefen() { # Name, Ordner mit LAUF.TXT und STAND2.SAV, Mitschnitt vom Desktop
    if ! grep -q '^Alles in Ordnung' "$2/LAUF.TXT" 2>/dev/null; then
        echo "FEHLER: Dauerlauf $1, siehe $2/LAUF.TXT"
        return 1
    fi
    soll=$(sed -n 's/.*Prüfsumme //p' "$3")
    bau/daten/standpruefer zeigen "$2/STAND2.SAV" | grep -q "Prüfsumme $soll" || {
        echo "FEHLER: Dauerlauf $1: Der Desktop liest den letzten Spielstand nicht richtig, siehe $2/STAND2.SAV"
        return 1
    }
    echo "Dauerlauf $1: in Ordnung, $(tr -d '\r' < "$2/LAUF.TXT" | sed -n 's/^Ende: //p')"
}

lauf_atari() { # Monitor, platte oder diskette
    z=bau/dauerlauf/atari-$1
    printf 'x' > $z/hd/EMULATOR
    cp bau/dauerlauf/LAUF.DAT bau/atari/TEXTE_DE.DAT bau/atari/TEXTE_EN.DAT $z/hd/
    cp bau/atari/LAUF.PRG $z/hd/AUTO/
    : > $z/st.cfg
    bau/daten/stdiskette $z/lauf.st AUTO bau/atari/LAUF.PRG -- $z/hd/EMULATOR \
        bau/dauerlauf/LAUF.DAT bau/atari/TEXTE_DE.DAT bau/atari/TEXTE_EN.DAT || return 1
    if [ "$2" = platte ]; then
        set -- "$1" "$2" --harddrive $z/hd
    else
        set -- "$1" "$2" --disk-a $z/lauf.st --protect-floppy off
    fi
    monitor=$1
    art=$2
    shift 2
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy hatari --configfile $z/st.cfg --tos "$emutos" \
        --machine st --cpulevel 0 --cpuclock 8 --compatible on --memsize 1 --monitor "$monitor" --sound off \
        --fast-forward on --frameskips 50 --confirm-quit no "$@" \
        --natfeats on --run-vbls 600000 > $z/st.log 2>&1 || true
    if [ "$art" = diskette ]; then
        for datei in LAUF.TXT STAND2.SAV; do
            bau/daten/stdiskette lesen $z/lauf.st $datei $z/hd/$datei || return 1
        done
    fi
    lauf_pruefen "Atari ST ($monitor, $art)" $z/hd bau/dauerlauf/desktop.txt
}

lauf_amiga() {
    z="$PWD/bau/dauerlauf/a500"
    cp bau/amiga/dauerlauf bau/amiga/ramsperre bau/dauerlauf/LAUF.DAT "$z/platte/"
    cp bau/daten/erzeugt/texte_de.dat "$z/platte/TEXTE_DE.DAT"
    cp bau/daten/erzeugt/texte_en.dat "$z/platte/TEXTE_EN.DAT"
    printf 'ramsperre 570 380\ndauerlauf\n' > "$z/platte/s/startup-sequence"
    fsuae_kurz 3600 "$z" --hard-drive-0="$z/platte" --amiga-model=A500 --chip-memory=512 --slow-memory=1024
    lauf_pruefen "Amiga 500" "$z/platte" bau/dauerlauf/desktop.txt
}

# Der Amiga 1200 mit 256 Farben, ohne Fast-RAM
lauf_aga() { # platte oder diskette
    z="$PWD/bau/dauerlauf/a1200-$1"
    cp bau/amiga/ramsperre bau/dauerlauf/LAUF.DAT "$z/platte/"
    cp bau/amiga/dauerlauf-aga "$z/platte/dauerlauf"
    cp bau/daten/erzeugt/texte_de.dat "$z/platte/TEXTE_DE.DAT"
    cp bau/daten/erzeugt/texte_en.dat "$z/platte/TEXTE_EN.DAT"
    printf 'ramsperre\ndauerlauf\n' > "$z/platte/s/startup-sequence"
    if [ "$1" = diskette ]; then
        im_container --entrypoint sh "$AMIGA_IMAGE" -ec '
            cd bau/dauerlauf/a1200-diskette/platte
            n=0
            until [ -s s/startup-sequence ] || [ $n -ge 10 ]; do
                sleep 1
                n=$((n + 1))
            done
            xdftool /tmp/t.adf create + format lauf + boot write /projekt/bau/amiga/startblock + write dauerlauf + write ramsperre \
                + write LAUF.DAT + write TEXTE_DE.DAT + write TEXTE_EN.DAT \
                + makedir s + write s/startup-sequence s/startup-sequence
            cp /tmp/t.adf ../lauf.adf' || return 1
        rm -f "$z/platte/dauerlauf" "$z/platte/s/startup-sequence"
        # Die leere Festplatte braucht nur der Emulator, siehe amiga_spielen
        fsuae_kurz 3600 "$z" --floppy-drive-0="$z/lauf.adf" --writable-floppy-images=1 \
            --hard-drive-0="$z/platte" --hard-drive-0-priority=-10 --amiga-model=A1200
        for datei in LAUF.TXT STAND2.SAV; do
            xdf_lesen "bau/dauerlauf/a1200-diskette/lauf.adf" $datei \
                "bau/dauerlauf/a1200-diskette/platte/$datei" || return 1
        done
    else
        fsuae_kurz 3600 "$z" --hard-drive-0="$z/platte" --amiga-model=A1200
    fi
    lauf_pruefen "Amiga 1200, 256 Farben ($1)" "$z/platte" bau/dauerlauf/desktop.txt
}

dauerlauf() {
    docker_pruefen
    command -v hatari >/dev/null || abbruch "Hatari ist nicht installiert."
    command -v fs-uae >/dev/null || abbruch "FS-UAE ist nicht installiert."
    daten
    emutos=$(emutos_finden)
    mkdir -p bau/dauerlauf/atari-rgb/hd/AUTO bau/dauerlauf/atari-mono/hd/AUTO bau/dauerlauf/a500/platte/s \
        bau/dauerlauf/a1200-platte/platte/s bau/dauerlauf/a1200-diskette/platte/s
    find bau/dauerlauf -type f -delete
    bau/daten/mitschnitt bau/dauerlauf/LAUF.DAT > bau/dauerlauf/desktop.txt
    cat bau/dauerlauf/desktop.txt
    im_container --platform linux/amd64 "$ATARI_IMAGE" make -s -j4 -f plattform/atari/Makefile \
        bau/atari/LAUF.PRG & p1=$!
    im_container --entrypoint make "$AMIGA_IMAGE" -s -j4 -f plattform/amiga/Makefile \
        bau/amiga/dauerlauf bau/amiga/dauerlauf-aga bau/amiga/ramsperre bau/amiga/startblock & p2=$!
    wait "$p1" || abbruch "Atari ST: Dauerlauf lässt sich nicht bauen"
    wait "$p2" || abbruch "Amiga: Dauerlauf lässt sich nicht bauen"
    cp bau/daten/erzeugt/texte_de.dat bau/atari/TEXTE_DE.DAT
    cp bau/daten/erzeugt/texte_en.dat bau/atari/TEXTE_EN.DAT
    echo "Fünf Läufe von 1838 bis 1914, das dauert einige Minuten. Für die Amigas erscheinen drei Fenster."
    lauf_atari rgb platte & p1=$!
    lauf_atari mono diskette & p2=$!
    lauf_amiga & p3=$!
    lauf_aga platte & p4=$!
    lauf_aga diskette & p5=$!
    ergebnis=0
    wait "$p1" || ergebnis=1
    wait "$p2" || ergebnis=1
    wait "$p3" || ergebnis=1
    wait "$p4" || ergebnis=1
    wait "$p5" || ergebnis=1
    [ "$ergebnis" -eq 0 ] || abbruch "Dauerlauf nicht bestanden"
    # Zum Ansehen auf den Geräten: das Spiel mit dem Spielstand von 1876 auf Platz 1
    stand=bau/dauerlauf/atari-rgb/hd/STAND1.SAV
    if [ -f bau/atari/spiel.st ] && [ -f bau/amiga/spiel-ocs.adf ] && [ -f bau/amiga/spiel-aga.adf ]; then
        cp bau/atari/spiel.st bau/dauerlauf/spaet.st
        cp bau/amiga/spiel-ocs.adf bau/dauerlauf/spaet.adf
        cp bau/amiga/spiel-aga.adf bau/dauerlauf/spaet-aga.adf
        disk_schreiben bau/dauerlauf/spaet.st STAND1.SAV "$stand" \
            && disk_schreiben bau/dauerlauf/spaet.adf STAND1.SAV "$stand" \
            && disk_schreiben bau/dauerlauf/spaet-aga.adf STAND1.SAV "$stand" \
            || abbruch "Die Disketten mit dem späten Spielstand ließen sich nicht schreiben"
        echo "Disketten mit einem Spielstand von 1876: bau/dauerlauf/spaet.st, spaet.adf und spaet-aga.adf (Amiga 1200)"
    fi
    echo "Dauerlauf bestanden, Berichte in bau/dauerlauf/"
}

# Kopiert die fertigen Programme aller Versionen in einen Ordner
sammeln() {
    rm -rf bau/fertig
    mkdir -p bau/fertig/macos bau/fertig/windows bau/fertig/linux-amd64 bau/fertig/linux-arm64 \
        bau/fertig/amiga-ocs bau/fertig/amiga-aga bau/fertig/atari-st
    cp bau/desktop/eb_spiel bau/fertig/macos/
    if [ -f bau/desktop/handbuch/handbuch-de.pdf ]; then
        mkdir -p bau/fertig/handbuch
        cp bau/desktop/handbuch/handbuch-de.pdf bau/desktop/handbuch/handbuch-en.pdf bau/fertig/handbuch/
    fi
    cp bau/windows/eb_spiel.exe bau/windows/SDL3.dll bau/fertig/windows/
    cp bau/linux-amd64/eb_spiel bau/fertig/linux-amd64/
    cp bau/linux-arm64/eb_spiel bau/fertig/linux-arm64/
    cp bau/amiga/spiel-ocs.adf bau/fertig/amiga-ocs/
    cp bau/amiga/spiel-aga.adf bau/fertig/amiga-aga/
    # Für die Festplatte: ein Ordner und daneben sein Icon
    name=$(sed -n 's/^name_de = //p' daten/projekt.txt)
    aga_kopieren "bau/fertig/amiga-aga/festplatte/$name"
    cp bau/amiga/Ordner.info "bau/fertig/amiga-aga/festplatte/$name.info"
    cp bau/atari/spiel.st bau/fertig/atari-st/
}

case "${1:-}" in
    desktop|windows|amiga|atari|alle|abnahme|probe|dauerlauf|mac|paket|webseite|quellcode) "$1" ;;
    linux-amd64) linux amd64 ;;
    paket-windows) paket_windows ;;
    paket-linux) paket_linux ;;
    paket-linux-teil) linux "$2"; linux_packen "$2" ;; # nur für paket-linux
    linux-arm64) linux arm64 ;;
    zeigen) zeigen "${2:-}" ;;
    austausch) austausch "${2:-}" "${3:-}" "${4:-}" ;;
    *) echo "Aufruf: ./bauen.sh desktop | linux-amd64 | linux-arm64 | windows | amiga | atari | alle | abnahme | probe | dauerlauf | paket | webseite | quellcode | mac | paket-windows | paket-linux | zeigen a500|a1200|aga|aga-diskette|st | austausch" >&2; exit 2 ;;
esac
