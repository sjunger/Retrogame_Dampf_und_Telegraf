#!/bin/sh
# Läuft im Wine-Container: startet die Tests der Windows-Version aus bau/windows
set -eu
cp -r /opt/wine /tmp/wine
export WINEPREFIX=/tmp/wine SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software
ergebnis=0

starten() { # Name, Programm, Werte...
    name=$1
    shift
    if timeout 120 wine "$@" > "bau/windows/$name.log" 2>&1; then
        echo "Windows (Wine): Test $name in Ordnung"
    else
        echo "FEHLER: Windows (Wine): Test $name fehlgeschlagen, siehe bau/windows/$name.log"
        ergebnis=1
    fi
}

starten kern bau/windows/test_kern.exe
starten text bau/windows/test_text.exe
starten ansicht bau/windows/test_ansicht.exe
mkdir -p bau/windows/handbuch/probe
starten handbuch bau/windows/handbuchbilder.exe bau/windows/handbuch/probe
starten programmstart bau/windows/eb_spiel.exe --selbsttest

# Der Textwandler muss unter Windows dieselben Dateien erzeugen
mkdir -p bau/windows/texte
starten textwandler bau/windows/textwandler.exe daten/schrift/schrift.txt daten/texte/felder.txt \
    daten/projekt.txt daten/texte/de.txt daten/texte/en.txt bau/windows/texte
for datei in texte_de.dat texte_en.dat; do
    cmp "bau/windows/texte/$datei" "bau/daten/erzeugt/$datei" || ergebnis=1
done

# Ebenso der Datenwandler
starten datenwandler bau/windows/datenwandler.exe daten/spiel eb_standarddaten bau/windows/texte \
    daten/texte/felder.txt daten/karte
for datei in eb_standarddaten.c eb_daten_texte.c; do
    cmp "bau/windows/texte/$datei" "bau/daten/erzeugt/$datei" || ergebnis=1
done

timeout 300 wine bau/windows/pruefsumme.exe 2>/dev/null | tr -d '\r' > bau/windows/pruefsumme.txt
exit "$ergebnis"
