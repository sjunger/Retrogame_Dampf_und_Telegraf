/* Schreibt die Karte von Rhein und Ruhr oder, mit Startwert, eine Zufallskarte als BMP-Bild, damit man sie ansehen kann.
   Aufruf: kartenbild Datei.bmp [Startwert] */
#include <stdio.h>
#include <stdlib.h>

#include "eb_standarddaten.h"
#include "eb_welt.h"
#include "karte_bmp.h"

static eb_welt speicher;

int main(int argc, char *argv[])
{
    const uint32_t startwert = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : (uint32_t)1838;
    eb_spieldaten daten = eb_standarddaten;
    eb_welt *welt;

    if (argc < 2) {
        fprintf(stderr, "Aufruf: kartenbild Datei.bmp [Startwert]\n");
        return 1;
    }
    if (argc > 2) {
        daten.karte = NULL;
    }
    welt = eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), startwert, &daten);
    return welt == NULL ? 1 : karte_bmp_schreiben(argv[1], &welt->karte);
}
