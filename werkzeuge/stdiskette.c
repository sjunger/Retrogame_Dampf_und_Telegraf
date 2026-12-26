/* Erzeugt ein Diskettenabbild (.st) für den Atari ST: 720 KB, FAT12.
   Aufruf: stdiskette Ausgabe.st Ordner Datei... [-- Datei...]
           stdiskette lesen Abbild.st NAME Ausgabe
           stdiskette schreiben Abbild.st NAME Datei
           stdiskette liste Abbild.st
   Die Dateien landen im angegebenen Ordner, die hinter -- im Hauptverzeichnis.
   Aus dem Ordner AUTO startet der Atari Programme von selbst. "lesen" holt eine
   Datei aus dem Hauptverzeichnis, auch wenn der Atari sie geschrieben hat. "schreiben" legt eine Datei dort neu an
   und ersetzt nie eine vorhandene. Gleiche Dateien ergeben immer dasselbe Abbild. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SEKTOR 512
#define SEKTOREN 1440
#define FAT_SEKTOREN 3
#define WURZEL_EINTRAEGE 112
#define FAT_ANFANG 1
#define WURZEL_ANFANG (FAT_ANFANG + 2 * FAT_SEKTOREN)
#define DATEN_ANFANG (WURZEL_ANFANG + WURZEL_EINTRAEGE * 32 / SEKTOR)
#define CLUSTER (2 * SEKTOR)
#define CLUSTER_ENDE (2 + (SEKTOREN - DATEN_ANFANG) / 2) /* erste ungültige Nummer */
#define ORDNER_EINTRAEGE (CLUSTER / 32)
#define DATUM ((uint16_t)(((1990 - 1980) << 9) | (1 << 5) | 1)) /* fest: 1.1.1990 */

static uint8_t abbild[(size_t)SEKTOREN * SEKTOR];
static uint16_t naechster = 2; /* nächster freier Cluster */

static void schreibe16(uint8_t *ziel, uint16_t wert) /* Little Endian wie bei MS-DOS */
{
    ziel[0] = (uint8_t)(wert & 255);
    ziel[1] = (uint8_t)(wert >> 8);
}

static uint8_t *cluster(uint16_t nr)
{
    return abbild + (size_t)DATEN_ANFANG * SEKTOR + (size_t)(nr - 2) * CLUSTER;
}

static void fat_setzen(uint16_t nr, uint16_t wert)
{
    int kopie;

    for (kopie = 0; kopie < 2; kopie++) {
        uint8_t *p = abbild + (size_t)(FAT_ANFANG + kopie * FAT_SEKTOREN) * SEKTOR + nr * 3 / 2;

        if ((nr & 1) != 0) {
            p[0] = (uint8_t)((p[0] & 0x0F) | ((wert & 0x0F) << 4));
            p[1] = (uint8_t)(wert >> 4);
        } else {
            p[0] = (uint8_t)(wert & 255);
            p[1] = (uint8_t)((p[1] & 0xF0) | (wert >> 8));
        }
    }
}

/* Name im Format 8.3, nur A-Z, 0-9 und _. Ergebnis 0 = ungültig */
static int name_setzen(uint8_t *ziel, const char *name)
{
    int stelle = 0;
    int ende = 8;

    memset(ziel, ' ', 11);
    for (; *name != 0; name++) {
        if (*name == '.' && ende == 8 && stelle > 0) {
            stelle = 8;
            ende = 11;
        } else if (stelle < ende
                   && ((*name >= 'A' && *name <= 'Z') || (*name >= '0' && *name <= '9') || *name == '_')) {
            ziel[stelle++] = (uint8_t)*name;
        } else {
            return 0;
        }
    }
    return ziel[0] != ' ';
}

static void eintrag(uint8_t *ziel, uint8_t art, uint16_t erster, uint32_t groesse)
{
    ziel[11] = art;
    schreibe16(ziel + 24, DATUM);
    schreibe16(ziel + 26, erster);
    schreibe16(ziel + 28, (uint16_t)(groesse & 0xFFFF));
    schreibe16(ziel + 30, (uint16_t)(groesse >> 16));
}

static const char *dateiname(const char *pfad)
{
    const char *p;

    for (p = pfad; *p != 0; p++) {
        if (*p == '/' || *p == '\\') {
            pfad = p + 1;
        }
    }
    return pfad;
}

static int datei_schreiben(uint8_t *platz, const char *pfad)
{
    const uint16_t erster = naechster;
    uint32_t groesse = 0;
    size_t gelesen;
    FILE *datei;

    if (!name_setzen(platz, dateiname(pfad))) {
        fprintf(stderr, "FEHLER: %s passt nicht zum Namensformat 8.3 in Großbuchstaben\n", pfad);
        return 0;
    }
    datei = fopen(pfad, "rb");
    if (datei == NULL) {
        fprintf(stderr, "FEHLER: %s nicht lesbar\n", pfad);
        return 0;
    }
    for (;;) {
        static uint8_t block[CLUSTER];

        gelesen = fread(block, 1, sizeof(block), datei);
        if (gelesen == 0) {
            break;
        }
        if (naechster >= CLUSTER_ENDE) {
            fprintf(stderr, "FEHLER: Die Diskette ist voll\n");
            fclose(datei);
            return 0;
        }
        memcpy(cluster(naechster), block, gelesen);
        if (naechster > erster) {
            fat_setzen((uint16_t)(naechster - 1), naechster);
        }
        fat_setzen(naechster, 0xFFF);
        naechster++;
        groesse += (uint32_t)gelesen;
    }
    if (ferror(datei) || groesse == 0) {
        fprintf(stderr, "FEHLER: %s ist leer oder nicht lesbar\n", pfad);
        fclose(datei);
        return 0;
    }
    fclose(datei);
    eintrag(platz, 0, erster, groesse);
    return 1;
}

static uint16_t lies16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint16_t fat_lesen(uint16_t nr)
{
    const uint16_t w = lies16(abbild + (size_t)FAT_ANFANG * SEKTOR + nr * 3 / 2);

    return (uint16_t)((nr & 1) != 0 ? w >> 4 : w & 0xFFF);
}

static int abbild_laden(const char *quelle)
{
    FILE *datei = fopen(quelle, "rb");
    size_t gelesen = 0;
    int mehr = 0;

    if (datei != NULL) {
        gelesen = fread(abbild, 1, sizeof(abbild), datei);
        mehr = fgetc(datei) != EOF;
        fclose(datei);
    }
    /* Nur Disketten mit genau diesem Aufbau, sonst ginge beim Schreiben etwas kaputt */
    if (gelesen != sizeof(abbild) || mehr || lies16(abbild + 11) != SEKTOR
        || abbild[13] != CLUSTER / SEKTOR || lies16(abbild + 14) != FAT_ANFANG || abbild[16] != 2
        || lies16(abbild + 17) != WURZEL_EINTRAEGE || lies16(abbild + 19) != SEKTOREN
        || lies16(abbild + 22) != FAT_SEKTOREN) {
        fprintf(stderr, "FEHLER: %s ist kein Abbild einer Diskette mit 720 KB\n", quelle);
        return 0;
    }
    return 1;
}

static int abbild_sichern(const char *ziel)
{
    FILE *ausgabe = fopen(ziel, "wb");
    int gut;

    if (ausgabe == NULL) {
        fprintf(stderr, "FEHLER: %s nicht schreibbar\n", ziel);
        return 0;
    }
    gut = fwrite(abbild, 1, sizeof(abbild), ausgabe) == sizeof(abbild);
    gut = fclose(ausgabe) == 0 && gut;
    if (!gut) {
        fprintf(stderr, "FEHLER: %s nicht vollständig geschrieben\n", ziel);
    }
    return gut;
}

/* Eintrag im Hauptverzeichnis. NULL = gibt es nicht */
static uint8_t *suchen(const uint8_t *gesucht)
{
    uint8_t *platz = abbild + (size_t)WURZEL_ANFANG * SEKTOR;
    int i;

    for (i = 0; i < WURZEL_EINTRAEGE && platz[0] != 0; i++, platz += 32) {
        if (memcmp(platz, gesucht, 11) == 0 && (platz[11] & 0x18) == 0) {
            return platz;
        }
    }
    return NULL;
}

static uint32_t groesse_von(const uint8_t *platz)
{
    return lies16(platz + 28) | ((uint32_t)lies16(platz + 30) << 16);
}

static int datei_lesen(const char *quelle, const char *name, const char *ziel)
{
    const uint8_t *platz;
    uint8_t gesucht[11];
    uint32_t rest;
    uint16_t nr;
    FILE *datei;

    if (!abbild_laden(quelle)) {
        return 0;
    }
    platz = name_setzen(gesucht, name) ? suchen(gesucht) : NULL;
    if (platz == NULL) {
        fprintf(stderr, "FEHLER: %s ist nicht auf der Diskette\n", name);
        return 0;
    }
    datei = fopen(ziel, "wb");
    if (datei == NULL) {
        fprintf(stderr, "FEHLER: %s nicht schreibbar\n", ziel);
        return 0;
    }
    rest = groesse_von(platz);
    for (nr = lies16(platz + 26); rest > 0 && nr >= 2 && nr < CLUSTER_ENDE; nr = fat_lesen(nr)) {
        const size_t teil = rest < CLUSTER ? rest : CLUSTER;

        if (fwrite(cluster(nr), 1, teil, datei) != teil) {
            break;
        }
        rest -= (uint32_t)teil;
    }
    if (fclose(datei) != 0 || rest > 0) {
        fprintf(stderr, "FEHLER: %s unvollständig\n", name);
        return 0;
    }
    return 1;
}

static int liste(const char *quelle)
{
    const uint8_t *platz = abbild + (size_t)WURZEL_ANFANG * SEKTOR;
    int i, k;

    if (!abbild_laden(quelle)) {
        return 0;
    }
    for (i = 0; i < WURZEL_EINTRAEGE && platz[0] != 0; i++, platz += 32) {
        if (platz[0] == 0xE5 || (platz[11] & 0x18) != 0) {
            continue; /* gelöscht, Ordner oder Name der Diskette */
        }
        for (k = 0; k < 11; k++) {
            if (k == 8 && platz[8] != ' ') {
                putchar('.');
            }
            if (platz[k] > ' ' && platz[k] < 127) {
                putchar(platz[k]);
            }
        }
        printf(" %lu\n", (unsigned long)groesse_von(platz));
    }
    return 1;
}

static int datei_dazu(const char *ziel, const char *name, const char *quelle)
{
    static uint8_t inhalt[CLUSTER];
    uint8_t *platz = abbild + (size_t)WURZEL_ANFANG * SEKTOR;
    uint8_t gesucht[11];
    uint16_t nr = 2;
    uint16_t erster = 0;
    uint16_t letzter = 0;
    uint32_t groesse = 0;
    size_t gelesen;
    FILE *datei;
    int i;

    if (!abbild_laden(ziel)) {
        return 0;
    }
    if (!name_setzen(gesucht, name) || suchen(gesucht) != NULL) {
        fprintf(stderr, "FEHLER: %s ist schon auf der Diskette oder kein gültiger Name\n", name);
        return 0;
    }
    for (i = 0; i < WURZEL_EINTRAEGE && platz[0] != 0 && platz[0] != 0xE5; i++) {
        platz += 32;
    }
    datei = i < WURZEL_EINTRAEGE ? fopen(quelle, "rb") : NULL;
    if (datei == NULL) {
        fprintf(stderr, "FEHLER: %s nicht lesbar oder kein Platz im Verzeichnis\n", quelle);
        return 0;
    }
    while ((gelesen = fread(inhalt, 1, sizeof(inhalt), datei)) > 0) {
        while (nr < CLUSTER_ENDE && fat_lesen(nr) != 0) {
            nr++;
        }
        if (nr >= CLUSTER_ENDE) {
            fprintf(stderr, "FEHLER: Die Diskette ist voll\n");
            fclose(datei);
            return 0;
        }
        memset(cluster(nr), 0, CLUSTER);
        memcpy(cluster(nr), inhalt, gelesen);
        fat_setzen(nr, 0xFFF);
        if (letzter != 0) {
            fat_setzen(letzter, nr);
        } else {
            erster = nr;
        }
        letzter = nr;
        groesse += (uint32_t)gelesen;
    }
    i = ferror(datei);
    fclose(datei);
    if (i || groesse == 0) {
        fprintf(stderr, "FEHLER: %s ist leer oder nicht lesbar\n", quelle);
        return 0;
    }
    memset(platz, 0, 32);
    memcpy(platz, gesucht, 11);
    eintrag(platz, 0, erster, groesse);
    return abbild_sichern(ziel);
}

/* An der Seriennummer erkennt der Atari, ob eine andere Diskette eingelegt ist.
   Sie muss sich deshalb mit dem Inhalt unterscheiden. */
static void seriennummer_setzen(void)
{
    uint32_t summe = 2166136261UL;
    size_t i;

    for (i = 0; i < sizeof(abbild); i++) {
        summe = (summe ^ abbild[i]) * 16777619UL;
    }
    abbild[8] = (uint8_t)summe;
    abbild[9] = (uint8_t)(summe >> 8);
    abbild[10] = (uint8_t)(summe >> 16);
}

int main(int anzahl, char **werte)
{
    uint8_t *wurzel = abbild + (size_t)WURZEL_ANFANG * SEKTOR;
    uint8_t *ordner;
    int i, k;

    if (anzahl == 5 && strcmp(werte[1], "lesen") == 0) {
        return datei_lesen(werte[2], werte[3], werte[4]) ? 0 : 1;
    }
    if (anzahl == 5 && strcmp(werte[1], "schreiben") == 0) {
        return datei_dazu(werte[2], werte[3], werte[4]) ? 0 : 1;
    }
    if (anzahl == 3 && strcmp(werte[1], "liste") == 0) {
        return liste(werte[2]) ? 0 : 1;
    }
    if (anzahl < 4 || anzahl - 3 > ORDNER_EINTRAEGE - 2) {
        fprintf(stderr, "Aufruf: stdiskette Ausgabe.st Ordner Datei... [-- Datei...]\n"
                        "        stdiskette lesen Abbild.st NAME Ausgabe\n"
                        "        stdiskette schreiben Abbild.st NAME Datei\n"
                        "        stdiskette liste Abbild.st\n");
        return 2;
    }

    /* Bootsektor mit den Maßen der Diskette, ohne Programm */
    abbild[0] = 0xE9;
    schreibe16(abbild + 11, SEKTOR);
    abbild[13] = CLUSTER / SEKTOR;
    schreibe16(abbild + 14, FAT_ANFANG);
    abbild[16] = 2;
    schreibe16(abbild + 17, WURZEL_EINTRAEGE);
    schreibe16(abbild + 19, SEKTOREN);
    abbild[21] = 0xF9;
    schreibe16(abbild + 22, FAT_SEKTOREN);
    schreibe16(abbild + 24, 9); /* Sektoren je Spur */
    schreibe16(abbild + 26, 2); /* Seiten */
    fat_setzen(0, 0xFF9);
    fat_setzen(1, 0xFFF);

    if (!name_setzen(wurzel, werte[2])) {
        fprintf(stderr, "FEHLER: Ordnername %s ungültig\n", werte[2]);
        return 1;
    }
    ordner = cluster(naechster);
    eintrag(wurzel, 0x10, naechster, 0);
    memset(ordner, ' ', 11);
    memset(ordner + 32, ' ', 11);
    ordner[0] = '.';
    ordner[32] = '.';
    ordner[33] = '.';
    eintrag(ordner, 0x10, naechster, 0);
    eintrag(ordner + 32, 0x10, 0, 0);
    fat_setzen(naechster, 0xFFF);
    naechster++;

    for (i = 3; i < anzahl && strcmp(werte[i], "--") != 0; i++) {
        if (!datei_schreiben(ordner + (size_t)(i - 1) * 32, werte[i])) {
            return 1;
        }
    }
    for (k = 1, i++; i < anzahl; i++, k++) {
        if (!datei_schreiben(wurzel + (size_t)k * 32, werte[i])) {
            return 1;
        }
    }

    seriennummer_setzen();
    return abbild_sichern(werte[1]) ? 0 : 1;
}
