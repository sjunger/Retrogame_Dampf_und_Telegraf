#include "bmp.h"

#include <stdio.h>

#define KOPF 54

static void le32(unsigned char *ziel, unsigned long wert)
{
    int i;

    for (i = 0; i < 4; i++) {
        ziel[i] = (unsigned char)((wert >> (8 * i)) & 255);
    }
}

int bmp_schreiben(const char *name, const unsigned char *punkte, int breite, int hoehe, int faktor,
                  const unsigned char farben[][3])
{
    const int b = breite * faktor;
    const int h = hoehe * faktor;
    const int fuellung = (4 - b * 3 % 4) % 4; /* Zeilen enden auf 4 Byte */
    unsigned char kopf[KOPF] = {'B', 'M'};
    FILE *datei = fopen(name, "wb");
    int x, y, fehler;

    if (datei == NULL) {
        perror(name);
        return 1;
    }
    le32(kopf + 2, KOPF + (unsigned long)(b * 3 + fuellung) * (unsigned long)h);
    le32(kopf + 10, KOPF);
    le32(kopf + 14, 40);
    le32(kopf + 18, (unsigned long)b);
    le32(kopf + 22, (unsigned long)h);
    kopf[26] = 1;
    kopf[28] = 24;
    fwrite(kopf, 1, KOPF, datei);
    for (y = h - 1; y >= 0; y--) { /* BMP beginnt mit der untersten Zeile */
        for (x = 0; x < b; x++) {
            const unsigned char *f = farben[punkte[(y / faktor) * breite + x / faktor]];

            fputc(f[2], datei);
            fputc(f[1], datei);
            fputc(f[0], datei);
        }
        for (x = 0; x < fuellung; x++) {
            fputc(0, datei);
        }
    }
    fehler = ferror(datei);
    if (fclose(datei) != 0 || fehler) {
        fprintf(stderr, "Schreibfehler: %s\n", name);
        return 1;
    }
    return 0;
}
