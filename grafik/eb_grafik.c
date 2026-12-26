#include "eb_grafik.h"

/* Dieselben wie eb_bild früher: müssen sich vom Gelände abheben */
static const uint8_t feste[G_ENDE - EB_FARBEN][3] = {
    {153, 34, 187}, {255, 136, 0}, {0, 187, 187},                              /* Gegner */
    {124, 158, 78}, {114, 148, 71}, {138, 170, 88}, {84, 112, 56},             /* Wiese, Waldboden */
    {30, 62, 40}, {48, 88, 48}, {74, 116, 56}, {112, 150, 74},                 /* Laub */
    {22, 48, 42}, {34, 72, 54}, {56, 98, 66}, {84, 126, 82},                   /* Tanne */
    {92, 100, 54}, {118, 120, 62}, {142, 140, 76}, {170, 164, 96}, {196, 188, 124}, /* Hang */
    {74, 68, 70}, {104, 96, 94}, {138, 130, 122}, {172, 164, 152}, {206, 200, 186}, /* Fels */
    {196, 176, 122}, {38, 76, 118}, {52, 98, 142}, {74, 126, 168}, {144, 188, 212}, /* Wasser */
    {70, 98, 50}, {24, 20, 24}, {62, 50, 48}, {244, 240, 228},
    {186, 62, 42}, {136, 40, 34}, {214, 102, 70},
    {232, 218, 184}, {190, 170, 136}, {160, 84, 62}, {116, 58, 48},
    {108, 112, 126}, {74, 78, 94}, {166, 154, 136}, {132, 120, 106},
    {92, 66, 48}, {208, 212, 216}, {222, 178, 74}, {150, 106, 62}, {112, 76, 46},
    {248, 148, 48}, {226, 196, 96}, {196, 160, 70}, {40, 36, 40}, {140, 72, 52},
    {222, 218, 212}, {188, 184, 180},
    {92, 134, 178}, {126, 162, 194}, {168, 192, 204}, {210, 214, 200},         /* Himmel */
    {238, 204, 152}, {112, 140, 138}, {92, 122, 108},                          /* Abendrot, ferne Berge */
    {36, 74, 50}, {54, 104, 66}, {104, 150, 98},                               /* Lokgrün */
    {52, 40, 32}, {98, 80, 62}, {146, 126, 98}, {190, 172, 140}, {226, 212, 182}, /* Zeitungsbild */
};

static uint8_t palette[EB_G_FARBEN][3];

/* 28 Bögen zwischen zwei Richtungen, dann 8 Strahlen aus der Mitte */
#define BOEGEN 28
static eb_linie vorlagen[BOEGEN + 8];

const uint8_t *eb_grafik_farbe(uint8_t farbe)
{
    return palette[farbe];
}

uint8_t eb_grafik_blass(uint8_t farbe)
{
    return farbe >= G_WIESE && farbe < G_ENDE ? (uint8_t)(farbe + EB_G_BLASS) : farbe;
}

uint8_t eb_grafik_naechste(int r, int g, int b, uint8_t von, uint8_t bis)
{
    int32_t bester = 1000000;
    uint8_t wahl = von;

    for (; von < bis; von++) {
        const int32_t dr = r - palette[von][0], dg = g - palette[von][1], db = b - palette[von][2];
        const int32_t weit = 2 * dr * dr + 4 * dg * dg + 3 * db * db;

        if (weit < bester) {
            bester = weit;
            wahl = von;
        }
    }
    return wahl;
}

uint8_t eb_grafik_wurf(int a, int b, int c)
{
    uint32_t h = (uint32_t)a * 73856093U ^ (uint32_t)b * 19349663U ^ (uint32_t)c * 83492791U;

    h ^= h >> 13;
    h *= 0x5BD1E995U;
    h ^= h >> 15;
    return (uint8_t)(h >> 8);
}

int eb_grafik_wurzel(int32_t zahl)
{
    int32_t w = 0, bit = (int32_t)1 << 14;

    for (; bit > 0; bit >>= 1) {
        if ((w + bit) * (w + bit) <= zahl) {
            w += bit;
        }
    }
    return (int)w;
}

/* --- Linien --- */

static const int8_t richtung_x[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static const int8_t richtung_y[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

#define SCHRITTE 32

/* Maße in 1/16 Punkt, der Ursprung ist die Mitte des Felds. b = 8: Strahl aus
   der Mitte in Richtung a, sonst Bogen vom Rand bei a zum Rand bei b */
static void vorlage_rechnen(eb_linie *l, int a, int b)
{
    int32_t px[SCHRITTE + 1], py[SCHRITTE + 1], strecke[SCHRITTE + 1];
    int32_t laenge, teil;
    int i, x, y;

    for (i = 0; i <= SCHRITTE; i++) {
        const int32_t t = i, u = SCHRITTE - i;

        if (b == 8) {
            px[i] = richtung_x[a] * 128 * t / SCHRITTE;
            py[i] = richtung_y[a] * 128 * t / SCHRITTE;
        } else {
            px[i] = (richtung_x[a] * u * u + richtung_x[b] * t * t) / 8;
            py[i] = (richtung_y[a] * u * u + richtung_y[b] * t * t) / 8;
        }
        strecke[i] = i == 0 ? 0 : strecke[i - 1]
                                      + eb_grafik_wurzel((px[i] - px[i - 1]) * (px[i] - px[i - 1])
                                                         + (py[i] - py[i - 1]) * (py[i] - py[i - 1]));
    }
    /* Schwellen etwa alle 4 Punkte, am Rand des Felds immer ein halber Abstand */
    laenge = strecke[SCHRITTE] > 0 ? strecke[SCHRITTE] : 1;
    teil = laenge / ((laenge + 32) / 64 > 0 ? (laenge + 32) / 64 : 1);
    for (y = 0; y < EB_LINIE_SEITE; y++) {
        for (x = 0; x < EB_LINIE_SEITE; x++) {
            const int32_t mx = (x - EB_LINIE_SEITE / 2) * 16 + 8, my = (y - EB_LINIE_SEITE / 2) * 16 + 8;
            int32_t bester = 1000000, wo = 0, rest;

            for (i = 0; i <= SCHRITTE; i++) {
                const int32_t d = (mx - px[i]) * (mx - px[i]) + (my - py[i]) * (my - py[i]);

                if (d < bester) {
                    bester = d;
                    wo = strecke[i];
                }
            }
            bester = eb_grafik_wurzel(bester);
            /* Jenseits des Feldrands geht das Nachbarfeld weiter */
            for (i = b == 8 ? SCHRITTE : 0; i <= SCHRITTE; i += SCHRITTE) {
                const int r = i == 0 || b == 8 ? a : b;

                if ((mx - px[i]) * richtung_x[r] + (my - py[i]) * richtung_y[r] > 0) {
                    bester = 255;
                }
            }
            rest = wo % teil - teil / 2;
            l->abstand[y][x] = (uint8_t)(bester > 255 ? 255 : bester);
            l->schwelle[y][x] = (uint8_t)(rest >= -9 && rest < 9);
        }
    }
}

static int bogen(int a, int b)
{
    return a * (15 - a) / 2 + b - a - 1;
}

int eb_grafik_linien(uint8_t richtungen, const eb_linie *linien[8])
{
    int anzahl = 0, erste = 8, zweite = 8, i;

    for (i = 0; i < 8; i++) {
        if (((richtungen >> i) & 1) != 0) {
            linien[anzahl++] = &vorlagen[BOEGEN + i];
            if (anzahl == 1) {
                erste = i;
            }
            zweite = i;
        }
    }
    if (anzahl == 2) {
        linien[0] = &vorlagen[bogen(erste, zweite)];
        return 1;
    }
    return anzahl;
}

int eb_grafik_gleise(uint8_t richtungen, const eb_linie *linien[EB_MAX_GLEISLINIEN])
{
    int anzahl = 0, a, b;
    uint8_t versorgt = 0;

    for (a = 0; a < 8; a++) {
        for (b = a + 3; b < 8; b++) {
            if (((richtungen >> a) & (richtungen >> b) & 1) != 0 && b - a <= 5) {
                linien[anzahl++] = &vorlagen[bogen(a, b)];
                versorgt = (uint8_t)(versorgt | 1 << a | 1 << b);
            }
        }
    }
    for (a = 0; a < 8; a++) {
        if ((((richtungen & ~versorgt) >> a) & 1) != 0) {
            linien[anzahl++] = &vorlagen[BOEGEN + a];
        }
    }
    return anzahl;
}

void eb_grafik_start(void)
{
    int i, k;

    for (i = 0; i < EB_G_FARBEN; i++) {
        for (k = 0; k < 3; k++) {
            /* Blass: zu zwei Dritteln Papier */
            palette[i][k] = i < EB_FARBEN ? (uint8_t)(eb_farben[i][k] * 17)
                            : i < G_ENDE ? feste[i - EB_FARBEN][k]
                                         : (uint8_t)((palette[i - EB_G_BLASS][k]
                                                      + 2 * eb_farben[EB_FARBE_PAPIER][k] * 17) / 3);
        }
    }
    for (k = 0; k < 3; k++) {
        /* Neben Papier und Holz wirkt reines Weiß bläulich */
        palette[EB_FARBE_WEISS][k] = palette[G_WEISS][k];
    }
    for (i = 0; i < 8; i++) {
        vorlage_rechnen(&vorlagen[BOEGEN + i], i, 8);
        for (k = i + 1; k < 8; k++) {
            vorlage_rechnen(&vorlagen[bogen(i, k)], i, k);
        }
    }
}
