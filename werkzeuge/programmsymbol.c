/* Schreibt das Programmsymbol für den Desktop:

     programmsymbol mac Ausgabe.png           1024 Punkte mit durchsichtigem Rand
     programmsymbol linux SEITE Ausgabe.png   ohne Rand, 16 bis 512 Punkte
     programmsymbol windows Ausgabe.ico       alle üblichen Größen in einer Datei

   Die kleineren Größen für den Mac rechnet erst der Paketbau aus. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_grafik.h"
#include "eb_symbol.h"
#include "png.h"

#define SEITE_MAX 1024
#define MAC_RAND 100

static uint8_t bild[SEITE_MAX * SEITE_MAX * 4];

/* Little Endian, wie es Windows erwartet */
static void le(FILE *datei, uint32_t wert, int bytes)
{
    for (; bytes > 0; bytes--) {
        fputc((int)(wert & 255), datei);
        wert >>= 8;
    }
}

/* Zeilenlänge der Maske: ein Bit je Punkt, aufgefüllt auf 4 Byte */
static uint32_t maskenzeile(uint32_t seite)
{
    return (seite + 31) / 32 * 4;
}

static uint32_t eintrag_laenge(uint32_t seite)
{
    return 40 + seite * seite * 4 + maskenzeile(seite) * seite;
}

static int ico_schreiben(const char *name)
{
    static const uint32_t seiten[] = {256, 128, 64, 48, 32, 24, 16};
    const uint32_t anzahl = sizeof(seiten) / sizeof(seiten[0]);
    uint32_t ort = 6 + 16 * anzahl;
    FILE *datei = fopen(name, "wb");
    uint32_t i, x, y;
    int fehler;

    if (datei == NULL) {
        perror(name);
        return 1;
    }
    le(datei, 0, 2);
    le(datei, 1, 2); /* Symbol */
    le(datei, anzahl, 2);
    for (i = 0; i < anzahl; i++) {
        le(datei, seiten[i] & 255, 1); /* 0 bedeutet 256 */
        le(datei, seiten[i] & 255, 1);
        le(datei, 0, 2);
        le(datei, 1, 2);
        le(datei, 32, 2); /* Bit je Punkt */
        le(datei, eintrag_laenge(seiten[i]), 4);
        le(datei, ort, 4);
        ort += eintrag_laenge(seiten[i]);
    }
    for (i = 0; i < anzahl; i++) {
        const uint32_t s = seiten[i];

        eb_symbol_zeichnen(bild, (int)s, 0);
        le(datei, 40, 4);
        le(datei, s, 4);
        le(datei, 2 * s, 4); /* Bild und Maske übereinander */
        le(datei, 1, 2);
        le(datei, 32, 2);
        for (x = 0; x < 6; x++) {
            le(datei, 0, 4);
        }
        for (y = s; y-- > 0;) { /* von unten nach oben */
            for (x = 0; x < s; x++) {
                const uint8_t *p = bild + 4 * (y * s + x);

                fputc(p[2], datei);
                fputc(p[1], datei);
                fputc(p[0], datei);
                fputc(p[3], datei);
            }
        }
        for (y = s; y-- > 0;) { /* Maske: 1 = durchsichtig */
            for (x = 0; x < maskenzeile(s); x++) {
                uint32_t bit, byte = 0;

                for (bit = 0; bit < 8; bit++) {
                    const uint32_t px = 8 * x + bit;

                    byte = 2 * byte + (px < s && bild[4 * (y * s + px) + 3] == 0);
                }
                fputc((int)byte, datei);
            }
        }
    }
    fehler = ferror(datei);
    if (fclose(datei) != 0 || fehler) {
        fprintf(stderr, "Schreibfehler: %s\n", name);
        return 1;
    }
    return 0;
}

static int png(const char *name, int seite, int rand)
{
    eb_symbol_zeichnen(bild, seite, rand);
    return png_schreiben(name, bild, 4 * seite, seite, seite, NULL, 0, NULL);
}

int main(int anzahl, char **worte)
{
    eb_grafik_start();
    if (anzahl == 3 && strcmp(worte[1], "mac") == 0) {
        return png(worte[2], SEITE_MAX, MAC_RAND);
    }
    if (anzahl == 3 && strcmp(worte[1], "windows") == 0) {
        return ico_schreiben(worte[2]);
    }
    if (anzahl == 4 && strcmp(worte[1], "linux") == 0) {
        const int seite = atoi(worte[2]);

        if (seite >= 16 && seite <= 512) {
            return png(worte[3], seite, 0);
        }
    }
    fprintf(stderr, "Aufruf: programmsymbol mac Ausgabe.png | linux SEITE Ausgabe.png | windows Ausgabe.ico\n");
    return 2;
}
