#include "lesen.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

int fehler_anzahl;

void fehler(const char *datei, int zeile, const char *format, ...)
{
    va_list werte;

    if (zeile > 0) {
        fprintf(stderr, "%s:%d: Fehler: ", datei, zeile);
    } else {
        fprintf(stderr, "%s: Fehler: ", datei);
    }
    va_start(werte, format);
    vfprintf(stderr, format, werte);
    va_end(werte);
    fputc('\n', stderr);
    fehler_anzahl++;
}

FILE *oeffnen(const char *name, const char *art)
{
    FILE *datei = fopen(name, art);

    if (datei == NULL) {
        perror(name);
        exit(1);
    }
    return datei;
}

/* Liest eine Zeile ohne Zeilenende. Ergebnis 0 am Dateiende. */
int zeile_lesen(FILE *datei, const char *name, int *nummer, char *puffer)
{
    size_t laenge;

    if (fgets(puffer, ZEILE_MAX, datei) == NULL) {
        return 0;
    }
    (*nummer)++;
    laenge = strlen(puffer);
    if (laenge == ZEILE_MAX - 1 && puffer[laenge - 1] != '\n') {
        fehler(name, *nummer, "Zeile ist zu lang");
        exit(1);
    }
    while (laenge > 0 && strchr("\r\n \t", puffer[laenge - 1]) != NULL) {
        puffer[--laenge] = 0;
    }
    if (*nummer == 1 && strncmp(puffer, "\xEF\xBB\xBF", 3) == 0) {
        memmove(puffer, puffer + 3, laenge - 2); /* Byte Order Mark entfernen */
    }
    return 1;
}

FILE *ziel_oeffnen(const char *ordner, const char *name, const char *art)
{
    char pfad[ZEILE_MAX];
    const int laenge = snprintf(pfad, sizeof(pfad), "%s/%s", ordner, name);

    if (laenge < 0 || (size_t)laenge >= sizeof(pfad)) {
        fprintf(stderr, "Pfad ist zu lang\n");
        exit(1);
    }
    return oeffnen(pfad, art);
}

void ziel_schliessen(FILE *datei)
{
    const int kaputt = ferror(datei);

    if (fclose(datei) != 0 || kaputt) {
        fprintf(stderr, "Schreibfehler\n");
        exit(1);
    }
}
