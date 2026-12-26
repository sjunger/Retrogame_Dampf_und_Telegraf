/* Wandelt Schrift und Texte um und prüft sie dabei. Läuft beim Build.

   Aufruf: textwandler schrift.txt felder.txt projekt.txt de.txt en.txt Zielordner

   Ergebnis im Zielordner:
     eb_texte.h                    Textnummern
     eb_texte_daten.c              beide Sprachen als C-Daten (Desktop, Tests)
     texte_de.dat, texte_en.dat    je eine Sprache als Datei (Amiga, Atari ST)
     eb_schrift.h, eb_schrift.c    Pixelschrift
     eb_starthinweis.h             Meldungen vor dem Start (Amiga), Latin-1

   Aufbau der Textdaten, alle Zahlen Big Endian:
     "EBTX", Kennung (32 Bit), Anzahl (16 Bit), je Text der Abstand vom
     Dateianfang (16 Bit), dann die Texte, jeweils mit 0 abgeschlossen.
   Zeichen im Text: 0 Ende, 1-9 Platzhalter, 10 neue Zeile, ab 32 Zeichen der
   Schrift in der Reihenfolge von schrift.txt. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_crc32.h"
#include "lesen.h"

#define TEXTE_MAX 1000
#define TEXT_MAX 512
#define NAME_MAX_LAENGE 48
#define WERTE_MAX 9
#define WERT_LAENGE 24
#define ZEICHEN_MAX 224
#define SCHRIFT_HOEHE 9
#define ERSTES_ZEICHEN 32
#define ASCII_ANZAHL 95
#define DATEN_MAX 65535UL
#define SPRACHEN 2

typedef struct {
    uint32_t unicode;
    int breite;
    uint8_t zeilen[SCHRIFT_HOEHE];
} zeichen_t;

typedef struct {
    char name[NAME_MAX_LAENGE];
    long breite;
    long zeilen;
    int werte;
    char wert[WERTE_MAX][WERT_LAENGE];
} feld_t;

typedef struct {
    const char *kuerzel;
    const char *datei;
    char spielname[TEXT_MAX];
    char beiname[TEXT_MAX];
    uint8_t text[TEXTE_MAX][TEXT_MAX];
    int laenge[TEXTE_MAX];
    int vorhanden[TEXTE_MAX];
} sprache_t;

static zeichen_t schrift[ZEICHEN_MAX];
static int schrift_anzahl;
static feld_t felder[TEXTE_MAX];
static int feld_anzahl;
static sprache_t sprachen[SPRACHEN];
static uint8_t daten[SPRACHEN][DATEN_MAX];
static unsigned long daten_laenge[SPRACHEN];

/* Liest ein UTF-8-Zeichen und rückt den Zeiger weiter. 0 = ungültig. */
static uint32_t utf8_lesen(const char **text)
{
    const unsigned char *t = (const unsigned char *)*text;
    uint32_t wert;
    int folge, i;

    if (t[0] < 0x80) {
        wert = t[0];
        folge = 0;
    } else if ((t[0] & 0xE0) == 0xC0) {
        wert = t[0] & 0x1FU;
        folge = 1;
    } else if ((t[0] & 0xF0) == 0xE0) {
        wert = t[0] & 0x0FU;
        folge = 2;
    } else if ((t[0] & 0xF8) == 0xF0) {
        wert = t[0] & 0x07U;
        folge = 3;
    } else {
        return 0;
    }
    for (i = 1; i <= folge; i++) {
        if ((t[i] & 0xC0) != 0x80) {
            return 0;
        }
        wert = (wert << 6) | (t[i] & 0x3FU);
    }
    *text += folge + 1;
    return wert;
}

static int zeichen_finden(uint32_t unicode)
{
    int i;

    for (i = 0; i < schrift_anzahl; i++) {
        if (schrift[i].unicode == unicode) {
            return ERSTES_ZEICHEN + i;
        }
    }
    return 0;
}

static void schrift_lesen(const char *name)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    int nummer = 0;
    int i;

    while (zeile_lesen(datei, name, &nummer, zeile)) {
        const int erstes = schrift_anzahl;
        char *teil;
        int r;

        if (zeile[0] == 0 || zeile[0] == '#') {
            continue;
        }
        if (strncmp(zeile, "zeichen ", 8) != 0) {
            fehler(name, nummer, "\"zeichen\" erwartet");
            break;
        }
        for (teil = strtok(zeile + 8, " "); teil != NULL; teil = strtok(NULL, " ")) {
            const char *rest = teil;
            uint32_t unicode;

            if (strncmp(teil, "U+", 2) == 0) {
                unicode = (uint32_t)strtoul(teil + 2, NULL, 16);
            } else {
                unicode = utf8_lesen(&rest);
                if (unicode == 0 || *rest != 0) {
                    fehler(name, nummer, "ungültiges Zeichen \"%s\"", teil);
                    continue;
                }
            }
            if (zeichen_finden(unicode) != 0) {
                fehler(name, nummer, "Zeichen \"%s\" ist doppelt", teil);
            }
            if (schrift_anzahl == ZEICHEN_MAX) {
                fehler(name, nummer, "zu viele Zeichen, höchstens %d", ZEICHEN_MAX);
                exit(1);
            }
            schrift[schrift_anzahl++].unicode = unicode;
        }
        for (r = 0; r < SCHRIFT_HOEHE; r++) {
            int z = erstes;

            if (!zeile_lesen(datei, name, &nummer, zeile)) {
                fehler(name, nummer, "Block ist unvollständig");
                break;
            }
            for (teil = strtok(zeile, " "); teil != NULL; teil = strtok(NULL, " "), z++) {
                const int breite = (int)strlen(teil);
                int x;

                if (z >= schrift_anzahl) {
                    break;
                }
                if (r == 0) {
                    schrift[z].breite = breite;
                }
                if (breite != schrift[z].breite || breite > 8
                    || strspn(teil, "#.") != (size_t)breite) {
                    fehler(name, nummer, "Zeichen %d im Block hat ein falsches Muster",
                           z - erstes + 1);
                    continue;
                }
                for (x = 0; x < breite; x++) {
                    if (teil[x] == '#') {
                        schrift[z].zeilen[r] = (uint8_t)(schrift[z].zeilen[r] | (0x80 >> x));
                    }
                }
            }
            if (z != schrift_anzahl || teil != NULL) {
                fehler(name, nummer, "Anzahl der Muster passt nicht zur Zeile \"zeichen\"");
            }
        }
    }
    fclose(datei);
    for (i = 0; i < ASCII_ANZAHL; i++) {
        if (i >= schrift_anzahl || schrift[i].unicode != (uint32_t)(ERSTES_ZEICHEN + i)) {
            fehler(name, 0, "ASCII-Zeichen %d fehlt oder steht an der falschen Stelle",
                   ERSTES_ZEICHEN + i);
            return;
        }
    }
}

static int feld_finden(const char *name)
{
    int i;

    for (i = 0; i < feld_anzahl; i++) {
        if (strcmp(felder[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int endet_auf(const char *text, const char *ende)
{
    const size_t a = strlen(text);
    const size_t b = strlen(ende);

    return a > b && strcmp(text + a - b, ende) == 0;
}

static void felder_lesen(const char *name)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    int nummer = 0;
    int i;

    while (zeile_lesen(datei, name, &nummer, zeile)) {
        feld_t *feld = &felder[feld_anzahl];
        char *teil;
        char *breite;
        char *zeilen;

        if (zeile[0] == 0 || zeile[0] == '#') {
            continue;
        }
        if (feld_anzahl == TEXTE_MAX) {
            fehler(name, nummer, "zu viele Texte, höchstens %d", TEXTE_MAX);
            break;
        }
        teil = strtok(zeile, " \t");
        breite = strtok(NULL, " \t");
        zeilen = strtok(NULL, " \t");
        if (zeilen == NULL || atol(breite) <= 0 || atol(zeilen) <= 0) {
            fehler(name, nummer, "Name, Breite und Zeilen erwartet");
            continue;
        }
        if (strncmp(teil, "TXT_", 4) != 0 || strlen(teil) >= NAME_MAX_LAENGE
            || strspn(teil, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") != strlen(teil)) {
            fehler(name, nummer, "ungültiger Name \"%s\"", teil);
            continue;
        }
        if (feld_finden(teil) >= 0) {
            fehler(name, nummer, "%s ist doppelt", teil);
            continue;
        }
        strcpy(feld->name, teil);
        feld->breite = atol(breite);
        feld->zeilen = atol(zeilen);
        while ((teil = strtok(NULL, " \t")) != NULL) {
            if (feld->werte == WERTE_MAX || strlen(teil) >= WERT_LAENGE) {
                fehler(name, nummer, "zu viele oder zu lange Beispielwerte");
                break;
            }
            strcpy(feld->wert[feld->werte++], teil);
        }
        feld_anzahl++;
    }
    fclose(datei);

    for (i = 0; i < feld_anzahl; i++) {
        const int eins = endet_auf(felder[i].name, "_EINS");
        const int mehr = endet_auf(felder[i].name, "_MEHR");
        const int partner = eins ? i + 1 : i - 1;

        if ((eins || mehr)
            && (partner < 0 || partner >= feld_anzahl
                || !endet_auf(felder[partner].name, eins ? "_MEHR" : "_EINS")
                || strlen(felder[partner].name) != strlen(felder[i].name)
                || strncmp(felder[partner].name, felder[i].name,
                           strlen(felder[i].name) - 5) != 0)) {
            fehler(name, 0, "%s: _EINS und _MEHR müssen direkt untereinander stehen",
                   felder[i].name);
        }
    }
}

/* Trennt "Name = Wert". Ergebnis: Wert oder NULL. */
static char *zuweisung(char *zeile)
{
    char *wert = strchr(zeile, '=');
    char *ende;

    if (wert == NULL) {
        return NULL;
    }
    ende = wert;
    *wert++ = 0;
    while (ende > zeile && (ende[-1] == ' ' || ende[-1] == '\t')) {
        *--ende = 0;
    }
    while (*wert == ' ' || *wert == '\t') {
        wert++;
    }
    return wert;
}

static void projekt_lesen(const char *name)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    int nummer = 0;
    int s;

    while (zeile_lesen(datei, name, &nummer, zeile)) {
        const char *wert;

        if (zeile[0] == 0 || zeile[0] == '#' || (wert = zuweisung(zeile)) == NULL) {
            continue;
        }
        for (s = 0; s < SPRACHEN; s++) {
            if (strncmp(zeile, "name_", 5) == 0 && strcmp(zeile + 5, sprachen[s].kuerzel) == 0
                && strlen(wert) < TEXT_MAX) {
                strcpy(sprachen[s].spielname, wert);
            }
            if (strncmp(zeile, "beiname_", 8) == 0 && strcmp(zeile + 8, sprachen[s].kuerzel) == 0
                && strlen(wert) < TEXT_MAX) {
                strcpy(sprachen[s].beiname, wert);
            }
        }
    }
    fclose(datei);
    for (s = 0; s < SPRACHEN; s++) {
        if (sprachen[s].spielname[0] == 0) {
            fehler(name, 0, "name_%s fehlt", sprachen[s].kuerzel);
        }
        if (sprachen[s].beiname[0] == 0) {
            fehler(name, 0, "beiname_%s fehlt", sprachen[s].kuerzel);
        }
    }
}

/* Wandelt einen Text um und hängt ihn an. verwendet: Bit je Platzhalter. */
static int text_umwandeln(sprache_t *s, int nr, int zeile, const char *quelle, unsigned *verwendet)
{
    while (*quelle != 0) {
        const char *anfang = quelle;
        int code;

        if (s->laenge[nr] >= TEXT_MAX - 1) {
            fehler(s->datei, zeile, "%s ist zu lang", felder[nr].name);
            return 0;
        }
        if (strncmp(quelle, "\\n", 2) == 0) {
            code = 10;
            quelle += 2;
        } else if (strncmp(quelle, "{spielname}", 11) == 0) {
            quelle += 11;
            if (!text_umwandeln(s, nr, zeile, s->spielname, verwendet)) {
                return 0;
            }
            continue;
        } else if (strncmp(quelle, "{beiname}", 9) == 0) {
            quelle += 9;
            if (!text_umwandeln(s, nr, zeile, s->beiname, verwendet)) {
                return 0;
            }
            continue;
        } else if (quelle[0] == '{') {
            if (quelle[1] < '1' || quelle[1] > '9' || quelle[2] != '}') {
                fehler(s->datei, zeile, "%s: unbekannter Platzhalter", felder[nr].name);
                return 0;
            }
            code = quelle[1] - '0';
            *verwendet |= 1U << code;
            quelle += 3;
        } else {
            const uint32_t unicode = utf8_lesen(&quelle);

            if (unicode == 0) {
                fehler(s->datei, zeile, "%s: Text ist kein gültiges UTF-8", felder[nr].name);
                return 0;
            }
            code = zeichen_finden(unicode);
            if (code == 0) {
                fehler(s->datei, zeile, "%s: Zeichen \"%.*s\" fehlt in der Schrift",
                       felder[nr].name, (int)(quelle - anfang), anfang);
                return 0;
            }
        }
        s->text[nr][s->laenge[nr]++] = (uint8_t)code;
    }
    return 1;
}

static int zeichen_breite(int code)
{
    return schrift[code - ERSTES_ZEICHEN].breite + 1;
}

/* Prüft Breite und Zeilenzahl mit eingesetzten Beispielwerten */
static void passform_pruefen(const sprache_t *s, int nr, int zeile)
{
    const feld_t *feld = &felder[nr];
    long breite = 0;
    long breiteste = 0;
    long zeilen = 1;
    int i;

    for (i = 0; i < s->laenge[nr]; i++) {
        const int code = s->text[nr][i];

        if (code == 10) {
            zeilen++;
            breite = 0;
        } else if (code < 10) {
            const char *w;

            for (w = feld->wert[code - 1]; *w != 0; w++) {
                breite += zeichen_breite((unsigned char)*w);
            }
        } else {
            breite += zeichen_breite(code);
        }
        if (breite > breiteste) {
            breiteste = breite;
        }
    }
    if (breiteste > feld->breite) {
        fehler(s->datei, zeile, "%s ist %ld Punkte breit, Platz ist für %ld", feld->name,
               breiteste, feld->breite);
    }
    if (zeilen > feld->zeilen) {
        fehler(s->datei, zeile, "%s hat %ld Zeilen, Platz ist für %ld", feld->name, zeilen,
               feld->zeilen);
    }
}

static void sprache_lesen(sprache_t *s)
{
    FILE *datei = oeffnen(s->datei, "r");
    char zeile[ZEILE_MAX];
    int nummer = 0;
    int i;

    while (zeile_lesen(datei, s->datei, &nummer, zeile)) {
        const char *wert;
        unsigned verwendet = 0;
        unsigned erwartet = 0;
        int nr;

        if (zeile[0] == 0 || zeile[0] == '#') {
            continue;
        }
        wert = zuweisung(zeile);
        if (wert == NULL) {
            fehler(s->datei, nummer, "\"Name = Text\" erwartet");
            continue;
        }
        nr = feld_finden(zeile);
        if (nr < 0) {
            fehler(s->datei, nummer, "%s steht nicht in felder.txt", zeile);
            continue;
        }
        if (s->vorhanden[nr]) {
            fehler(s->datei, nummer, "%s ist doppelt", zeile);
            continue;
        }
        s->vorhanden[nr] = 1;
        if (*wert == 0) {
            fehler(s->datei, nummer, "%s ist leer", zeile);
            continue;
        }
        if (!text_umwandeln(s, nr, nummer, wert, &verwendet)) {
            continue;
        }
        for (i = 1; i <= felder[nr].werte; i++) {
            erwartet |= 1U << i;
        }
        if (verwendet != erwartet) {
            fehler(s->datei, nummer, "%s: Platzhalter passen nicht zu felder.txt", zeile);
            continue;
        }
        passform_pruefen(s, nr, nummer);
    }
    fclose(datei);
    for (i = 0; i < feld_anzahl; i++) {
        if (!s->vorhanden[i]) {
            fehler(s->datei, 0, "%s fehlt", felder[i].name);
        }
    }
}

/* Kennung aus allen Namen: Textdaten und Programm müssen zusammenpassen */
static uint32_t kennung_berechnen(void)
{
    uint32_t crc = EB_CRC32_START;
    int i;

    for (i = 0; i < feld_anzahl; i++) {
        crc = eb_crc32_bytes(crc, (const uint8_t *)felder[i].name,
                             (uint32_t)strlen(felder[i].name) + 1);
    }
    return eb_crc32_ende(crc);
}

static void daten_bauen(int nr, uint32_t kennung)
{
    const sprache_t *s = &sprachen[nr];
    uint8_t *d = daten[nr];
    unsigned long ort = 10 + 2UL * (unsigned long)feld_anzahl;
    int i;

    memcpy(d, "EBTX", 4);
    d[4] = (uint8_t)(kennung >> 24);
    d[5] = (uint8_t)(kennung >> 16);
    d[6] = (uint8_t)(kennung >> 8);
    d[7] = (uint8_t)kennung;
    d[8] = (uint8_t)(feld_anzahl >> 8);
    d[9] = (uint8_t)feld_anzahl;
    for (i = 0; i < feld_anzahl; i++) {
        if (ort + (unsigned long)s->laenge[i] + 1 > DATEN_MAX) {
            fehler(s->datei, 0, "alle Texte zusammen sind größer als 64 KB");
            exit(1);
        }
        d[10 + 2 * i] = (uint8_t)(ort >> 8);
        d[11 + 2 * i] = (uint8_t)ort;
        memcpy(d + ort, s->text[i], (size_t)s->laenge[i]);
        ort += (unsigned long)s->laenge[i];
        d[ort++] = 0;
    }
    daten_laenge[nr] = ort;
}

static void bytes_schreiben(FILE *f, const uint8_t *werte, unsigned long anzahl)
{
    unsigned long i;

    for (i = 0; i < anzahl; i++) {
        fprintf(f, "%s%u%s", i % 16 == 0 ? "    " : " ", (unsigned)werte[i],
                i + 1 == anzahl ? "\n" : (i % 16 == 15 ? ",\n" : ","));
    }
}

static const char *const hinweis = "/* Automatisch erzeugt von textwandler. Nicht von Hand ändern. */\n";

static void sprachwahl_schreiben(FILE *f, int nr, const char *feld, const char *was)
{
    int i;

    for (i = 0; i < feld_anzahl; i++) {
        if (strcmp(felder[i].name, feld) == 0) {
            const unsigned long ort = ((unsigned long)daten[nr][10 + 2 * i] << 8) | daten[nr][11 + 2 * i];

            fprintf(f, "static const uint8_t %s_%s[] = {\n", was, sprachen[nr].kuerzel);
            bytes_schreiben(f, daten[nr] + ort, (unsigned long)sprachen[nr].laenge[i] + 1);
            fprintf(f, "};\n");
            return;
        }
    }
    fehler(sprachen[nr].datei, 0, "%s fehlt", feld);
    exit(1);
}

/* Ein Text als C-Zeichenkette in Latin-1, das ist der Zeichensatz des Amiga */
static void latin1_schreiben(FILE *f, int nr, const char *feld)
{
    const sprache_t *s = &sprachen[nr];
    const int i = feld_finden(feld);
    int k;

    if (i < 0) {
        fehler(s->datei, 0, "%s fehlt", feld);
        exit(1);
    }
    fputc('"', f);
    for (k = 0; k < s->laenge[i]; k++) {
        const int code = s->text[i][k];
        const uint32_t unicode = code < ERSTES_ZEICHEN ? (uint32_t)code : schrift[code - ERSTES_ZEICHEN].unicode;

        if (code != 10 && (code < ERSTES_ZEICHEN || unicode > 255)) {
            fehler(s->datei, 0, "%s: Zeichen %d gibt es auf dem Amiga nicht", feld, k + 1);
            exit(1);
        }
        fprintf(f, "\\%03lo", (unsigned long)unicode);
    }
    fputc('"', f);
}

static void starthinweis_schreiben(const char *ordner)
{
    static const char *const namen[4][2] = {{"EB_START_TITEL", "TXT_TITEL"},
                                            {"EB_START_OHNE_AGA", "TXT_OHNE_AGA"},
                                            {"EB_START_FEHLER", "TXT_STARTET_NICHT"},
                                            {"EB_START_TASTE", "TXT_EINGABETASTE"}};
    FILE *f = ziel_oeffnen(ordner, "eb_starthinweis.h", "w");
    int i, s;

    fprintf(f, "%s#ifndef EB_STARTHINWEIS_H\n#define EB_STARTHINWEIS_H\n\n", hinweis);
    for (i = 0; i < 4; i++) {
        for (s = 0; s < SPRACHEN; s++) {
            fprintf(f, "#define %s_%c%c ", namen[i][0], sprachen[s].kuerzel[0] - 32,
                    sprachen[s].kuerzel[1] - 32);
            latin1_schreiben(f, s, namen[i][1]);
            fputc('\n', f);
        }
    }
    fprintf(f, "\n#endif\n");
    ziel_schliessen(f);
}

static void alles_schreiben(const char *ordner, uint32_t kennung)
{
    FILE *f;
    int i, s;

    f = ziel_oeffnen(ordner, "eb_texte.h", "w");
    fprintf(f, "%s#ifndef EB_TEXTE_H\n#define EB_TEXTE_H\n\n#include <stdint.h>\n\n", hinweis);
    fprintf(f, "#define EB_TEXT_KENNUNG ((uint32_t)0x%08lX)\n", (unsigned long)kennung);
    fprintf(f, "#define EB_TEXT_ANZAHL %d\n\n", feld_anzahl);
    for (i = 0; i < feld_anzahl; i++) {
        fprintf(f, "#define %s %d\n", felder[i].name, i);
    }
    fputc('\n', f);
    for (s = 0; s < SPRACHEN; s++) {
        fprintf(f, "#define EB_TEXTE_%c%c_GROESSE ((uint32_t)%lu)\n",
                sprachen[s].kuerzel[0] - 32, sprachen[s].kuerzel[1] - 32, daten_laenge[s]);
        fprintf(f, "extern const uint8_t eb_texte_%s[];\n", sprachen[s].kuerzel);
    }
    fprintf(f, "\n#endif\n");
    ziel_schliessen(f);

    f = ziel_oeffnen(ordner, "eb_texte_daten.c", "w");
    fprintf(f, "%s#include \"eb_texte.h\"\n", hinweis);
    for (s = 0; s < SPRACHEN; s++) {
        fprintf(f, "\nconst uint8_t eb_texte_%s[%lu] = {\n", sprachen[s].kuerzel, daten_laenge[s]);
        bytes_schreiben(f, daten[s], daten_laenge[s]);
        fprintf(f, "};\n");
    }
    ziel_schliessen(f);

    for (s = 0; s < SPRACHEN; s++) {
        char name[32];

        snprintf(name, sizeof(name), "texte_%s.dat", sprachen[s].kuerzel);
        f = ziel_oeffnen(ordner, name, "wb");
        fwrite(daten[s], 1, daten_laenge[s], f);
        ziel_schliessen(f);
    }

    f = ziel_oeffnen(ordner, "eb_schrift.h", "w");
    fprintf(f, "%s#ifndef EB_SCHRIFT_H\n#define EB_SCHRIFT_H\n\n#include <stdint.h>\n\n", hinweis);
    fprintf(f, "#define EB_SCHRIFT_HOEHE %d\n", SCHRIFT_HOEHE);
    fprintf(f, "#define EB_SCHRIFT_ERSTES %d\n", ERSTES_ZEICHEN);
    fprintf(f, "#define EB_SCHRIFT_ANZAHL %d\n\n", schrift_anzahl);
    fprintf(f, "/* Breite je Zeichen, einschließlich 1 Punkt Abstand */\n"
               "extern const uint8_t eb_schrift_breite[EB_SCHRIFT_ANZAHL];\n\n"
               "/* Muster je Zeichen, höchstes Bit ist der linke Punkt */\n"
               "extern const uint8_t eb_schrift_muster[EB_SCHRIFT_ANZAHL][EB_SCHRIFT_HOEHE];\n\n"
               "/* Für die Sprachauswahl, bevor Texte geladen sind: je Sprache Name und Titel */\n"
               "extern const uint8_t *const eb_sprachwahl[2][2];\n\n"
               "#endif\n");
    ziel_schliessen(f);

    f = ziel_oeffnen(ordner, "eb_schrift.c", "w");
    fprintf(f, "%s#include \"eb_schrift.h\"\n\n", hinweis);
    fprintf(f, "const uint8_t eb_schrift_breite[EB_SCHRIFT_ANZAHL] = {\n");
    for (i = 0; i < schrift_anzahl; i++) {
        fprintf(f, "    %d%s\n", schrift[i].breite + 1, i + 1 < schrift_anzahl ? "," : "");
    }
    fprintf(f, "};\n\nconst uint8_t eb_schrift_muster[EB_SCHRIFT_ANZAHL][EB_SCHRIFT_HOEHE] = {\n");
    for (i = 0; i < schrift_anzahl; i++) {
        int r;

        fprintf(f, "    {");
        for (r = 0; r < SCHRIFT_HOEHE; r++) {
            fprintf(f, "%s0x%02X", r > 0 ? ", " : "", (unsigned)schrift[i].zeilen[r]);
        }
        fprintf(f, "}%s /* U+%04lX */\n", i + 1 < schrift_anzahl ? "," : "",
                (unsigned long)schrift[i].unicode);
    }
    fprintf(f, "};\n\n");
    for (s = 0; s < SPRACHEN; s++) {
        sprachwahl_schreiben(f, s, "TXT_SPRACHNAME", "name");
        sprachwahl_schreiben(f, s, "TXT_TITEL_GANZ", "titel");
    }
    fprintf(f, "const uint8_t *const eb_sprachwahl[2][2] = {{name_%s, titel_%s}, {name_%s, titel_%s}};\n",
            sprachen[0].kuerzel, sprachen[0].kuerzel, sprachen[1].kuerzel, sprachen[1].kuerzel);
    ziel_schliessen(f);
}

int main(int argc, char *argv[])
{
    uint32_t kennung;
    int s;

    if (argc != 7) {
        fprintf(stderr, "Aufruf: textwandler schrift.txt felder.txt projekt.txt de.txt en.txt "
                        "Zielordner\n");
        return 1;
    }
    sprachen[0].kuerzel = "de";
    sprachen[0].datei = argv[4];
    sprachen[1].kuerzel = "en";
    sprachen[1].datei = argv[5];

    schrift_lesen(argv[1]);
    felder_lesen(argv[2]);
    projekt_lesen(argv[3]);
    if (fehler_anzahl == 0) {
        for (s = 0; s < SPRACHEN; s++) {
            sprache_lesen(&sprachen[s]);
        }
    }
    if (fehler_anzahl > 0) {
        fprintf(stderr, "%d Fehler in Schrift oder Texten, nichts erzeugt.\n", fehler_anzahl);
        return 1;
    }

    kennung = kennung_berechnen();
    for (s = 0; s < SPRACHEN; s++) {
        daten_bauen(s, kennung);
    }
    alles_schreiben(argv[6], kennung);
    starthinweis_schreiben(argv[6]);
    printf("%d Texte, %d Zeichen, Deutsch %lu Byte, Englisch %lu Byte\n", feld_anzahl,
           schrift_anzahl, daten_laenge[0], daten_laenge[1]);
    return 0;
}
