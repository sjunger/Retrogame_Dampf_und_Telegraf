#include "png.h"

#include <stdint.h>
#include <stdio.h>

#include "eb_crc32.h"

#define BREITE_MAX 1024
#define ZEILE_MAX (1 + 4 * BREITE_MAX) /* Filterangabe, dann bis zu 4 Byte je Punkt */

static void be32(uint8_t *ziel, uint32_t wert)
{
    ziel[0] = (uint8_t)(wert >> 24);
    ziel[1] = (uint8_t)(wert >> 16);
    ziel[2] = (uint8_t)(wert >> 8);
    ziel[3] = (uint8_t)wert;
}

/* Schreibt Bytes und rechnet sie in die Prüfsumme des Abschnitts ein */
static void raus(FILE *datei, uint32_t *crc, const uint8_t *daten, uint32_t laenge)
{
    *crc = eb_crc32_bytes(*crc, daten, laenge);
    fwrite(daten, 1, laenge, datei);
}

static void beginnen(FILE *datei, uint32_t *crc, const char *art, uint32_t laenge)
{
    uint8_t kopf[4];

    be32(kopf, laenge);
    fwrite(kopf, 1, 4, datei);
    *crc = EB_CRC32_START;
    raus(datei, crc, (const uint8_t *)art, 4);
}

static void beenden(FILE *datei, uint32_t crc)
{
    uint8_t ende[4];

    be32(ende, eb_crc32_ende(crc));
    fwrite(ende, 1, 4, datei);
}

int png_schreiben(const char *name, const unsigned char *punkte, int zeile, int breite, int hoehe,
                  const unsigned char farben[][3], int anzahl, const unsigned char *deckkraft)
{
    static const uint8_t kennung[8] = {137, 'P', 'N', 'G', 13, 10, 26, 10};
    const int bytes = farben == NULL ? 4 : 1; /* je Punkt */
    const uint32_t laenge = 1 + (uint32_t)(bytes * breite); /* Bytes je Zeile */
    uint8_t puffer[ZEILE_MAX];
    uint8_t kopf[13] = {0};
    uint32_t crc, a = 1, b = 0; /* a und b: Adler-32 */
    FILE *datei;
    int x, y, fehler;

    if (breite < 1 || breite > BREITE_MAX || hoehe < 1
        || (farben != NULL && (anzahl < 1 || anzahl > 256))) {
        fprintf(stderr, "Bildgröße ist nicht möglich: %s\n", name);
        return 1;
    }
    datei = fopen(name, "wb");
    if (datei == NULL) {
        perror(name);
        return 1;
    }
    fwrite(kennung, 1, sizeof(kennung), datei);
    be32(kopf, (uint32_t)breite);
    be32(kopf + 4, (uint32_t)hoehe);
    kopf[8] = 8; /* Bit je Punkt */
    kopf[9] = farben == NULL ? 6 : 3; /* 6: rot, grün, blau, Deckkraft, 3: mit Farbtabelle */
    beginnen(datei, &crc, "IHDR", sizeof(kopf));
    raus(datei, &crc, kopf, sizeof(kopf));
    beenden(datei, crc);
    if (farben != NULL) {
        beginnen(datei, &crc, "PLTE", 3 * (uint32_t)anzahl);
        raus(datei, &crc, &farben[0][0], 3 * (uint32_t)anzahl);
        beenden(datei, crc);
    }
    if (farben != NULL && deckkraft != NULL) {
        beginnen(datei, &crc, "tRNS", (uint32_t)anzahl);
        raus(datei, &crc, deckkraft, (uint32_t)anzahl);
        beenden(datei, crc);
    }

    /* Jede Zeile ist ein eigener, nicht komprimierter Block */
    beginnen(datei, &crc, "IDAT", 2 + (uint32_t)hoehe * (5 + laenge) + 4);
    raus(datei, &crc, (const uint8_t *)"\x78\x01", 2);
    for (y = 0; y < hoehe; y++) {
        uint8_t block[5];
        uint32_t i;

        block[0] = (uint8_t)(y == hoehe - 1); /* 1 = letzter */
        block[1] = (uint8_t)laenge;
        block[2] = (uint8_t)(laenge >> 8);
        block[3] = (uint8_t)~block[1];
        block[4] = (uint8_t)~block[2];
        raus(datei, &crc, block, sizeof(block));
        puffer[0] = 0;
        for (x = 0; x < bytes * breite; x++) {
            puffer[1 + x] = punkte[y * zeile + x];
        }
        for (i = 0; i < laenge; i++) {
            a = (a + puffer[i]) % 65521;
            b = (b + a) % 65521;
        }
        raus(datei, &crc, puffer, laenge);
    }
    be32(puffer, (b << 16) | a);
    raus(datei, &crc, puffer, 4);
    beenden(datei, crc);
    beginnen(datei, &crc, "IEND", 0);
    beenden(datei, crc);

    fehler = ferror(datei);
    if (fclose(datei) != 0 || fehler) {
        fprintf(stderr, "Schreibfehler: %s\n", name);
        return 1;
    }
    return 0;
}
