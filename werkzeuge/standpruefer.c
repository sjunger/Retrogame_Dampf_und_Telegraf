/* Prüft Spielstände des ganzen Spiels, zum Beispiel vom Amiga oder Atari ST, mit
   denselben Funktionen wie das Spiel am Desktop.

   Aufruf: standpruefer zeigen Datei        prüfen, laden und anzeigen
           standpruefer neu Datei Tage      Szenario beginnen, rechnen, speichern */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "eb_zeichnen.h"

/* Gezeichnet wird hier nichts */
void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    (void)x, (void)y, (void)breite, (void)hoehe, (void)farbe;
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    (void)x, (void)y, (void)text, (void)farbe;
}

uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert)
{
    (void)art, (void)x, (void)y, (void)breite, (void)hoehe, (void)wert;
    return 0;
}

static eb_welt welt;
static eb_spiel s;
static const char *name;
static FILE *f;

static uint8_t oeffnen(void *wo, uint8_t platz, uint8_t zum_schreiben)
{
    (void)wo;
    if (platz != 0) {
        return 0;
    }
    f = fopen(name, zum_schreiben ? "wb" : "rb");
    return (uint8_t)(f != NULL);
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    return (uint16_t)fread(daten, 1, laenge, f);
}

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    return (uint8_t)(fwrite(daten, 1, laenge, f) == laenge);
}

static uint8_t schliessen(void *wo, uint8_t gut)
{
    (void)wo;
    return (uint8_t)(fclose(f) == 0 && gut);
}

int main(int argc, char *argv[])
{
    static const eb_ablage ablage = {oeffnen, lesen, schreiben, schliessen, NULL, 0, 1};
    const int neu = argc == 4 && strcmp(argv[1], "neu") == 0;
    uint8_t weg, ergebnis;
    int zuege = 0;
    int i;

    if (!neu && !(argc == 3 && strcmp(argv[1], "zeigen") == 0)) {
        fprintf(stderr, "Aufruf: standpruefer zeigen Datei\n"
                        "        standpruefer neu Datei Tage\n");
        return 2;
    }
    name = argv[2];
    s.ablage = &ablage;
    if (!eb_spielstand_neue_welt(&welt, &eb_standarddaten, 0, 3, EB_STUFE_LEICHT)
        || !eb_spiel_start(&s, &welt, 0, 320, 200)) {
        return 1;
    }
    if (neu) {
        unsigned long tick = strtoul(argv[3], NULL, 10) * EB_TICKS_PRO_TAG;

        for (ergebnis = eb_spielstand_szenario(&welt, 0); ergebnis && tick > 0; tick--) {
            eb_welt_tick(&welt);
        }
        ergebnis = ergebnis ? eb_spielstand_speichern(&s, 0) : EB_STAND_BESCHAEDIGT;
    } else {
        ergebnis = eb_spielstand_laden(&s, 0, &weg);
    }
    if (ergebnis != EB_STAND_OK) {
        fprintf(stderr, "FEHLER: %s: Spielstand nicht brauchbar (%u)\n", name, (unsigned)ergebnis);
        return 1;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege += welt.zuege[i].besitzer == 1;
    }
    printf("%02u.%02u.%u, %ld Taler, eigene Züge: %d, Prüfsumme %08lX\n", (unsigned)welt.datum.tag,
           (unsigned)welt.datum.monat, (unsigned)welt.datum.jahr, (long)welt.firmen[0].kasse, zuege,
           (unsigned long)eb_welt_pruefsumme(&welt));
    return 0;
}
