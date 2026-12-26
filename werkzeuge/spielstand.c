/* Zum Ausprobieren von Speichern und Laden, mit dem festen Testdatensatz und
   dem großen Prüfnetz.

   Aufruf: spielstand neu Datei            neues Spiel anlegen und speichern
           spielstand weiter Datei Jahre   laden, weiterrechnen, speichern
           spielstand zeigen Datei         prüfen, laden und anzeigen */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_pruefdaten.h"
#include "eb_stand.h"
#include "pruefnetz.h"

static eb_welt speicher;

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    return (uint8_t)(fwrite(daten, 1, laenge, wo) == laenge);
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    return (uint16_t)fread(daten, 1, laenge, wo);
}

static int laden(const char *name)
{
    static const char *const gruende[] = {
        "in Ordnung",
        "Das ist kein Spielstand.",
        "Der Spielstand gehört zu einer anderen Version des Spiels.",
        "Der Spielstand gehört zu anderen Spieldaten.",
        "Der Spielstand ist beschädigt.",
        "Lesefehler",
    };
    FILE *f = fopen(name, "rb");
    uint8_t ergebnis;

    if (f == NULL) {
        fprintf(stderr, "%s lässt sich nicht öffnen.\n", name);
        return 0;
    }
    ergebnis = eb_stand_pruefen(&eb_pruefdaten, lesen, f);
    if (ergebnis == EB_STAND_OK) {
        rewind(f);
        ergebnis = eb_stand_laden(&speicher, &eb_pruefdaten, lesen, f);
    }
    fclose(f);
    if (ergebnis != EB_STAND_OK) {
        fprintf(stderr, "%s: %s\n", name, gruende[ergebnis]);
        return 0;
    }
    return 1;
}

static int speichern(const char *name)
{
    FILE *f = fopen(name, "wb");
    int gut;

    if (f == NULL) {
        fprintf(stderr, "%s lässt sich nicht anlegen.\n", name);
        return 0;
    }
    gut = eb_stand_speichern(&speicher, schreiben, f) == EB_STAND_OK;
    gut = fclose(f) == 0 && gut;
    if (!gut) {
        fprintf(stderr, "%s: Schreibfehler\n", name);
    }
    return gut;
}

static void zeigen(void)
{
    int zuege = 0;
    int i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege += speicher.zuege[i].besitzer != 0;
    }
    printf("%02u.%02u.%u, %d Züge, Prüfsumme %08lX\n", (unsigned)speicher.datum.tag,
           (unsigned)speicher.datum.monat, (unsigned)speicher.datum.jahr, zuege,
           (unsigned long)eb_welt_pruefsumme(&speicher));
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        printf("  Firma %d: %ld Taler\n", i + 1, (long)speicher.firmen[i].kasse);
    }
}

int main(int argc, char *argv[])
{
    int gut = 0;
    uint32_t ticks;

    if (argc == 3 && strcmp(argv[1], "neu") == 0) {
        gut = eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), 1838, &eb_pruefdaten) != NULL
              && pruefnetz_bauen(&speicher, 0) && speichern(argv[2]);
    } else if (argc == 4 && strcmp(argv[1], "weiter") == 0) {
        gut = laden(argv[2]);
        for (ticks = (uint32_t)strtoul(argv[3], NULL, 10) * EB_TICKS_PRO_JAHR; gut && ticks > 0;
             ticks--) {
            eb_welt_tick(&speicher);
        }
        gut = gut && speichern(argv[2]);
    } else if (argc == 3 && strcmp(argv[1], "zeigen") == 0) {
        gut = laden(argv[2]);
    } else {
        fprintf(stderr, "Aufruf: spielstand neu Datei\n"
                        "        spielstand weiter Datei Jahre\n"
                        "        spielstand zeigen Datei\n");
    }
    if (gut) {
        zeigen();
    }
    return gut ? 0 : 1;
}
