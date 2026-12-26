#include "eb_lokbild.h"

typedef struct {
    uint8_t laenge;    /* Lok ohne Tender. Alle x zählen vom hinteren Ende */
    uint8_t rad_x[6];  /* 0 = kein Rad mehr */
    uint8_t rad_r[6];
    uint8_t gekuppelt; /* so viele Räder sind Treibräder, ab dem ersten */
    uint8_t kessel_von;
    uint8_t kessel_mitte; /* Höhe über der Schiene */
    uint8_t kessel_r;
    uint8_t schlot_x;
    uint8_t schlot_oben;
    uint8_t dom_x[2]; /* 0 = keiner */
    uint8_t haus;     /* 0 = offen, 1 = Schutzwand, 2 = Führerhaus */
    uint8_t tender;
    uint8_t tenderachsen;
    uint8_t schwarz; /* 1 = nur noch der Rahmen ist rot, der Kessel schwarz */
} bauart;

/* Achsfolgen nach docs/phase4-quellen.md, Formen vereinfacht */
static const bauart loks[EB_LOKBILDER] = {
    /* Wupper, 1A1 */
    {35, {17, 7, 28}, {5, 3, 3}, 1, 8, 13, 4, 29, 27, {11, 0}, 0, 20, 2, 0},
    /* Borsig Beuth, 1A1 */
    {41, {20, 8, 33}, {5, 3, 3}, 1, 9, 14, 4, 34, 28, {15, 0}, 1, 23, 2, 0},
    /* Crampton, 2A: das große Rad ganz hinten */
    {47, {9, 27, 39}, {7, 4, 4}, 1, 12, 13, 4, 40, 28, {27, 0}, 1, 25, 3, 0},
    /* Hartmann 1B */
    {47, {10, 22, 36}, {5, 5, 3}, 2, 13, 16, 5, 40, 28, {28, 0}, 2, 27, 3, 0},
    /* Borsig 1B */
    {50, {11, 25, 41}, {6, 6, 3}, 2, 14, 17, 5, 43, 29, {31, 0}, 2, 28, 3, 0},
    /* Preußische G 3, C */
    {51, {11, 23, 35}, {4, 4, 4}, 3, 15, 17, 5, 44, 28, {29, 0}, 2, 31, 3, 0},
    /* Preußische S 1, 1B */
    {54, {13, 28, 45}, {6, 6, 3}, 2, 16, 18, 5, 47, 29, {33, 0}, 2, 33, 3, 0},
    /* Preußische S 3, 2'B */
    {62, {14, 29, 45, 54}, {6, 6, 3, 3}, 2, 17, 19, 6, 52, 29, {33, 0}, 2, 38, 4, 0},
    /* Preußische G 8, D */
    {61, {12, 23, 34, 45}, {4, 4, 4, 4}, 4, 16, 19, 6, 51, 28, {28, 39}, 2, 35, 3, 1},
    /* Preußische P 8, 2'C */
    {70, {15, 28, 41, 53, 62}, {5, 5, 5, 3, 3}, 3, 18, 20, 6, 60, 29, {32, 45}, 2, 41, 4, 1}};

/* links/oben-Kasten, y zählt nach oben ab der Schiene */
static void kasten(const eb_flaeche *f, int x, int y, int breite, int hoehe, uint8_t farbe)
{
    int i, j;

    for (j = y - hoehe + 1; j <= y; j++) {
        for (i = x; i < x + breite; i++) {
            eb_g_punkt(f, i, j, farbe);
        }
    }
}

static void rad(const eb_flaeche *f, int x, int y, int r, uint8_t speichen)
{
    const int my = y - r; /* Radius 5 ist 11 Punkte hoch */
    int i, j;

    for (j = -r; j <= r; j++) {
        for (i = -r; i <= r; i++) {
            const int d = i * i + j * j;

            if (d > r * r + r / 2 + 1) {
                continue;
            }
            if (d > (r - 1) * (r - 1) + 1) {
                eb_g_punkt(f, x + i, my + j, j < -1 && i < 1 ? G_STAHL : G_SCHWARZ);
            } else if (i == 0 || j == 0 || (r > 4 && (i == j || i == -j))) {
                eb_g_punkt(f, x + i, my + j, speichen);
            } else {
                eb_g_punkt(f, x + i, my + j, G_KOHLE);
            }
        }
    }
    eb_g_punkt(f, x, my, G_STAHL);
}

static void dom(const eb_flaeche *f, int x, int unten, uint8_t hell, uint8_t dunkel)
{
    kasten(f, x - 2, unten, 5, 3, hell);
    kasten(f, x - 1, unten - 3, 3, 1, hell);
    kasten(f, x + 1, unten, 2, 3, dunkel);
}

static void kessel(const eb_flaeche *f, int links, int rechts, int mitte, int r, uint8_t schwarz)
{
    int j;

    for (j = -r; j <= r; j++) {
        const uint8_t gruen = j < -r + 2 ? G_GRUEN3 : j < 1 ? G_GRUEN2 : G_GRUEN;
        const uint8_t dunkel = j < -r + 1 ? G_STAHL : j < -r + 3 ? G_SCHIEFER2 : G_KOHLE;

        kasten(f, links, mitte + j, rechts - links, 1, schwarz ? dunkel : gruen);
        kasten(f, rechts - 9, mitte + j, 9, 1, dunkel); /* Rauchkammer */
    }
    for (j = links + 4; j < rechts - 10; j += 8) { /* Kesselbänder */
        kasten(f, j, mitte + r, 1, 2 * r + 1, schwarz ? G_SCHIEFER2 : G_MESSING);
    }
    kasten(f, rechts, mitte + r - 2, 1, 2 * r - 3, G_SCHWARZ);
}

static void tender(const eb_flaeche *f, int x, int y, const bauart *b)
{
    const uint8_t farbe = b->schwarz ? G_KOHLE : G_GRUEN2;
    const int hoch = b->kessel_mitte - 6 > 9 ? 11 : 9;
    int i;

    for (i = 0; i < b->tenderachsen; i++) {
        rad(f, x + 4 + i * (b->tender - 9) / (b->tenderachsen - 1), y - 1, 3, G_ROT);
    }
    kasten(f, x, y - 6, b->tender - 1, 2, G_ROT2);
    kasten(f, x + 1, y - 8, b->tender - 3, hoch, farbe);
    kasten(f, x + 1, y - 8, b->tender - 3, 2, b->schwarz ? G_SCHWARZ : G_GRUEN);
    kasten(f, x + 1, y - 7 - hoch, b->tender - 3, 1, b->schwarz ? G_SCHIEFER : G_MESSING);
    for (i = 3; i < b->tender - 5; i++) { /* Kohlen */
        kasten(f, x + i, y - 8 - hoch, 1, 1 + eb_grafik_wurf(i / 2, 3, 3) % 3, G_KOHLE);
        if (eb_grafik_wurf(i, 5, 5) < 60) {
            eb_g_punkt(f, x + i, y - 8 - hoch, G_SCHIEFER);
        }
    }
}

int eb_lokbild_schornstein(uint8_t art)
{
    const bauart *b = &loks[art < EB_LOKBILDER ? art : EB_LOKBILDER - 1];

    return b->laenge - b->schlot_x;
}

int eb_lokbild_lok(const eb_flaeche *f, int x, int y, uint8_t art)
{
    const bauart *b = &loks[art < EB_LOKBILDER ? art : EB_LOKBILDER - 1];
    const int l = x - b->laenge;
    const int mitte = y - b->kessel_mitte, r = b->kessel_r;
    const int vorn = l + b->schlot_x + 5;
    int i;

    tender(f, l - b->tender, y, b);
    kasten(f, l + 4, y - 6, b->laenge - 6, 3, G_ROT2); /* Rahmen */
    kasten(f, l + 2, y - 8, b->laenge - 4, 1, G_DUNKEL);
    kasten(f, x - 3, y - 5, 2, 5, G_ROT); /* Pufferbohle */
    kasten(f, x - 1, y - 7, 1, 2, G_STAHL);
    kasten(f, l + b->kessel_von - 2, y - 7, 9, b->kessel_mitte - 5, b->schwarz ? G_KOHLE : G_GRUEN); /* Feuerbüchse */
    kessel(f, l + b->kessel_von, vorn, mitte, r, b->schwarz);
    if (b->haus == 2) { /* Umlauf über den Rädern */
        kasten(f, l + b->kessel_von, y - 2 * b->rad_r[0] - 2, vorn - l - b->kessel_von + 2, 1, G_SCHWARZ);
        kasten(f, vorn - 7, y - 7, 5, 2 * b->rad_r[0] - 5, G_KOHLE); /* Kesselstütze */
    }
    kasten(f, l - 2, y - 7, 5, 1, G_SCHWARZ); /* Kupplung zum Tender */
    for (i = 0; i < 6 && b->rad_x[i] != 0; i++) {
        rad(f, l + b->rad_x[i], y - 1, b->rad_r[i], G_ROT);
    }
    /* Zylinder und Stangen */
    {
        const int achse = y - 1 - b->rad_r[0] + 1;
        const int zyl = l + b->schlot_x - 3;
        const int letztes = l + b->rad_x[b->gekuppelt - 1];

        kasten(f, l + b->rad_x[0], achse, zyl - l - b->rad_x[0], 1, G_STAHL);
        if (b->gekuppelt > 1) {
            kasten(f, l + b->rad_x[0], achse + 1, letztes - l - b->rad_x[0] + 1, 1, G_STAHL);
        }
        kasten(f, zyl, achse + 2, 9, 5, b->schwarz ? G_KOHLE : G_GRUEN);
        kasten(f, zyl, achse - 2, 9, 1, b->schwarz ? G_SCHIEFER : G_MESSING);
    }
    for (i = 0; i < 2; i++) {
        if (b->dom_x[i] != 0) {
            dom(f, l + b->dom_x[i], mitte - r - 1, b->schwarz ? G_SCHIEFER2 : G_MESSING,
                b->schwarz ? G_KOHLE : G_KORN2);
        }
    }
    /* Schornstein: die frühen schlank mit Kranz, die späten kurz und dick */
    {
        const int dick = b->haus < 2 ? 3 : 5;
        const int oben = y - b->schlot_oben;

        kasten(f, l + b->schlot_x - dick / 2, mitte - r, dick, mitte - r - oben + 1, G_KOHLE);
        eb_g_punkt(f, l + b->schlot_x - dick / 2, mitte - r - 2, G_SCHIEFER);
        kasten(f, l + b->schlot_x - dick / 2 - 1, oben + 1, dick + 2, 2, b->schwarz ? G_SCHWARZ : G_MESSING);
    }
    if (b->haus == 0) {
        kasten(f, l + 3, y - 9, 1, 9, G_MESSING); /* Geländer */
        kasten(f, l + 3, y - 17, 5, 1, G_MESSING);
    } else {
        const int oben = b->haus == 1 ? mitte - r - 4 : y - b->schlot_oben + 1;
        const int hoch = y - 8 - oben;

        if (b->haus == 1) { /* Schutzwand mit rundem Fenster */
            kasten(f, l + b->kessel_von - 1, y - 9, 2, hoch, G_GRUEN);
            kasten(f, l + b->kessel_von - 1, oben + 2, 2, 2, G_HIMMEL4);
            kasten(f, l + 2, y - 9, b->kessel_von - 3, 6, G_GRUEN2);
        } else {
            const int breit = b->kessel_von - 1;

            kasten(f, l + 2, y - 8, breit, hoch, b->schwarz ? G_KOHLE : G_GRUEN2);
            kasten(f, l + 2, y - 8, breit, 2, b->schwarz ? G_SCHWARZ : G_GRUEN);
            kasten(f, l + breit - 6, oben + 7, 6, 5, G_HIMMEL4);
            kasten(f, l + breit - 3, oben + 7, 1, 5, G_DUNKEL);
            kasten(f, l + 2, oben + 11, 3, 8, G_SCHWARZ); /* Einstieg */
            kasten(f, l, oben + 1, breit + 4, 2, G_SCHWARZ);
            kasten(f, l + 1, oben - 1, breit + 2, 1, G_SCHIEFER);
        }
    }
    kasten(f, x - 4, y - 9, 2, 3, G_MESSING); /* Laterne */
    return b->laenge + b->tender;
}

/* --- Wagen --- */

#define WAGEN 27

static void offen(const eb_flaeche *f, int l, int y, uint8_t ladung, uint8_t glanz, uint8_t leer)
{
    int i;

    for (i = 2; i < WAGEN - 3 && !leer; i++) {
        const int rand = i - 2 < WAGEN - 4 - i ? i - 2 : WAGEN - 4 - i;
        const int hoch = 1 + (rand > 4 ? 3 : rand * 3 / 4) + eb_grafik_wurf(i, 1, ladung) % 2;

        kasten(f, l + i, y - 13, 1, hoch, ladung);
        if (eb_grafik_wurf(i, 2, ladung) < 110) {
            eb_g_punkt(f, l + i, y - 12 - hoch, glanz);
        }
    }
    kasten(f, l + 1, y - 6, WAGEN - 3, 8, G_HOLZ);
    kasten(f, l + 1, y - 13, WAGEN - 3, 1, G_KORN2);
    kasten(f, l + 1, y - 9, WAGEN - 3, 1, G_HOLZ2);
    for (i = 1; i < WAGEN - 2; i += 8) {
        kasten(f, l + i, y - 6, 1, 8, G_HOLZ2);
    }
}

static void gedeckt(const eb_flaeche *f, int l, int y, uint8_t hell, uint8_t dunkel)
{
    int i;

    kasten(f, l + 1, y - 6, WAGEN - 3, 14, hell);
    for (i = 3; i < WAGEN - 3; i += 3) {
        kasten(f, l + i, y - 7, 1, 12, dunkel);
    }
    kasten(f, l + 9, y - 6, 8, 12, dunkel); /* Schiebetür */
    kasten(f, l + 10, y - 7, 6, 10, hell);
    kasten(f, l, y - 20, WAGEN - 1, 1, G_DUNKEL);
    kasten(f, l + 1, y - 21, WAGEN - 3, 1, G_SCHIEFER);
}

int eb_lokbild_wagen(const eb_flaeche *f, int x, int y, uint8_t ware, uint8_t leer)
{
    const int l = x - WAGEN;
    int i;

    rad(f, l + 6, y - 1, 3, G_ROT2);
    rad(f, l + WAGEN - 8, y - 1, 3, G_ROT2);
    kasten(f, l, y - 5, WAGEN - 1, 1, G_SCHWARZ);
    kasten(f, l + WAGEN - 1, y - 5, 1, 1, G_STAHL); /* Kupplung */
    switch (ware) {
    case 0: /* Post */
        gedeckt(f, l, y, G_KORN, G_KORN2);
        kasten(f, l + 11, y - 11, 4, 3, G_WEISS); /* Brief */
        eb_g_punkt(f, l + 12, y - 12, G_ROT);
        eb_g_punkt(f, l + 13, y - 12, G_ROT);
        break;
    case 1: /* Passagiere: Abteilwagen */
        kasten(f, l + 1, y - 6, WAGEN - 3, 14, G_ROT2);
        kasten(f, l + 1, y - 12, WAGEN - 3, 1, G_MESSING);
        for (i = 3; i < WAGEN - 5; i += 4) {
            kasten(f, l + i, y - 14, 3, 4, leer ? G_SCHIEFER2 : G_HIMMEL4);
            if (!leer) {
                kasten(f, l + i + 1, y - 14, 1, 2, G_DUNKEL); /* Reisende */
            }
            kasten(f, l + i + 3, y - 7, 1, 11, G_ZIEGEL2);
        }
        kasten(f, l, y - 20, WAGEN - 1, 1, G_DUNKEL);
        kasten(f, l + 1, y - 21, WAGEN - 3, 1, G_STAHL);
        break;
    case 2: /* Kohle */
        offen(f, l, y, G_KOHLE, G_SCHIEFER, leer);
        break;
    case 3: /* Eisenerz */
        offen(f, l, y, G_ERZ, G_ROT3, leer);
        break;
    case 4: /* Stahl: Träger auf einem Flachwagen */
        kasten(f, l + 1, y - 6, WAGEN - 3, 2, G_HOLZ2);
        for (i = 0; i < 3 && !leer; i++) {
            kasten(f, l + 2 + i, y - 8 - 2 * i, WAGEN - 5 - 2 * i, 2, i % 2 != 0 ? G_STAHL : G_SCHIEFER);
        }
        kasten(f, l + 5, y - 8, 1, 7, G_DUNKEL);
        kasten(f, l + WAGEN - 7, y - 8, 1, 7, G_DUNKEL);
        break;
    case 5: /* Wolle: Ballen */
        offen(f, l, y, G_WEISS, G_RAUCH2, leer);
        break;
    case 6: /* Textilien */
        gedeckt(f, l, y, G_WASSER2, G_WASSER);
        break;
    case 7: /* Getreide */
        offen(f, l, y, G_KORN, G_WEISS, leer);
        break;
    case 8: /* Lebensmittel */
        gedeckt(f, l, y, G_PUTZ, G_PUTZ2);
        break;
    default: /* Maschinen: Kiste und Schwungrad */
        kasten(f, l + 1, y - 6, WAGEN - 3, 2, G_HOLZ2);
        if (!leer) {
            kasten(f, l + 3, y - 8, 10, 9, G_HOLZ);
            kasten(f, l + 3, y - 12, 10, 1, G_HOLZ2);
            kasten(f, l + 7, y - 8, 1, 9, G_HOLZ2);
            rad(f, l + 18, y - 8, 5, G_SCHIEFER);
        }
        break;
    }
    return WAGEN;
}
