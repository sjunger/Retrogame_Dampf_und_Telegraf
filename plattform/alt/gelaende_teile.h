/* Was gelaende.c und gelaende_256.c gemeinsam brauchen: Zellen kopieren, Nachbarn
   lesen, Verlauf der Flüsse. Nur dort einbinden. */
#ifndef EB_GELAENDE_TEILE_H
#define EB_GELAENDE_TEILE_H

#include "gelaende.h"

typedef uint32_t __attribute__((may_alias)) doppelwort;
typedef uint16_t __attribute__((may_alias)) wort;

/* Eine Stadt steht auf der Wiese */
static const uint8_t art_von[8] = {EB_EBENE, EB_WALD, EB_HUEGEL, EB_BERG, EB_FLUSS, EB_EBENE, EB_EBENE, EB_EBENE};

/* Alle Flussarme eines Felds in 4 x 4 Punkten, wie bei den Gleisen */
static uint16_t fluss_weit[256];

/* Nachbarn eines Felds, zeilenweise, das Feld selbst ist Nummer 4 */
#define MITTE 4

static void kopieren(uint16_t *ziel, const uint16_t *quelle)
{
    doppelwort *z = (doppelwort *)(void *)ziel;
    const doppelwort *q = (const doppelwort *)(const void *)quelle;
    uint8_t i;
#if EB_EBENEN == 8
    uint8_t k;
#endif

#if EB_EBENEN == 8 /* so kurz, dass die Schleife im 68020 Platz findet */
    for (i = 8; i > 0; i--) {
#pragma GCC unroll 8
        for (k = 0; k < 8; k++) {
            *z++ = *q++;
        }
    }
#else
#pragma GCC unroll 64
    for (i = 0; i < 8 * EB_EBENEN; i++) {
        *z++ = *q++;
    }
#endif
}

/* Außerhalb der Karte geht es so weiter wie am Rand */
static void nachbarn_lesen(const eb_karte *karte, uint8_t x, uint8_t y, uint8_t n[9])
{
    const uint8_t *g = &karte->gelaende[((uint16_t)y << 8) | x];
    const int16_t oben = (int16_t)(y > 0 ? -256 : 0);
    const int16_t unten = (int16_t)(y + 1 < EB_KARTE_HOEHE ? 256 : 0);
    const int16_t links = (int16_t)(x > 0 ? -1 : 0);
    const int16_t rechts = (int16_t)(x < EB_KARTE_BREITE - 1 ? 1 : 0);
    const uint8_t *z = g + oben;

    n[0] = art_von[z[links] & 7];
    n[1] = art_von[z[0] & 7];
    n[2] = art_von[z[rechts] & 7];
    n[3] = art_von[g[links] & 7];
    n[4] = art_von[g[0] & 7];
    n[5] = art_von[g[rechts] & 7];
    z = g + unten;
    n[6] = art_von[z[links] & 7];
    n[7] = art_von[z[0] & 7];
    n[8] = art_von[z[rechts] & 7];
}

/* Wohin der Fluss von diesem Flussfeld aus weitergeht, je Richtung ein Bit.
   Schräg nur, wo es nicht auch gerade um die Ecke geht. breit: Vier Flussfelder im
   Quadrat sind eine breite Stelle, je Ecke NO, SO, SW, NW ein Bit */
static uint8_t flussarme(const eb_karte *karte, uint8_t x, uint8_t y, uint8_t *breit)
{
#define FLUSS(wo) ((g[wo] & 7) == EB_FLUSS)
    const uint8_t *g = &karte->gelaende[((uint16_t)y << 8) | x];
    /* Außerhalb der Karte geht der Fluss so weiter wie am Rand */
    const int16_t oben = (int16_t)(y > 0 ? -256 : 0);
    const int16_t unten = (int16_t)(y + 1 < EB_KARTE_HOEHE ? 256 : 0);
    const int16_t links = (int16_t)(x > 0 ? -1 : 0);
    const int16_t rechts = (int16_t)(x < EB_KARTE_BREITE - 1 ? 1 : 0);
    const uint8_t n = FLUSS(oben), o = FLUSS(rechts), s = FLUSS(unten), w = FLUSS(links);
    uint8_t da = (uint8_t)(n | (o << 2) | (s << 4) | (w << 6));
    uint8_t b = 0;

    if (n == o && FLUSS(oben + rechts)) {
        da = (uint8_t)(da | (n ? 0 : 0x02));
        b = n;
    }
    if (s == o && FLUSS(unten + rechts)) {
        da = (uint8_t)(da | (s ? 0 : 0x08));
        b = (uint8_t)(b | (s << 1));
    }
    if (s == w && FLUSS(unten + links)) {
        da = (uint8_t)(da | (s ? 0 : 0x20));
        b = (uint8_t)(b | (s << 2));
    }
    if (n == w && FLUSS(oben + links)) {
        da = (uint8_t)(da | (n ? 0 : 0x80));
        b = (uint8_t)(b | (n << 3));
    }
    *breit = b;
    return da;
#undef FLUSS
}

static void fluesse_vorbereiten(void)
{
    static const uint16_t je_richtung[8] = {0x6600, 0x3600, 0x0770, 0x0663,
                                            0x0666, 0x066C, 0x0EE0, 0xC660};
    uint16_t w;
    uint8_t r;

    for (w = 0; w < 256; w++) {
        fluss_weit[w] = 0x0660;
        for (r = 0; r < 8; r++) {
            if (((w >> r) & 1) != 0) {
                fluss_weit[w] |= je_richtung[r];
            }
        }
    }
}

#endif
