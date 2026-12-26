#include "eb_symbol.h"

#include <string.h>

#include "eb_grafik.h"
#include "eb_szene.h"

/* Gezeichnet wird in Gedanken mit 824 Punkten, wie es macOS für ein Symbol von 1024
   Punkten vorsieht: das Bild in achtfacher Größe und ein dunkler Rahmen. Jeder Punkt
   des Ergebnisses ist der Durchschnitt aus PROBEN x PROBEN Stellen davon. */
#define VERGROESSERUNG 8
#define BILD (EB_ERKENNUNGSBILD_SEITE * VERGROESSERUNG)
#define FORM 824
#define RAHMEN ((FORM - BILD) / 2)
#define RADIUS 185
#define PROBEN 8

/* Liegt die Stelle im abgerundeten Quadrat, das rand Punkte innerhalb der Form beginnt?
   x und y in Sechzehnteln eines Punkts */
static int innen(int32_t x, int32_t y, int32_t rand)
{
    const int32_t radius = 16 * (RADIUS - rand);
    int32_t dx, dy;

    /* Alle vier Ecken auf die linke obere zurückführen */
    x = x < 16 * FORM / 2 ? x : 16 * FORM - x;
    y = y < 16 * FORM / 2 ? y : 16 * FORM - y;
    if (x < 16 * rand || y < 16 * rand) {
        return 0;
    }
    dx = 16 * RADIUS - x;
    dy = 16 * RADIUS - y;
    return dx <= 0 || dy <= 0 || dx * dx + dy * dy <= radius * radius;
}

void eb_symbol_zeichnen(uint8_t *punkte, int seite, int rand)
{
    static uint8_t szene[EB_ERKENNUNGSBILD_SEITE * EB_ERKENNUNGSBILD_SEITE];
    const int breite = seite - 2 * rand;
    int x, y, i, k;

    eb_szene_erkennungsbild(szene);
    memset(punkte, 0, (size_t)seite * (size_t)seite * 4);
    for (y = 0; y < breite; y++) {
        for (x = 0; x < breite; x++) {
            uint8_t *ziel = punkte + 4 * ((size_t)(y + rand) * (size_t)seite + (size_t)(x + rand));
            int32_t summe[3] = {0, 0, 0}, anzahl = 0;

            for (i = 0; i < PROBEN * PROBEN; i++) {
                const int32_t fx = (2 * (PROBEN * x + i % PROBEN) + 1) * (8 * FORM) / (PROBEN * breite);
                const int32_t fy = (2 * (PROBEN * y + i / PROBEN) + 1) * (8 * FORM) / (PROBEN * breite);
                const uint8_t *farbe;

                if (!innen(fx, fy, 0)) {
                    continue;
                }
                farbe = eb_grafik_farbe(G_DUNKEL);
                if (innen(fx, fy, RAHMEN)) {
                    const int32_t sx = (fx / 16 - RAHMEN) / VERGROESSERUNG;
                    const int32_t sy = (fy / 16 - RAHMEN) / VERGROESSERUNG;

                    if (sx < EB_ERKENNUNGSBILD_SEITE && sy < EB_ERKENNUNGSBILD_SEITE) {
                        farbe = eb_grafik_farbe(szene[sy * EB_ERKENNUNGSBILD_SEITE + sx]);
                    }
                }
                for (k = 0; k < 3; k++) {
                    summe[k] += farbe[k];
                }
                anzahl++;
            }
            for (k = 0; k < 3 && anzahl > 0; k++) {
                ziel[k] = (uint8_t)((summe[k] + anzahl / 2) / anzahl);
            }
            ziel[3] = (uint8_t)(anzahl * 255 / (PROBEN * PROBEN));
        }
    }
}
