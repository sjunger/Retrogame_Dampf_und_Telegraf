/* Schreibt das Erkennungsbild des Spiels als PNG mit 100 x 100 Punkten:

     blogbild Ausgabe.png */
#include <stdint.h>
#include <stdio.h>

#include "eb_grafik.h"
#include "eb_szene.h"
#include "png.h"

#define SEITE EB_ERKENNUNGSBILD_SEITE
#define RADIUS 14
/* Hinter den Farben des Spiels: der dunkle Rand in 17 Stufen, 0 = durchsichtig */
#define STUFEN 17
#define FARBEN (EB_G_FARBEN + STUFEN)

static uint8_t bild[SEITE][SEITE];

/* Rundet alle vier Ecken ab und zieht den dunklen Rand mit. Am Rand zählt, wie
   viel vom Punkt innerhalb des Bogens liegt, in 4 x 4 Teilen gemessen. */
static void ecken_runden(void)
{
    int x, y, i;

    for (y = 0; y < RADIUS; y++) {
        for (x = 0; x < RADIUS; x++) {
            int drin = 0, innen = 0;
            uint8_t farbe;

            for (i = 0; i < 16; i++) {
                /* Abstand vom Mittelpunkt in Achteln */
                const int dx = 8 * (RADIUS - x) - 2 * (i % 4) - 1;
                const int dy = 8 * (RADIUS - y) - 2 * (i / 4) - 1;

                drin += dx * dx + dy * dy <= 64 * RADIUS * RADIUS;
                innen += dx * dx + dy * dy <= 64 * (RADIUS - 1) * (RADIUS - 1);
            }
            if (innen >= 8) {
                continue;
            }
            farbe = (uint8_t)(EB_G_FARBEN + drin);
            bild[y][x] = farbe;
            bild[y][SEITE - 1 - x] = farbe;
            bild[SEITE - 1 - y][x] = farbe;
            bild[SEITE - 1 - y][SEITE - 1 - x] = farbe;
        }
    }
}

static int blog(const char *ausgabe)
{
    static uint8_t farben[FARBEN][3];
    static uint8_t deckkraft[FARBEN];
    int i, k;

    eb_grafik_start();
    eb_szene_erkennungsbild(bild[0]);
    ecken_runden();
    for (i = 0; i < FARBEN; i++) {
        const int stufe = i - EB_G_FARBEN;

        for (k = 0; k < 3; k++) {
            farben[i][k] = eb_grafik_farbe((uint8_t)(stufe < 0 ? i : G_DUNKEL))[k];
        }
        deckkraft[i] = (uint8_t)(stufe < 0 ? 255 : stufe * 255 / (STUFEN - 1));
    }
    return png_schreiben(ausgabe, bild[0], SEITE, SEITE, SEITE, (const uint8_t (*)[3])farben,
                         FARBEN, deckkraft);
}

int main(int anzahl, char **worte)
{
    if (anzahl != 2) {
        fprintf(stderr, "Aufruf: blogbild Ausgabe.png\n");
        return 2;
    }
    return blog(worte[1]);
}
