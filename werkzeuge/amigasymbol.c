/* Macht aus einer Textdatei ein Icon für die Workbench des Amiga:

     amigasymbol Vorlage.txt diskette|programm|ordner Ausgabe.info */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int fehler(const char *was, const char *name)
{
    fprintf(stderr, "Fehler: %s: %s\n", was, name);
    return 1;
}

/* --- Icon: Dateiformat "DiskObject" der Workbench, Big Endian --- */

#define ICON_BREITE 160
#define ICON_HOEHE 100
#define EBENEN 2
static uint8_t punkte[ICON_HOEHE][ICON_BREITE];
static uint8_t datei[8000];
static size_t laenge;

static void zahl(uint32_t wert, int bytes)
{
    while (bytes-- > 0) {
        datei[laenge++] = (uint8_t)(wert >> (8 * bytes));
    }
}

/* Ergebnis 0 = in Ordnung */
static int vorlage_lesen(const char *name, int *breite, int *hoehe)
{
    static const char zeichen[] = ".o*+";
    char zeile[ICON_BREITE + 80];
    FILE *f = fopen(name, "r");

    if (f == NULL) {
        return fehler("lässt sich nicht öffnen", name);
    }
    *breite = 0;
    *hoehe = 0;
    while (fgets(zeile, sizeof(zeile), f) != NULL) {
        const size_t lang = strcspn(zeile, "\r\n");
        size_t i;

        if (zeile[0] == '#' || lang == 0) {
            continue;
        }
        if (lang > ICON_BREITE || *hoehe == ICON_HOEHE || (*breite != 0 && lang != (size_t)*breite)) {
            fclose(f);
            return fehler("zu groß oder ungleich lange Zeilen", name);
        }
        *breite = (int)lang;
        for (i = 0; i < lang; i++) {
            const char *z = strchr(zeichen, zeile[i]);

            if (z == NULL) {
                fclose(f);
                return fehler("unbekanntes Zeichen", name);
            }
            punkte[*hoehe][i] = (uint8_t)(z - zeichen);
        }
        ++*hoehe;
    }
    fclose(f);
    return *hoehe == 0 ? fehler("ist leer", name) : 0;
}

static int icon(const char *vorlage, const char *art, const char *ausgabe)
{
    static const char kopierprogramm[] = "SYS:System/DiskCopy";
    const int diskette = strcmp(art, "diskette") == 0;
    const int fenster = diskette || strcmp(art, "ordner") == 0; /* öffnet eines */
    int breite, hoehe, x, y, e;
    size_t geschrieben;
    FILE *f;

    if (!fenster && strcmp(art, "programm") != 0) {
        return fehler("unbekannte Art", art);
    }
    if (vorlage_lesen(vorlage, &breite, &hoehe) != 0) {
        return 1;
    }
    zahl(0xE310, 2); /* Kennung und Version */
    zahl(1, 2);
    zahl(0, 4);
    zahl(0, 4); /* Lage im Fenster, bestimmt die Workbench */
    zahl((uint32_t)breite, 2);
    zahl((uint32_t)hoehe, 2);
    zahl(5, 2); /* mit Bild, beim Anklicken umgekehrte Farben */
    zahl(3, 2);
    zahl(1, 2);
    zahl(1, 4); /* es gibt ein Bild, aber kein zweites */
    zahl(0, 4);
    zahl(0, 4);
    zahl(0, 4);
    zahl(0, 4);
    zahl(0, 2);
    zahl(0, 4);
    zahl(diskette ? 1 : fenster ? 2 : 3, 1);
    zahl(0, 1);
    zahl(diskette ? 1 : 0, 4); /* zugehöriges Programm */
    zahl(0, 4);
    zahl(0x80000000U, 4); /* freier Platz auf der Workbench */
    zahl(0x80000000U, 4);
    zahl(fenster ? 1 : 0, 4); /* Fenster, das sich öffnet */
    zahl(0, 4);
    zahl(fenster ? 0 : 4096, 4); /* Stapel, das Spiel bringt einen eigenen mit */
    if (fenster) {
        zahl(40, 2); /* Lage und Größe des Fensters */
        zahl(40, 2);
        zahl(320, 2);
        zahl(100, 2);
        zahl(0xFFFF, 2);
        zahl(0, 4);
        zahl(0x0240027FU, 4);
        for (e = 0; e < 5; e++) {
            zahl(0, 4);
        }
        zahl(90, 2);
        zahl(40, 2);
        zahl(0xFFFFFFFFU, 4);
        zahl(1, 2);
        zahl(0, 4);
        zahl(0, 4);
    }
    zahl(0, 4); /* das Bild */
    zahl((uint32_t)breite, 2);
    zahl((uint32_t)hoehe, 2);
    zahl(EBENEN, 2);
    zahl(1, 4);
    zahl((1 << EBENEN) - 1, 1);
    zahl(0, 1);
    zahl(0, 4);
    for (e = 0; e < EBENEN; e++) {
        for (y = 0; y < hoehe; y++) {
            for (x = 0; x < breite; x += 16) {
                uint32_t wort = 0;
                int i;

                for (i = 0; i < 16; i++) {
                    wort = (wort << 1) | (x + i < breite ? (uint32_t)(punkte[y][x + i] >> e) & 1 : 0);
                }
                zahl(wort, 2);
            }
        }
    }
    if (diskette) {
        zahl(sizeof(kopierprogramm), 4);
        memcpy(datei + laenge, kopierprogramm, sizeof(kopierprogramm));
        laenge += sizeof(kopierprogramm);
    }
    f = fopen(ausgabe, "wb");
    if (f == NULL) {
        return fehler("lässt sich nicht schreiben", ausgabe);
    }
    geschrieben = fwrite(datei, 1, laenge, f);
    return fclose(f) != 0 || geschrieben != laenge ? fehler("lässt sich nicht schreiben", ausgabe) : 0;
}

int main(int anzahl, char **worte)
{
    if (anzahl != 4) {
        fprintf(stderr, "Aufruf: amigasymbol Vorlage.txt diskette|programm|ordner Ausgabe.info\n");
        return 2;
    }
    return icon(worte[1], worte[2], worte[3]);
}
