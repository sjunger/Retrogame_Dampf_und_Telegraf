#include "eb_kacheln.h"

#include "eb_zufall.h"

#define SEITE 16

const uint8_t eb_farben[EB_FARBEN][3] = {
    {1, 1, 1},    /* 0 Schwarz */
    {14, 13, 11}, /* 1 Papier */
    {3, 2, 2},    /* 2 Text */
    {12, 10, 7},  /* 3 Leiste */
    {9, 11, 6},   /* 4 Wiese hell */
    {8, 10, 5},   /* 5 Wiese dunkel */
    {2, 5, 3},    /* 6 Laub dunkel */
    {4, 7, 4},    /* 7 Laub hell */
    {11, 9, 5},   /* 8 Hügel hell */
    {8, 6, 3},    /* 9 Hügel dunkel, Holz */
    {10, 10, 10}, /* 10 Fels hell */
    {6, 6, 6},    /* 11 Fels dunkel */
    {3, 6, 11},   /* 12 Wasser */
    {6, 9, 13},   /* 13 Wasser hell */
    {11, 3, 2},   /* 14 Dach */
    {14, 14, 14}  /* 15 Weiß */
};

static void punkt(uint8_t *punkte, int8_t x, int8_t y, uint8_t farbe)
{
    if (x >= 0 && x < SEITE && y >= 0 && y < SEITE) {
        punkte[(uint16_t)y * SEITE + (uint16_t)x] = farbe;
    }
}

static void linie(uint8_t *punkte, int8_t x, int8_t y, int8_t laenge, uint8_t farbe)
{
    for (; laenge > 0; laenge--) {
        punkt(punkte, x++, y, farbe);
    }
}

/* Grundfläche mit einzelnen Punkten in einer zweiten Farbe */
static void grund(uint8_t *punkte, eb_zufall *z, uint8_t farbe, uint8_t tupfer, uint8_t anzahl)
{
    uint16_t i;

    for (i = 0; i < SEITE * SEITE; i++) {
        punkte[i] = farbe;
    }
    for (; anzahl > 0; anzahl--) {
        punkte[eb_zufall_bis(z, SEITE * SEITE)] = tupfer;
    }
}

static void baum(uint8_t *punkte, int8_t x, int8_t y)
{
    static const int8_t breite[7] = {1, 3, 3, 5, 5, 7, 7};
    int8_t i;

    for (i = 0; i < 7; i++) {
        const int8_t halb = (int8_t)(breite[i] / 2);

        linie(punkte, (int8_t)(x - halb), (int8_t)(y + i), breite[i], 6);
        linie(punkte, (int8_t)(x - halb), (int8_t)(y + i), halb, 7);
    }
    punkt(punkte, x, (int8_t)(y + 7), 9);
}

/* Kuppe oder Gipfel: links hell, rechts im Schatten */
static void erhebung(uint8_t *punkte, int8_t x, int8_t y, const int8_t *halb, int8_t zeilen,
                     uint8_t hell, uint8_t dunkel)
{
    int8_t i;

    for (i = 0; i < zeilen; i++) {
        linie(punkte, (int8_t)(x - halb[i]), (int8_t)(y + i), halb[i], hell);
        linie(punkte, x, (int8_t)(y + i), halb[i], dunkel);
    }
}

static void haus(uint8_t *punkte, int8_t x, int8_t y)
{
    linie(punkte, (int8_t)(x + 2), y, 2, 14);
    linie(punkte, (int8_t)(x + 1), (int8_t)(y + 1), 4, 14);
    linie(punkte, x, (int8_t)(y + 2), 6, 14);
    linie(punkte, (int8_t)(x + 1), (int8_t)(y + 3), 4, 1);
    linie(punkte, (int8_t)(x + 1), (int8_t)(y + 4), 4, 1);
    linie(punkte, (int8_t)(x + 1), (int8_t)(y + 5), 4, 1);
    punkt(punkte, (int8_t)(x + 2), (int8_t)(y + 4), 2);
    punkt(punkte, (int8_t)(x + 2), (int8_t)(y + 5), 2);
}

void eb_kachel_erzeugen(uint8_t nummer, uint8_t *punkte)
{
    static const int8_t huegel[6] = {2, 4, 5, 6, 6, 7};
    static const int8_t berg[12] = {1, 1, 2, 2, 3, 4, 4, 5, 6, 6, 7, 8};
    const uint8_t art = (uint8_t)(nummer / EB_KACHEL_VARIANTEN);
    const int8_t v = (int8_t)(nummer % EB_KACHEL_VARIANTEN);
    eb_zufall z;
    int8_t i;

    eb_zufall_start(&z, (uint32_t)nummer * 7919 + 1);
    grund(punkte, &z, 4, 5, 14);

    switch (art) {
    case EB_WALD:
        grund(punkte, &z, 5, 7, 20);
        baum(punkte, (int8_t)(4 + v % 2), (int8_t)(0 + v / 2));
        baum(punkte, (int8_t)(12 - v / 2), (int8_t)(2 - v % 2));
        baum(punkte, (int8_t)(7 + v % 3), (int8_t)(8 - v % 2));
        break;
    case EB_HUEGEL:
        erhebung(punkte, (int8_t)(7 + v % 2), (int8_t)(3 + v), huegel, 6, 8, 9);
        break;
    case EB_BERG:
        erhebung(punkte, (int8_t)(7 + v % 3), (int8_t)(2 + v / 2), berg, 12, 10, 11);
        erhebung(punkte, (int8_t)(7 + v % 3), (int8_t)(2 + v / 2), berg, 4, 15, 10);
        break;
    case EB_FLUSS:
        grund(punkte, &z, 12, 12, 0);
        for (i = 0; i < 4; i++) {
            linie(punkte, (int8_t)eb_zufall_bis(&z, 12), (int8_t)(2 + 4 * i), 4, 13);
        }
        break;
    case EB_STADT:
        haus(punkte, 1, (int8_t)(1 + v % 2));
        haus(punkte, 9, (int8_t)(2 - v % 2));
        haus(punkte, (int8_t)(4 + v / 2), 9);
        break;
    default:
        break;
    }
}

uint8_t eb_kachel_nummer(const eb_karte *karte, uint8_t x, uint8_t y)
{
    const uint8_t variante = (uint8_t)((x * 3 + y * 5 + ((x ^ y) >> 2)) & (EB_KACHEL_VARIANTEN - 1));

    return (uint8_t)(eb_karte_art(karte, eb_karte_feld(x, y)) * EB_KACHEL_VARIANTEN + variante);
}
