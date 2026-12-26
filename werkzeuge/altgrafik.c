/* Kartengrafik für Amiga OCS (32 Farben) und Atari ST (16 Farben) im Stil "Ruhig",
   siehe docs/stilprobe-alt.md, und für Amiga AGA (256 Farben) wie am Desktop.
   Läuft beim Build am Rechner.

     altgrafik Zielordner

   Ergebnis: eb_altgrafik.h und eb_altgrafik.c. Häuser, Gleise und Züge zeichnet
   grafik/ wie am Desktop, mit 256 Farben auch das Gelände, das übrige steht hier. Alles wird in Stücke von
   16 x 16 Punkten geschnitten, aus denen plattform/alt/ die Karte zusammensetzt.
   Dazu gepackte Bilder für Leisten und Fenster (plattform/alt/schmuck.c) und die
   Titelbilder titel_amiga.bld, titel_aga.bld, titel_st.bld und titel_sw.bld. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_bauten.h"
#include "eb_grafik.h"
#include "eb_landschaft.h"
#include "eb_lokbild.h"
#include "eb_schmuck.h"
#include "eb_szene.h"
#include "eb_zeichnen.h"

#define F 16
#define FREI 255 /* hier wird nichts gezeichnet */

/* --- Farben --- */

/* Je Kanal eine Ziffer: Amiga 0 bis F, Atari ST 0 bis 7. Die Plätze 0 bis 15
   haben in Fenstern und Text feste Aufgaben, siehe eb_kacheln.h, 16 bis 18 sind
   die Gegner. 21 und 22 braucht der Mauszeiger des Amiga: Schwarz und Weiß. */
static const uint16_t paletten[2][32] = {
    {0x111, 0xEDB, 0x322, 0xCA7, 0x8A5, 0x794, 0x243, 0x574, 0xBA6, 0x643, 0xBAA,
     0x667, 0x369, 0x6AC, 0xB42, 0xFFE, 0x92B, 0xF80, 0x0BB, 0x353, 0x795, 0x111,
     0xFFF, 0x985, 0xDC8, 0x964, 0x832, 0x763, 0x544, 0x988, 0xDA4, 0x354},
    {0x000, 0x765, 0x211, 0x653, 0x453, 0x342, 0x121, 0x232, 0x553, 0x421, 0x555,
     0x333, 0x135, 0x356, 0x621, 0x777}};

/* Mit 16 Farben von Hand bestimmt */
static const uint8_t von_hand_16[][2] = {
    {G_WIESE, 4}, {G_WIESE2, 5}, {G_WIESE3, 4}, {G_BODEN, 5},
    {G_LAUB, 6}, {G_LAUB1, 7}, {G_LAUB2, 5}, {G_LAUB3, 4},
    {G_TANNE, 6}, {G_TANNE1, 6}, {G_TANNE2, 7}, {G_TANNE3, 5},
    {G_HANG, 5}, {G_HANG1, 5}, {G_HANG2, 8}, {G_HANG3, 3}, {G_HANG4, 3},
    {G_FELS, 2}, {G_FELS1, 11}, {G_FELS2, 10}, {G_FELS3, 10}, {G_FELS4, 15},
    {G_UFER, 3}, {G_TIEF, 12}, {G_WASSER, 12}, {G_WASSER2, 12}, {G_WASSER3, 13},
    {G_HIMMEL, 13}, {G_HIMMEL2, 13}, {G_HIMMEL3, 13}, {G_HIMMEL4, 13}, {G_FERN, 7}, {G_FERN2, 7},
    {G_GRUEN, 6}, {G_GRUEN2, 7}, {G_GRUEN3, 5},
    {G_SCHATTEN, 7}, {G_SCHWARZ, 0}, {G_DUNKEL, 2}, {G_WEISS, 15}, {G_ROT, 14}, {G_ROT2, 9},
    {G_ROT3, 14}, {G_PUTZ, 1}, {G_PUTZ2, 3}, {G_ZIEGEL, 9}, {G_ZIEGEL2, 2}, {G_SCHIEFER, 11},
    {G_SCHIEFER2, 2}, {G_SCHOTTER, 10}, {G_SCHOTTER2, 10}, {G_SCHWELLE, 9}, {G_STAHL, 10},
    {G_MESSING, 3}, {G_HOLZ, 9}, {G_HOLZ2, 2}, {G_GLUT, 14}, {G_KORN, 3}, {G_KORN2, 8},
    {G_KOHLE, 0}, {G_ERZ, 9}, {G_RAUCH, 15}, {G_RAUCH2, 10}};
/* Mit 32 Farben gilt die ähnlichste, bis auf diese: Kuppen müssen sich vom
   Boden abheben */
static const uint8_t von_hand_32[][2] = {{G_HANG, 9}, {G_HANG1, 27}, {G_HANG3, 8}};

static uint8_t platz[EB_G_FARBEN]; /* Farbe der Grafik -> Platz in der Palette */

static int32_t weite(uint16_t rgb, const uint8_t *c)
{
    const int32_t r = (rgb >> 8) * 17 - c[0], g = (rgb >> 4 & 15) * 17 - c[1], b = (rgb & 15) * 17 - c[2];

    return 2 * r * r + 4 * g * g + 3 * b * b;
}

static void farben_zuordnen(int ebenen)
{
    int i, a;

    for (i = 0; i < EB_G_FARBEN; i++) {
        int32_t bester = INT32_MAX;

        platz[i] = (uint8_t)i;
        for (a = 0; ebenen == 5 && i >= G_WIESE && a < 32; a++) {
            const int32_t w = weite(paletten[0][a], eb_grafik_farbe((uint8_t)i));

            if ((a < 16 || a > 18) && a != 21 && a != 22 && w < bester) {
                bester = w;
                platz[i] = (uint8_t)a;
            }
        }
    }
    for (i = 0; ebenen == 4 && i < (int)(sizeof(von_hand_16) / 2); i++) {
        platz[von_hand_16[i][0]] = von_hand_16[i][1];
    }
    for (i = 0; ebenen == 5 && i < (int)(sizeof(von_hand_32) / 2); i++) {
        platz[von_hand_32[i][0]] = von_hand_32[i][1];
    }
}

/* --- Stücke --- */

static uint8_t bild[48 * 48];
static const eb_flaeche flaeche = {bild, 48, 0, 48};
static const eb_flaeche feld = {bild, F, 0, F};

static void leeren(void)
{
    memset(bild, FREI, sizeof(bild));
}

#define MAX_STUECKE 600
#define MAX_WORTE 65000
static uint16_t worte[MAX_WORTE];
static int anzahl_worte, anzahl_stuecke, ebenen;
static struct {
    int ab, von, zeilen;
} stuecke[MAX_STUECKE];

/* Schneidet 16 x hoehe Punkte aus dem Bild. Je Zeile die Maske (mit 8 Bitplanes
   zweimal, dann kann der 68020 mit 32 Bit rechnen) und ein Wort je Bitplane, mit fuellung >= 0 dazu alle Punkte dieser Farbe. Leere Zeilen oben
   und unten fallen weg. */
static void stueck(int breite, int x0, int y0, int hoehe, int fuellung)
{
    const int maske = ebenen == 8 ? 2 : 1;
    int von = hoehe, bis = 0, x, y, e;

    for (y = 0; y < hoehe; y++) {
        for (x = 0; x < F; x++) {
            if (bild[(y0 + y) * breite + x0 + x] != FREI) {
                von = von < y ? von : y;
                bis = y + 1;
            }
        }
    }
    if (von >= bis) {
        von = bis = 0;
    }
    if (anzahl_stuecke == MAX_STUECKE || anzahl_worte + (bis - von) * (maske + ebenen + 1) > MAX_WORTE) {
        fprintf(stderr, "altgrafik: zu viele Stuecke\n");
        exit(1);
    }
    stuecke[anzahl_stuecke].ab = anzahl_worte;
    stuecke[anzahl_stuecke].von = von;
    stuecke[anzahl_stuecke++].zeilen = bis - von;
    for (y = von; y < bis; y++) {
        uint16_t *z = &worte[anzahl_worte];

        memset(z, 0, (size_t)(maske + ebenen + 1) * sizeof(*z));
        for (x = 0; x < F; x++) {
            const uint8_t farbe = bild[(y0 + y) * breite + x0 + x];
            const uint16_t bit = (uint16_t)(0x8000 >> x);

            if (farbe == FREI) {
                continue;
            }
            z[0] = (uint16_t)(z[0] | bit);
            z[maske - 1] = z[0];
            for (e = 0; e < ebenen; e++) {
                if (((platz[farbe] >> e) & 1) != 0) {
                    z[maske + e] = (uint16_t)(z[maske + e] | bit);
                }
            }
            if (farbe == fuellung) {
                z[maske + ebenen] = (uint16_t)(z[maske + ebenen] | bit);
            }
        }
        anzahl_worte += maske + ebenen + (fuellung >= 0);
    }
}

static void strich(const eb_flaeche *f, int x, int y, int breite, uint8_t farbe)
{
    for (; breite > 0; breite--) {
        eb_g_punkt(f, x++, y, farbe);
    }
}

static void kasten(const eb_flaeche *f, int x, int y, int breite, int hoehe, uint8_t farbe)
{
    for (; hoehe > 0; hoehe--) {
        strich(f, x, y++, breite, farbe);
    }
}

/* --- Gelände, nahe Stufe. x, y ist der Fuß --- */

/* 0 bis 3 = dunkel bis hell */
static const char *const laub[] = {
    "...1111...", "..122221..", ".12333221.", ".12332221.", "1123222211", "1122222111", ".11221110.",
    ".01111100.", "..000000..", 0};
static const char *const tanne[] = {
    "....2....", "....21...", "...221...", "...2211..", "..22110..", "..222110.", ".2221110.", ".22111100",
    "222111100", "..00000..", 0};

static void muster(const eb_flaeche *f, int x, int y, const char *const *zeilen, uint8_t farbe)
{
    int i;

    for (; *zeilen != NULL; zeilen++, y++) {
        for (i = 0; (*zeilen)[i] != 0; i++) {
            if ((*zeilen)[i] != '.') {
                eb_g_punkt(f, x + i, y, (uint8_t)(farbe + (*zeilen)[i] - '0'));
            }
        }
    }
}

/* Kuppe mit glatten Flächen, das Licht kommt von links oben */
static void kuppe(const eb_flaeche *f, int x, int y)
{
    static const uint8_t halb[8] = {3, 5, 6, 7, 7, 8, 8, 8};
    int i, j;

    for (j = 0; j < 8; j++) {
        for (i = -halb[j]; i <= halb[j]; i++) {
            const int licht = -2 * i - 3 * (j - 3);

            eb_g_punkt(f, x + i, y - 7 + j, licht > 8 ? G_HANG4 : licht > -9 ? G_HANG3 : G_HANG1);
        }
    }
    strich(f, x - 6, y + 1, 16, G_HANG);
}

static void gipfel(const eb_flaeche *f, int x, int y)
{
    int i, j;

    for (j = 0; j < 15; j++) {
        const int w = (j * 9 + 5) / 15;
        const int grat = j < 5 || j > 8 ? 0 : 1; /* zwischen Licht und Schatten */

        for (i = -w; i <= w; i++) {
            uint8_t farbe = i < grat ? (i + j / 2 < -1 ? G_FELS3 : G_FELS2) : G_FELS1;

            if (j < 3) {
                farbe = i < grat ? G_WEISS : G_FELS3;
            }
            eb_g_punkt(f, x + i, y - 14 + j, i == w ? G_FELS : farbe);
        }
    }
    strich(f, x - 8, y + 1, 19, G_FELS);
}

/* Alles, was von einem Feld aus wächst. a, b: Spalte und Zeile, gerade oder
   ungerade. Was über das Feld hinausragt, gehört zu den Nachbarn. Nach unten
   ragt nichts hinaus. */
static void gewaechs(int art, int a, int b)
{
    static const int8_t baum_x[4] = {3, 11, 7, 15}, baum_y[4] = {6, 7, 13, 14};
    int i;

    leeren();
    if (art == EB_HUEGEL) {
        kuppe(&flaeche, F + (b == 0 ? 3 : 11), F + 10 + 4 * (a ^ b));
    } else if (art == EB_BERG) {
        gipfel(&flaeche, F + (b == 0 ? 3 : 11) + a, F + 12 + 2 * a);
    }
    for (i = 0; art == EB_WALD && i < 4; i++) {
        const int x = F + baum_x[i] + (a ^ b), y = F + baum_y[i];

        strich(&flaeche, x - 3, y + 1, 8, G_LAUB);
        if ((a * 2 + b * 3 + i) % 4 == 1) {
            muster(&flaeche, x - 4, y - 9, tanne, G_TANNE);
        } else {
            muster(&flaeche, x - 5, y - 8, laub, G_LAUB);
        }
    }
}

/* --- Gelände mit 256 Farben, gezeichnet vom Desktop --- */

/* Eine Karte, auf der überall dasselbe ist. Ab Feld 8, 8 ist der Rand weit weg */
static eb_karte probekarte;

static const eb_karte *ueberall(int art)
{
    memset(probekarte.gelaende, art, sizeof(probekarte.gelaende));
    return &probekarte;
}

static void gewaechs_256(int art, int a, int b)
{
    leeren();
    eb_landschaft_bewuchs(&flaeche, ueberall(art), 8 + a, 8 + b, F, F);
}

static void zellen_schreiben(FILE *f, const uint8_t *punkte)
{
    int x, y, e;

    fprintf(f, "{");
    for (y = 0; y < F; y++) {
        fprintf(f, "{");
        for (e = 0; e < 8; e++) {
            int wort = 0;

            for (x = 0; x < F; x++) {
                wort |= ((punkte[y * F + x] >> e) & 1) << (15 - x);
            }
            fprintf(f, "0x%X,", (unsigned)wort);
        }
        fprintf(f, "},");
    }
    fprintf(f, "},\n    ");
}

/* Muster, die ganze Zellen der weiten und mittleren Stufe füllen, je 2 x 2 Zellen */
static void kleines_gelaende_256(FILE *f)
{
    int stufe, art, zelle, x, y, i;

    fprintf(f, "\n};\nconst uint16_t eb_ag_klein[2][4][4][16][EB_EBENEN] __attribute__((aligned(4))) = {");
    for (stufe = 2; stufe <= 3; stufe++) {
        const int seite = 1 << stufe;

        fprintf(f, "\n    {");
        for (art = 0; art < 4; art++) {
            const eb_karte *k = ueberall(art);

            fprintf(f, "{");
            for (zelle = 0; zelle < 4; zelle++) {
                uint8_t punkte[F * F], ein_feld[F * F];

                for (y = 0; y < F; y += seite) {
                    for (x = 0; x < F; x += seite) {
                        eb_landschaft_feld(k, (uint8_t)(8 + ((zelle & 1) * F + x) / seite),
                                           (uint8_t)(8 + ((zelle >> 1) * F + y) / seite), seite, ein_feld);
                        for (i = 0; i < seite; i++) {
                            memcpy(&punkte[(y + i) * F + x], &ein_feld[i * seite], (size_t)seite);
                        }
                    }
                }
                zellen_schreiben(f, punkte);
            }
            fprintf(f, "},");
        }
        fprintf(f, "},");
    }
    fprintf(f, "\n};\n");
}

static void gelaende_256(FILE *f)
{
    int nr, a, i, x, y, stufe;

    fprintf(f, "/* Boden ohne Bewuchs: Wiese und Hang, je 4 x 4 Felder */\n"
               "const uint16_t eb_ag_boden[2][16][16][EB_EBENEN] __attribute__((aligned(4))) = {");
    for (nr = 0; nr < 2; nr++) {
        fprintf(f, "\n    {");
        for (a = 0; a < 16; a++) {
            uint8_t punkte[F * F];

            eb_landschaft_feld(ueberall(EB_EBENE), (uint8_t)(8 + (a & 3)), (uint8_t)(8 + (a >> 2)), F, punkte);
            for (i = 0; nr == 1 && i < F * F; i++) { /* wie in eb_landschaft.c */
                punkte[i] = eb_grafik_wurf((a & 3) * F + i % F, (a >> 2) * F + i / F, 7) < 128 ? G_HANG2
                                                                                               : G_HANG1;
            }
            zellen_schreiben(f, punkte);
        }
        fprintf(f, "},");
    }
    fprintf(f, "\n};\n/* Übergänge: je Viertel (NO, SO, SW, NW) und Nachbarn die Punkte, die dazugehören */\n");
    for (stufe = 4; stufe >= 2; stufe--) {
        static const int8_t seite_x[4] = {1, 1, -1, -1}, seite_y[4] = {-1, 1, 1, -1};
        const int halb = 1 << stufe >> 1, schritt = F >> stufe;

        fprintf(f, "const uint8_t eb_ag_rand%s[4][16][%d] = {",
                stufe == 4 ? "" : stufe == 3 ? "_mittel" : "_weit", stufe == 4 ? 8 : 4);
        for (nr = 0; nr < 4; nr++) {
            fprintf(f, "\n    {");
            for (a = 0; a < 16; a++) {
                uint8_t n[3][3] = {{0}};

                /* Bit 0 das Feld selbst, 1 daneben, 2 darüber oder darunter, 3 schräg */
                n[1][1] = a & 1;
                n[1][1 + seite_x[nr]] = a >> 1 & 1;
                n[1 + seite_y[nr]][1] = a >> 2 & 1;
                n[1 + seite_y[nr]][1 + seite_x[nr]] = a >> 3 & 1;
                fprintf(f, "{");
                for (y = 0; y < halb; y++) {
                    int byte = 0;

                    for (x = 0; x < halb; x++) {
                        byte = byte << 1
                               | eb_landschaft_uebergang((const uint8_t (*)[3])n,
                                                         (x + (seite_x[nr] > 0 ? halb : 0)) * schritt,
                                                         (y + (seite_y[nr] > 0 ? halb : 0)) * schritt, 1 << 1);
                    }
                    fprintf(f, "0x%X,", (unsigned)byte);
                }
                fprintf(f, "},");
            }
            fprintf(f, "},");
        }
        fprintf(f, "\n};\n");
    }
    fprintf(f, "/* Gras im Ufersand */\nconst uint16_t eb_ag_ufergras[16] = {");
    for (y = 0; y < F; y++) {
        int wort = 0;

        for (x = 0; x < F; x++) {
            wort = wort << 1 | (eb_grafik_wurf(x, y, 11) >= 205);
        }
        fprintf(f, "0x%X,", (unsigned)wort);
    }
    fprintf(f, "};\n/* Dunkler Schotter */\nconst uint16_t eb_ag_schotter[16] = {");
    for (y = 0; y < F; y++) {
        int wort = 0;

        for (x = 0; x < F; x++) {
            wort = wort << 1 | (eb_grafik_wurf(x, y, 13) < 76);
        }
        fprintf(f, "0x%X,", (unsigned)wort);
    }
    fprintf(f, "};\n/* Kurze helle Wellen, je 4 x 4 Felder */\nconst uint16_t eb_ag_wellen[16][16] = {");
    for (a = 0; a < 16; a++) {
        fprintf(f, "{");
        for (y = 0; y < F; y++) {
            int wort = 0;

            for (x = 0; x < F; x++) {
                wort = wort << 1 | (eb_grafik_wurf(((a & 3) * F + x) / 3, ((a >> 2) * F + y) % 32, 9) < 22);
            }
            fprintf(f, "0x%X,", (unsigned)wort);
        }
        fprintf(f, "},\n    ");
    }
    fprintf(f, "};\n");
}

/* --- Gelände, mittlere und weite Stufe: je Art eine Zelle, die sich wiederholt */

static uint8_t kleines_gelaende(int stufe, int art, int x, int y)
{
    static const char *const kronen[] = {"1221", "2331", "1210", "0100"};
    static const char *const huegel[] = {"........", "........", "..443...", ".44331..", "4433311.", ".......",
                                         "........", "........"};
    static const char *const berge[] = {"...w....", "..w21...", "..321...", ".33211..", ".32211..",
                                        "3322111.", "3222111.", "........"};
    static const char *const huegel_weit[] = {"........", ".441....", "........", "........",
                                              "........", ".....441", "........", "........"};
    static const char *const berge_weit[] = {".w......", "331.....", "3311....", "........",
                                             ".....w..", "....331.", "....3311", "........"};
    char c;

    switch (art) {
    case EB_WALD:
        if (stufe == 3) {
            return (uint8_t)(G_LAUB + kronen[y & 3][(x + (y & 4) / 2) & 3] - '0');
        }
        x += (y & 2) != 0 ? 2 : 0;
        return (y & 1) == 0 ? ((x & 3) == 0 ? G_LAUB2 : G_LAUB1) : (x & 3) == 1 ? G_LAUB : G_LAUB1;
    case EB_HUEGEL:
        c = stufe == 3 ? huegel[y & 7][(x + (y & 8) / 2) & 7] : huegel_weit[y & 7][x & 7];
        return c >= '0' && c <= '9' ? (uint8_t)(G_HANG + c - '0') : G_HANG2;
    case EB_BERG:
        c = stufe == 3 ? berge[y & 7][(x + (y & 8) / 2) & 7] : berge_weit[y & 7][x & 7];
        return c == 'w' ? G_WEISS : c >= '0' && c <= '9' ? (uint8_t)(G_FELS + c - '0') : G_HANG2;
    default:
        return stufe == 3 && ((x == 3 && y == 4) || (x == 11 && y == 12)) ? G_WIESE2 : G_WIESE;
    }
}

/* --- Städte --- */

#define BETRIEBE 8
#define HAEUSER 12 /* 0 Kirche, 1 bis 7 kleine Häuser, 8 bis 11 Mietshäuser */

static void viertel_nah(int nr)
{
    leeren();
    if (nr == 0) {
        eb_bauten_kirche(&feld, 1, 6 - 1);
        return;
    }
    if (nr >= 8) {
        eb_bauten_stadthaus(&feld, nr & 1 ? 1 : 3, 5, nr);
        return;
    }
    /* Zwei Häuser versetzt, bei zweien nur eins */
    if (nr != 3) {
        eb_bauten_haus(&feld, nr & 1 ? 0 : 6, nr == 6 ? 0 : 1, nr);
    }
    if (nr != 5) {
        eb_bauten_haus(&feld, nr & 1 ? 6 : 0, 6, nr * 5 + 2);
    }
}

static void haus_mittel(int x, int y, int n, int gross)
{
    const int schiefer = gross || n % 3 == 1;

    kasten(&feld, x + 1, y + 4 + gross, 4, 1, G_SCHATTEN);
    kasten(&feld, x, y + 2, 4, 2 + gross, n % 4 == 0 ? G_ZIEGEL : G_PUTZ);
    if (gross && ebenen == 8) { /* Fenster */
        eb_g_punkt(&feld, x + 1, y + 3, G_DUNKEL);
        eb_g_punkt(&feld, x + 3, y + 3, G_DUNKEL);
    }
    strich(&feld, x, y, 4, schiefer ? G_SCHIEFER : G_ROT);
    strich(&feld, x, y + 1, 4, schiefer ? G_SCHIEFER2 : G_ROT2);
}

static void viertel_mittel(int nr)
{
    leeren();
    if (nr == 0) {
        haus_mittel(3, 3, 1, 0);
        kasten(&feld, 1, 2, 2, 5, G_PUTZ);
        kasten(&feld, 1, 0, 1, 2, G_SCHIEFER);
        kasten(&feld, 2, 0, 1, 2, G_SCHIEFER2);
    } else if (nr >= 8) {
        haus_mittel(nr & 1 ? 3 : 0, 0, nr, 1);
        haus_mittel(nr & 1 ? 0 : 3, 2, nr + 1, 1);
    } else {
        if (nr != 3) {
            haus_mittel(nr & 1 ? 0 : 3, 0, nr, 0);
        }
        if (nr != 5) {
            haus_mittel(nr & 1 ? 3 : 0, 3, nr * 5 + 2, 0);
        }
    }
}

static void viertel_weit(int nr)
{
    const uint8_t dach = nr >= 8 || nr == 0 ? G_SCHIEFER : G_ROT;
    const int x = nr & 1;

    leeren();
    kasten(&feld, x, 0, 2, 1, dach);
    kasten(&feld, x, 1, 2, 1, G_PUTZ);
    if (nr != 3 && nr != 5) {
        kasten(&feld, 2 - x, 2, 2, 1, nr % 3 == 1 ? G_SCHIEFER : dach);
        kasten(&feld, 2 - x, 3, 2, 1, G_PUTZ);
    }
}

/* Betriebe belegen 2 x 2 Felder. Die mittlere Stufe hat eigene, kleine Bilder */
static void betrieb_mittel(int art, int x, int y)
{
    int i;

    if (art == 2) { /* Schäferei */
        kasten(&feld, x - 5, y - 4, 11, 6, G_HOLZ);
        kasten(&feld, x - 4, y - 3, 9, 4, G_WIESE3);
        strich(&feld, x - 3, y - 2, 2, G_WEISS);
        strich(&feld, x + 1, y - 1, 2, G_WEISS);
        strich(&feld, x + 3, y - 3, 2, G_WEISS);
        return;
    }
    if (art == 6) { /* Mühle */
        kasten(&feld, x - 1, y - 5, 3, 6, G_PUTZ);
        for (i = -3; i <= 3; i++) {
            eb_g_punkt(&feld, x + i, y - 5 + i, G_DUNKEL);
            eb_g_punkt(&feld, x + i, y - 5 - i, G_DUNKEL);
        }
        return;
    }
    strich(&feld, x - 4, y + 1, 9, G_SCHATTEN);
    kasten(&feld, x - 4, y - 2, 8, 3, art == 3 ? G_HOLZ : G_ZIEGEL);
    kasten(&feld, x - 4, y - 4, 8, 2, art == 3 ? G_ROT : G_SCHIEFER);
    if (art == 3) { /* Bauernhof */
        for (i = 0; i < 5; i++) {
            strich(&feld, x - 8, y - 3 + i, 4, i & 1 ? G_KORN2 : G_KORN);
        }
    } else if (art < 2) { /* Zeche, Erzgrube */
        for (i = 0; i < 8; i++) {
            eb_g_punkt(&feld, x - 5 - i / 4, y - 7 + i, G_HOLZ2);
        }
        kasten(&feld, x - 6, y - 8, 2, 2, G_DUNKEL);
        kasten(&feld, x + 5, y - 1, 3, 2, art == 0 ? G_KOHLE : G_ERZ);
    } else {
        kasten(&feld, x + 4, y - 7, 1, 8, G_ZIEGEL2);
        kasten(&feld, x + 5, y - 8, 2, 2, G_RAUCH2);
        if (art == 4) {
            strich(&feld, x - 2, y - 1, 3, G_GLUT);
        }
    }
}

/* Bahnhofsgebäude auf einem Feld. Das Dach färbt das Spiel ein */
static void bahnhof_nah(void)
{
    int i;

    leeren();
    kasten(&feld, 1, 15, 15, 1, G_SCHATTEN);
    kasten(&feld, 0, 8, 15, 7, G_PUTZ);
    kasten(&feld, 14, 8, 1, 7, G_PUTZ2);
    for (i = 2; i <= 12; i += 5) {
        kasten(&feld, i, 10, 2, 3, G_DUNKEL);
    }
    kasten(&feld, 7, 11, 2, 4, G_HOLZ2);
    kasten(&feld, 0, 3, 16, 5, G_SCHWARZ);
    kasten(&feld, 1, 4, 14, 1, G_WEISS);
    kasten(&feld, 1, 5, 14, 2, G_ROT);
    kasten(&feld, 5, 0, 5, 5, G_SCHWARZ); /* Uhr */
    kasten(&feld, 6, 1, 3, 3, G_WEISS);
    eb_g_punkt(&feld, 7, 2, G_SCHWARZ);
}

static void bahnhof_mittel(void)
{
    leeren();
    kasten(&feld, 0, 0, 8, 8, G_SCHWARZ);
    kasten(&feld, 1, 1, 6, 3, G_ROT);
    kasten(&feld, 1, 4, 6, 3, G_WEISS);
    eb_g_punkt(&feld, 2, 5, G_DUNKEL);
    eb_g_punkt(&feld, 5, 5, G_DUNKEL);
}

/* --- Fahrzeuge --- */

#define MARKE 16 /* Farbe des ersten Gegners: steht für alle Firmen */

static void fahrzeug(int stufe, int nr)
{
    static const int8_t dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    /* 0 bis 7 Lok je Richtung, 8 bis 11 Güterwagen, 12 bis 15 Personenwagen */
    const int r = nr & 7 & (nr < 8 ? 7 : 3);
    const eb_blick b = {{bild, F, 0, F}, 0, 0, stufe};
    const int mitte = 8 << (8 - stufe);
    int x, y;

    leeren();
    if (stufe > 2) {
        eb_bauten_fahrzeug(&b, mitte, mitte, dx[r] * 64, dy[r] * 64,
                           nr < 8 ? EB_LOK : nr < 12 ? 0 : 1, MARKE);
        return;
    }
    for (y = -8; y < 8; y++) { /* weit: nur ein Strich */
        for (x = -8; x < 8; x++) {
            const int schraeg = dx[r] != 0 && dy[r] != 0;
            int l = abs(x * dx[r] + y * dy[r]), q = abs(x * dy[r] - y * dx[r]);

            if (schraeg) {
                l = l * 5 / 7;
                q = q * 5 / 7;
            }
            if (l <= 2 && q <= 1) {
                bild[(y + 8) * F + x + 8] = nr < 8 ? MARKE : nr < 12 ? G_MESSING : G_PUTZ;
            }
        }
    }
}

/* --- Linien: Flüsse und Gleise --- */

/* Nummer einer Linie: 0 bis 7 von der Mitte in eine Richtung, danach Bögen */
#define MAX_LINIEN 40
static int linie_a[MAX_LINIEN], linie_b[MAX_LINIEN], anzahl_linien;

static void linien_nummerieren(void)
{
    int a, b, runde;

    for (a = 0; a < 8; a++) {
        linie_a[a] = a;
        linie_b[a] = 8;
    }
    anzahl_linien = 8;
    for (runde = 0; runde < 2; runde++) { /* erst alle, die auch Gleise haben */
        for (a = 0; a < 8; a++) {
            for (b = a + 2; b < 8 && b - a <= 6; b++) {
                if ((b - a >= 3 && b - a <= 5) == (runde == 0)) {
                    linie_a[anzahl_linien] = a;
                    linie_b[anzahl_linien++] = b;
                }
            }
        }
    }
}

static const eb_linie *linie(int nr)
{
    const eb_linie *l[8];

    (void)eb_grafik_linien((uint8_t)(1 << linie_a[nr] | (linie_b[nr] < 8 ? 1 << linie_b[nr] : 0)), l);
    return l[0];
}

enum { M_UFER, M_WASSER, FLUSSMASKEN,
       M_BETT = FLUSSMASKEN, M_SCHWELLE, M_SCHIENE, M_BETT2, M_SCHWELLE2, M_SCHIENE2, M_KANTE, M_STEIG,
       M_MITTE,
       MASKEN,
       M_BAND /* 4 Bänder eines Flusses wie am Desktop: Ufer, Rand, Wasser, helle Mitte */ };

static int in_maske(int maske, const eb_linie *l, int x, int y)
{
    const int d = l->abstand[y][x], s = l->schwelle[y][x];

    switch (maske) {
    case M_BAND: return d < 102;
    case M_BAND + 1: return d < 83;
    case M_BAND + 2: return d < 69;
    case M_BAND + 3: return d < 42;
    case M_UFER: return d < 95;
    case M_WASSER: return d < 84;
    case M_BETT: return d < 64;
    case M_SCHWELLE: return s && d < 52;
    case M_SCHIENE: return d >= 24 && d < 40;
    case M_BETT2: return d < 104;
    case M_SCHWELLE2: return s && d < 84;
    case M_SCHIENE2: return (d >= 8 && d < 24) || (d >= 56 && d < 72);
    case M_KANTE: return d >= 64 && d < 112;
    case M_MITTE: return d < 36;
    default: return d >= 76 && d < 112;
    }
}

/* Eine Linie im Nachbarfeld: x, y ist dessen Lage zum gezeichneten Feld */
typedef struct {
    int nr, x, y;
} nachbarlinie;

/* Alle Punkte des Felds, die zu einer der beiden Linien gehören */
static void maske_schreiben(FILE *f, int maske, nachbarlinie a, nachbarlinie b)
{
    const nachbarlinie beide[2] = {a, b};
    int x, y, i;

    fprintf(f, "{");
    for (y = 0; y < F; y++) {
        int wort = 0;

        for (x = 0; x < F; x++) {
            for (i = 0; i < 2; i++) {
                const int vx = EB_LINIE_RAND + x - beide[i].x * F, vy = EB_LINIE_RAND + y - beide[i].y * F;

                if (vx >= 0 && vy >= 0 && vx < EB_LINIE_SEITE && vy < EB_LINIE_SEITE
                    && in_maske(maske, linie(beide[i].nr), vx, vy)) {
                    wort |= 0x8000 >> x;
                }
            }
        }
        fprintf(f, "0x%X,", (unsigned)wort);
    }
    fprintf(f, "}");
}

static void linien_schreiben(FILE *f)
{
    static const char *const namen[MASKEN] = {"ufer", "wasser", "bett", "schwelle", "schiene",
                                              "bett2", "schwelle2", "schiene2", "kante", "steig", "mitte"};
    /* Schräge Linien, die genau über die Ecke führen: NO, SO, SW, NW. Die eine
       Hälfte gehört dem Feld darüber oder darunter, die andere dem daneben */
    static const nachbarlinie ecken[4][2] = {
        {{3, 0, -1}, {7, 1, 0}}, {{1, 0, 1}, {5, 1, 0}}, {{7, 0, 1}, {3, -1, 0}}, {{5, 0, -1}, {1, -1, 0}}};
    int m, i, x, y;

    fprintf(f, "\n/* Welcher Bogen verbindet zwei Richtungen? 255 = keiner */\n"
               "const uint8_t eb_ag_bogen[8][8] = {");
    for (y = 0; y < 8; y++) {
        fprintf(f, "\n    {");
        for (x = 0; x < 8; x++) {
            int nr = 255;

            for (i = 8; i < anzahl_linien; i++) {
                nr = (linie_a[i] == x && linie_b[i] == y) || (linie_a[i] == y && linie_b[i] == x) ? i : nr;
            }
            fprintf(f, "%d,", nr);
        }
        fprintf(f, "},");
    }
    fprintf(f, "\n};\n");
    for (m = 0; m < MASKEN; m++) {
        const char *grenze = m < FLUSSMASKEN ? "EB_AG_FLUSSLINIEN" : "EB_AG_GLEISLINIEN";
        const int linien = m < FLUSSMASKEN ? anzahl_linien : 20;

        fprintf(f, "%s", m == 0 ? "#if EB_EBENEN != 8\n" : m == FLUSSMASKEN ? "#endif\n" : "");
        fprintf(f, "const uint16_t eb_ag_%s[%s][16] = {\n", namen[m], grenze);
        for (i = 0; i < linien; i++) {
            fprintf(f, "    ");
            maske_schreiben(f, m, (nachbarlinie){i, 0, 0}, (nachbarlinie){i, 0, 0});
            fprintf(f, ",\n");
        }
        fprintf(f, "};\n");
    }
    fprintf(f, "const uint16_t eb_ag_ecke[EB_AG_ECKMASKEN][4][16] = {\n");
    for (m = 0; m <= M_SCHIENE; m++) {
        fprintf(f, "    {");
        for (i = 0; i < 4; i++) {
            maske_schreiben(f, m, ecken[i][0], ecken[i][1]);
            fprintf(f, ",\n     ");
        }
        fprintf(f, "},\n");
    }
    fprintf(f, "};\n#if EB_EBENEN == 8\n"
               "const uint16_t eb_ag_fluss[4][EB_AG_FLUSSLINIEN][16] = {");
    for (m = 0; m < 4; m++) {
        fprintf(f, "\n    {");
        for (i = 0; i < anzahl_linien; i++) {
            maske_schreiben(f, M_BAND + m, (nachbarlinie){i, 0, 0}, (nachbarlinie){i, 0, 0});
            fprintf(f, ",\n     ");
        }
        fprintf(f, "},");
    }
    fprintf(f, "\n};\nconst uint16_t eb_ag_flussecke[4][4][16] = {");
    for (i = 0; i < 4; i++) {
        fprintf(f, "\n    {");
        for (m = 0; m < 4; m++) {
            maske_schreiben(f, M_BAND + m, ecken[i][0], ecken[i][1]);
            fprintf(f, ",\n     ");
        }
        fprintf(f, "},");
    }
    fprintf(f, "\n};\n#endif\n");
    /* Mittlere Stufe: Ufer, Wasser, Bettung, Schiene */
    fprintf(f, "const uint8_t eb_ag_mittel[4][EB_AG_FLUSSLINIEN][8] = {\n");
    for (m = 0; m < 4; m++) {
        static const int grenzen[4] = {96, 72, 48, 17};

        fprintf(f, "    {");
        for (i = 0; i < anzahl_linien; i++) {
            const eb_linie *l = linie(i);

            fprintf(f, "{");
            for (y = 0; y < 8; y++) {
                int wort = 0;

                for (x = 0; x < 8; x++) {
                    if (l->abstand[EB_LINIE_RAND + 2 * y][EB_LINIE_RAND + 2 * x] < grenzen[m]) {
                        wort |= 0x80 >> x;
                    }
                }
                fprintf(f, "0x%X,", (unsigned)wort);
            }
            fprintf(f, "},%s", i % 4 == 3 ? "\n     " : " ");
        }
        fprintf(f, "},\n");
    }
    fprintf(f, "};\n");
}

/* --- Bilder für Leisten und Fenster --- */

/* Gepackt, Zeile für Zeile: je Byte eine Farbe (untere 5 Bit) und wie oft sie
   vorkommt (obere 3 Bit, 0 = einmal). Farbe 21 ist durchsichtig: Sie gehört auf dem
   Amiga dem Mauszeiger. */
#define DURCHSICHTIG 21
#define TAFEL_BREITE 320
#define TAFEL_HOEHE 80
static uint8_t tafel_punkte[TAFEL_HOEHE * TAFEL_BREITE];
static const eb_flaeche tafel = {tafel_punkte, TAFEL_BREITE, 0, TAFEL_HOEHE};

#define MAX_BILDER 80
#define MAX_BYTE 40000
static uint8_t gepackt[MAX_BYTE];
static int anzahl_byte, anzahl_bilder;
static struct {
    int ab, breite, zeilen, hoch;
} bilder[MAX_BILDER];

static void tafel_leeren(void)
{
    memset(tafel_punkte, FREI, sizeof(tafel_punkte));
}

/* Packt breite Punkte ab der Spalte links. Zeile fuss ist die, nach der sich das
   Spiel beim Zeichnen richtet. Leere Zeilen oben und unten fallen weg. */
static void packen(int links, int breite, int fuss)
{
    int von = TAFEL_HOEHE, bis = 0, x, y;

    for (y = 0; y < TAFEL_HOEHE; y++) {
        for (x = 0; x < TAFEL_BREITE; x++) {
            if (tafel_punkte[y * TAFEL_BREITE + x] != FREI) {
                if (x < links || x >= links + breite) {
                    fprintf(stderr, "altgrafik: Bild %d ragt hinaus\n", anzahl_bilder);
                    exit(1);
                }
                von = von < y ? von : y;
                bis = y + 1;
            }
        }
    }
    if (anzahl_bilder == MAX_BILDER || von >= bis) {
        fprintf(stderr, "altgrafik: Bild %d ist leer oder zu viel\n", anzahl_bilder);
        exit(1);
    }
    bilder[anzahl_bilder].ab = anzahl_byte;
    bilder[anzahl_bilder].breite = breite;
    bilder[anzahl_bilder].zeilen = bis - von;
    bilder[anzahl_bilder++].hoch = fuss - von;
    for (y = von; y < bis; y++) {
        for (x = 0; x < breite;) {
            const uint8_t *z = &tafel_punkte[y * TAFEL_BREITE + links];
            const uint8_t frei = ebenen == 8 ? FREI : DURCHSICHTIG;
            const uint8_t farbe = z[x] == FREI ? frei : platz[z[x]];
            int n = 1;

            while (n < 8 && x + n < breite && (z[x + n] == FREI ? frei : platz[z[x + n]]) == farbe) {
                n++;
            }
            if (anzahl_byte + 2 > MAX_BYTE) {
                fprintf(stderr, "altgrafik: zu viele Bilder\n");
                exit(1);
            }
            if (ebenen == 8) { /* Farbe und Anzahl passen nicht in ein Byte */
                gepackt[anzahl_byte++] = (uint8_t)(n - 1);
                gepackt[anzahl_byte++] = farbe;
            } else {
                gepackt[anzahl_byte++] = (uint8_t)((n - 1) << 5 | farbe);
            }
            x += n;
        }
    }
}

/* Landschaft, die sich waagerecht ohne Naht wiederholt. Zeile SZENE_FUSS ist die
   Oberkante der Schiene */
#define SZENE_BREITE 144
#define SZENE_FUSS 60
static int welle(int x, int weite, int nr)
{
    const int i = x / weite, t = x % weite, n = SZENE_BREITE / weite;
    const int a = eb_grafik_wurf(i % n, nr, 21), b = eb_grafik_wurf((i + 1) % n, nr, 21);
    const int u = t * 64 / weite;

    return a + (b - a) * ((3 * 64 - 2 * u) * u * u / (64 * 64)) / 64;
}

/* Mit 256 Farben die Landschaft vom Desktop: für die Zeitung gepackt und genau so
   breit wie das Bild dort, für die Zugfenster als Worte, denn dort ist sie groß und
   wird oft gezeichnet. Unten bleiben 5 Zeilen unter der Schiene, wie im alten Rahmen. */
#define DRUCK_BREIT 117
#define DRUCK_HOCH 38
#define RAHMEN_WORTE 19
#define RAHMEN_BREIT 292
#define RAHMEN_HOCH 44
#define HOLZ_HOCH 11 /* die Leisten sind 13 Zeilen hoch */

static void szene_256(void)
{
    tafel_leeren();
    eb_szene_landschaft(&tafel, 0, SZENE_FUSS + EB_SZENE_SCHIENE - DRUCK_HOCH, DRUCK_BREIT, DRUCK_HOCH);
    packen(0, DRUCK_BREIT, SZENE_FUSS);
}

static void rahmenbild_schreiben(FILE *f)
{
    int x, y, e, i;

    tafel_leeren();
    eb_szene_landschaft(&tafel, 0, 0, RAHMEN_BREIT, RAHMEN_HOCH + 3);
    fprintf(f, "const uint16_t eb_ag_rahmenbild[EB_AG_RAHMEN_HOCH][EB_AG_RAHMEN_WORTE][EB_EBENEN] = {");
    for (y = 0; y < RAHMEN_HOCH; y++) {
        fprintf(f, "\n    {");
        for (x = 0; x < RAHMEN_WORTE; x++) {
            fprintf(f, "{");
            for (e = 0; e < 8; e++) {
                int wort = 0;

                for (i = 0; i < 16; i++) {
                    const uint8_t farbe = tafel_punkte[y * TAFEL_BREITE + 16 * x + i];

                    wort = wort << 1 | (16 * x + i < RAHMEN_BREIT ? farbe >> e & 1 : 0);
                }
                fprintf(f, "0x%X,", (unsigned)wort);
            }
            fprintf(f, "},");
        }
        fprintf(f, "},");
    }
    /* Holz wie in eb_schmuck.c, ohne die helle erste und die dunkle letzte Zeile. Es
       hängt am Bild fest, 320 Punkte breit, je 32 Punkte ein Wort für jede Bitplane */
    fprintf(f, "\n};\nconst uint32_t eb_ag_holz[EB_AG_HOLZ_HOCH][10][EB_EBENEN] = {");
    for (y = 1; y <= HOLZ_HOCH; y++) {
        fprintf(f, "\n    {");
        for (x = 0; x < 10; x++) {
            fprintf(f, "{");
            for (e = 0; e < 8; e++) {
                uint32_t wort = 0;

                for (i = 32 * x; i < 32 * x + 32; i++) {
                    const uint8_t farbe = eb_grafik_wurf(i / 23, y, 51) < 50 && i % 23 < 19 ? G_SCHWELLE : G_HOLZ2;

                    wort = wort << 1 | (farbe >> e & 1);
                }
                fprintf(f, "0x%lX,", (unsigned long)wort);
            }
            fprintf(f, "},");
        }
        fprintf(f, "},");
    }
    fprintf(f, "\n};\n");
}

static void szene(void)
{
    static const uint8_t baeume[][3] = {{8, 0, 1}, {17, 2, 0}, {40, 1, 1}, {48, 3, 1}, {75, 0, 0},
                                        {98, 2, 1}, {106, 0, 1}, {129, 1, 0}};
    static const uint8_t wolken[2][3] = {{20, 26, 30}, {92, 22, 38}}; /* x, y, Breite */
    const int boden = SZENE_FUSS - 12;
    int x, y, i;

    tafel_leeren();
    for (x = 0; x < SZENE_BREITE; x++) {
        const int fern = boden - 5 - welle(x, 48, 1) * 11 / 255;
        const int nah = boden - welle(x, 36, 2) * 7 / 255;

        for (y = SZENE_FUSS - 41; y < SZENE_FUSS; y++) {
            eb_g_punkt(&tafel, x, y, y >= nah ? (y < boden + 1 ? G_WIESE2 : G_WIESE) : y >= fern ? G_FERN2 : G_HIMMEL2);
        }
    }
    for (i = 0; i < 2; i++) {
        for (x = 0; x < wolken[i][2]; x++) {
            const int rand = x < wolken[i][2] - x ? x : wolken[i][2] - x;
            const int hoch = 1 + (rand > 9 ? 9 : rand) * (90 + welle(3 * x, 18, 3 + i)) / 500;

            for (y = 0; y < hoch; y++) {
                eb_g_punkt(&tafel, wolken[i][0] + x, wolken[i][1] + 6 - y, G_WEISS);
            }
        }
    }
    for (i = 0; i < (int)(sizeof(baeume) / 3); i++) {
        const int bx = baeume[i][0], by = boden + 1 + baeume[i][1];

        strich(&tafel, bx - 3, by + 1, 8, G_LAUB);
        if (baeume[i][2]) {
            muster(&tafel, bx - 5, by - 8, laub, G_LAUB);
        } else {
            muster(&tafel, bx - 4, by - 9, tanne, G_TANNE);
        }
    }
    for (x = 0; x < SZENE_BREITE; x++) { /* Gleis */
        eb_g_punkt(&tafel, x, SZENE_FUSS, G_STAHL);
        eb_g_punkt(&tafel, x, SZENE_FUSS + 1, G_DUNKEL);
        eb_g_punkt(&tafel, x, SZENE_FUSS + 2, x % 6 < 4 ? G_SCHWELLE : G_SCHOTTER2);
        eb_g_punkt(&tafel, x, SZENE_FUSS + 3, G_SCHOTTER);
        eb_g_punkt(&tafel, x, SZENE_FUSS + 4, G_WIESE);
        eb_g_punkt(&tafel, x, SZENE_FUSS + 5, G_WIESE);
    }
}

static void gebaeude(void) /* für schlechte Nachrichten */
{
    tafel_leeren();
    eb_bauten_betrieb(&tafel, 5, 30, SZENE_FUSS - 6);
    eb_bauten_betrieb(&tafel, 4, 62, SZENE_FUSS - 6);
}

static void bautrupp(void)
{
    int i;

    tafel_leeren();
    for (i = 0; i < 4; i++) { /* Schwellen */
        strich(&tafel, 10 + 2 * i, SZENE_FUSS + 1 - 2 * i, 24 - 4 * i, i % 2 != 0 ? G_HOLZ : G_SCHWELLE);
    }
    for (i = 0; i < 3; i++) {
        const int x = 40 + 13 * i;

        kasten(&tafel, x, SZENE_FUSS - 9, 2, 2, G_PUTZ);
        kasten(&tafel, x - 1, SZENE_FUSS - 7, 4, 5, i % 2 != 0 ? G_DUNKEL : G_TIEF);
        kasten(&tafel, x - 1, SZENE_FUSS - 2, 1, 3, G_SCHWARZ);
        kasten(&tafel, x + 2, SZENE_FUSS - 2, 1, 3, G_SCHWARZ);
        kasten(&tafel, x + 4, SZENE_FUSS - 11 + 2 * (i % 2), 1, 9, G_HOLZ2);
    }
}

static void bilder_zeichnen(FILE *kopf)
{
    static const char *const namen[] = {"WERKZEUG", "BETRIEB", "LOK", "WAGEN", "SZENE", "FABRIK", "TRUPP"};
    int i, breite, erste[7];

    anzahl_byte = 0;
    anzahl_bilder = 0;
    erste[0] = 0;
    for (i = 0; i < 11; i++) {
        tafel_leeren();
        (void)eb_schmuck(&tafel, EB_SCHMUCK_WERKZEUG, 0, 0, 11, 11, i);
        packen(0, 11, 0);
    }
    erste[1] = anzahl_bilder;
    for (i = 0; i < BETRIEBE; i++) {
        tafel_leeren();
        (void)eb_schmuck(&tafel, EB_SCHMUCK_BETRIEB, 0, 0, 9, 9, i);
        packen(0, 9, 0);
    }
    erste[2] = anzahl_bilder;
    for (i = 0; i < EB_LOKBILDER; i++) {
        tafel_leeren();
        breite = eb_lokbild_lok(&tafel, 200, SZENE_FUSS, (uint8_t)i);
        packen(200 - breite, breite, SZENE_FUSS);
    }
    erste[3] = anzahl_bilder; /* + 2 * Ware + leer */
    for (i = 0; i < 20; i++) {
        tafel_leeren();
        breite = eb_lokbild_wagen(&tafel, 200, SZENE_FUSS, (uint8_t)(i / 2), (uint8_t)(i & 1));
        packen(200 - breite, breite, SZENE_FUSS);
    }
    erste[4] = anzahl_bilder;
    if (ebenen == 8) {
        szene_256();
    } else {
        szene();
        packen(0, SZENE_BREITE, SZENE_FUSS);
    }
    erste[5] = anzahl_bilder;
    gebaeude();
    packen(10, 80, SZENE_FUSS);
    erste[6] = anzahl_bilder;
    bautrupp();
    packen(8, 66, SZENE_FUSS);
    for (i = 0; ebenen == 5 && i < 7; i++) {
        fprintf(kopf, "#define EB_AG_B_%s %d\n", namen[i], erste[i]);
    }
    if (ebenen == 5) {
        fprintf(kopf, "#define EB_AG_BILDER %d\n#define EB_AG_LOKS %d\n#define EB_AG_SZENE_HOCH 41\n"
                      "#define EB_AG_RAHMEN_HOCH %d\n#define EB_AG_RAHMEN_WORTE %d\n#define EB_AG_HOLZ_HOCH %d\n"
                      "#if EB_EBENEN == 8\n#define EB_AG_MASKE 2 /* so viele Worte ist die Maske lang */\n"
                      "#define EB_AG_DURCHSICHTIG %d\n#else\n#define EB_AG_MASKE 1\n#define EB_AG_DURCHSICHTIG %d\n#endif\n",
                anzahl_bilder, EB_LOKBILDER, RAHMEN_HOCH, RAHMEN_WORTE, HOLZ_HOCH, FREI, DURCHSICHTIG);
    }
}

static int helligkeit(int nr, int farbe)
{
    int rgb;

    rgb = paletten[nr][farbe];
    return (3 * (rgb >> 8) + 6 * (rgb >> 4 & 15) + (rgb & 15)) * (nr == 0 ? 7 : 15);
}

static void bilder_schreiben(FILE *f, int nr)
{
    /* Brauntöne für das Bild in der Zeitung */
    static const uint8_t braun[2][5] = {{2, 9, 23, 3, 1}, {2, 9, 9, 3, 1}};
    const int farben = ebenen == 8 ? EB_G_FARBEN : 32;
    int i, k;

    fprintf(f, "const eb_ag_bild eb_ag_bilder[EB_AG_BILDER] = {");
    for (i = 0; i < anzahl_bilder; i++) {
        fprintf(f, "%s{%d,%d,%d,%d},", i % 6 == 0 ? "\n    " : "", bilder[i].ab, bilder[i].breite,
                bilder[i].zeilen, bilder[i].hoch);
    }
    fprintf(f, "\n};\nconst uint8_t eb_ag_gepackt[%d] = {", anzahl_byte);
    for (i = 0; i < anzahl_byte; i++) {
        fprintf(f, "%s%d,", i % 32 == 0 ? "\n    " : "", gepackt[i]);
    }
    if (ebenen == 8) { /* wie eb_szene_druck: jeder zweite Punkt ist etwas heller */
        fprintf(f, "\n};\nconst uint8_t eb_ag_druck[%d] = {", 2 * farben);
        for (i = 0; i < 2 * farben; i++) {
            const uint8_t *c = eb_grafik_farbe((uint8_t)(i % farben));
            const int hell = (3 * c[0] + 6 * c[1] + c[2]) / 10 + (i >= farben ? 14 : -6);
            const int stufe = hell < 66 ? 0 : (hell - 26) / 44;

            fprintf(f, "%d,", G_SEPIA + (stufe > 4 ? 4 : stufe));
        }
        fprintf(f, "};\n");
        rahmenbild_schreiben(f);
        return;
    }
    fprintf(f, "\n};\nconst uint8_t eb_ag_druck[%d] = {", farben);
    for (i = 0; i < farben; i++) {
        int beste = 0;

        for (k = 1; k < 5 && i < 1 << ebenen; k++) {
            if (abs(helligkeit(nr, braun[nr][k]) - helligkeit(nr, i))
                < abs(helligkeit(nr, braun[nr][beste]) - helligkeit(nr, i))) {
                beste = k;
            }
        }
        beste = i == platz[G_HIMMEL2] ? 3 : beste; /* der Himmel ist fast Papier */
        fprintf(f, "%d,", i == DURCHSICHTIG ? DURCHSICHTIG : braun[nr][beste]);
    }
    fprintf(f, "};\n");
}

/* --- Titelbild --- */

/* Das Bild vom Desktop in halber Größe, darüber mehr Himmel. Als Datei, wie sie
   hintereinander auf den Bildschirm kommt: Amiga je Zeile und Bitplane 40 Byte,
   Atari ST je 16 Punkte ein Wort für jede Bitplane. */
static void titelbild(const char *ordner)
{
    static const uint8_t raster[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    static uint8_t vorlage[EB_TITELBILD_HOEHE * EB_TITELBILD_BREITE];
    const int hoehe = ebenen == 5 ? 256 : 200, himmel = hoehe - EB_TITELBILD_HOEHE / 2;
    char pfad[1024];
    FILE *f;
    int x, y, i, k, e;

    eb_szene_titelbild(vorlage);
    if (snprintf(pfad, sizeof(pfad), "%s/%s", ordner, ebenen == 5 ? "titel_amiga.bld" : "titel_st.bld")
            >= (int)sizeof(pfad)
        || (f = fopen(pfad, "wb")) == NULL) {
        fprintf(stderr, "altgrafik: Titelbild laesst sich nicht schreiben\n");
        exit(1);
    }
    for (y = 0; y < hoehe; y++) {
        uint8_t zeile[320];

        for (x = 0; x < 320; x++) {
            const int vy = y < himmel ? 0 : 2 * (y - himmel);
            const int stufe = (raster[y & 3][x & 3] * 2 - 15) * (ebenen == 5 ? 1 : 2);
            uint8_t rgb[3];
            int32_t bester = INT32_MAX;

            for (k = 0; k < 3; k++) {
                int summe = 0;

                for (i = 0; i < 4; i++) {
                    summe += eb_grafik_farbe(vorlage[(vy + i / 2) * EB_TITELBILD_BREITE + 2 * x + i % 2])[k];
                }
                summe = summe / 4 + stufe;
                rgb[k] = (uint8_t)(summe < 0 ? 0 : summe > 255 ? 255 : summe);
            }
            for (i = 0; i < 1 << ebenen; i++) {
                const int c = paletten[5 - ebenen][i];
                const int32_t w = weite((uint16_t)(ebenen == 5 ? c : (c >> 8 & 7) * 15 / 7 << 8 | (c >> 4 & 7) * 15 / 7 << 4 | (c & 7) * 15 / 7), rgb);

                if (w < bester) {
                    bester = w;
                    zeile[x] = (uint8_t)i;
                }
            }
        }
        for (i = 0; i < 20 * ebenen; i++) {
            const int gruppe = ebenen == 5 ? i % 20 : i / 4;
            int wort = 0;

            e = ebenen == 5 ? i / 20 : i % 4;
            for (x = 0; x < 16; x++) {
                wort = wort << 1 | (zeile[16 * gruppe + x] >> e & 1);
            }
            fputc(wort >> 8, f);
            fputc(wort & 255, f);
        }
    }
    if (ferror(f) != 0 || fclose(f) != 0) {
        fprintf(stderr, "altgrafik: Schreibfehler\n");
        exit(1);
    }
}

/* Mit 256 Farben: Die Karte braucht 157, die übrigen bekommt dieses Bild für sich.
   Farbe 255 bleibt frei, sie heißt in den gepackten Bildern durchsichtig. */
#define TITEL_BREITE 320
#define TITEL_HOEHE 256
#define PALETTE 255
static uint8_t palette_256[PALETTE][3];
static int titel_byte;

static uint8_t titel_rgb[TITEL_HOEHE * TITEL_BREITE][3];
static uint8_t titel_farbe[TITEL_HOEHE * TITEL_BREITE];

static int32_t unterschied(const uint8_t *a, const uint8_t *b)
{
    const int32_t r = a[0] - b[0], g = a[1] - b[1], bl = a[2] - b[2];

    return 2 * r * r + 4 * g * g + 3 * bl * bl;
}

/* Ordnet jedem Punkt die ähnlichste der ersten anzahl Farben zu. Ergebnis: der Punkt,
   der am schlechtesten getroffen ist */
static int titel_zuordnen(int anzahl)
{
    int32_t groesster = -1;
    int i, k, wo = 0;

    for (i = 0; i < TITEL_HOEHE * TITEL_BREITE; i++) {
        int32_t bester = INT32_MAX;

        if (i > 0 && memcmp(titel_rgb[i], titel_rgb[i - 1], 3) == 0) {
            titel_farbe[i] = titel_farbe[i - 1];
            continue;
        }
        for (k = 0; k < anzahl && bester > 0; k++) {
            const int32_t w = unterschied(titel_rgb[i], palette_256[k]);

            if (w < bester) {
                bester = w;
                titel_farbe[i] = (uint8_t)k;
            }
        }
        if (bester > groesster) {
            groesster = bester;
            wo = i;
        }
    }
    return wo;
}

static void titel_palette(void)
{
    int anzahl, runde, i, k;

    for (i = 0; i < EB_G_FARBEN; i++) {
        memcpy(palette_256[i], eb_grafik_farbe((uint8_t)i), 3);
    }
    /* Immer die Farbe dazu, die am meisten fehlt, dann ein paar Mal nachstellen */
    for (anzahl = EB_G_FARBEN; anzahl < PALETTE; anzahl++) {
        memcpy(palette_256[anzahl], titel_rgb[titel_zuordnen(anzahl)], 3);
    }
    for (runde = 0; runde < 12; runde++) {
        static uint32_t summe[PALETTE][4];

        (void)titel_zuordnen(PALETTE);
        memset(summe, 0, sizeof(summe));
        for (i = 0; i < TITEL_HOEHE * TITEL_BREITE; i++) {
            for (k = 0; k < 3; k++) {
                summe[titel_farbe[i]][k] += titel_rgb[i][k];
            }
            summe[titel_farbe[i]][3]++;
        }
        for (i = EB_G_FARBEN; i < PALETTE; i++) {
            for (k = 0; k < 3 && summe[i][3] > 0; k++) {
                palette_256[i][k] = (uint8_t)((summe[i][k] + summe[i][3] / 2) / summe[i][3]);
            }
        }
    }
    (void)titel_zuordnen(PALETTE);
}

/* Schreibt n Byte, gleiche hintereinander nur einmal: 0 bis 127 = so viele + 1
   folgen einzeln, 129 bis 255 = das nächste Byte 257 - so oft. Ergebnis: Länge */
static int packen_bytes(FILE *f, const uint8_t *q, int n)
{
    int a = 0, laenge = 0;

    while (a < n) {
        int gleich = 1, einzeln = 0;

        while (a + gleich < n && gleich < 128 && q[a + gleich] == q[a]) {
            gleich++;
        }
        if (gleich >= 3) {
            fputc(257 - gleich, f);
            fputc(q[a], f);
            a += gleich;
            laenge += 2;
            continue;
        }
        while (a + einzeln < n && einzeln < 128
               && !(a + einzeln + 2 < n && q[a + einzeln] == q[a + einzeln + 1]
                    && q[a + einzeln] == q[a + einzeln + 2])) {
            einzeln++;
        }
        fputc(einzeln - 1, f);
        (void)fwrite(q + a, 1, (size_t)einzeln, f);
        a += einzeln;
        laenge += 1 + einzeln;
    }
    return laenge;
}

/* Größer als der Puffer des Spiels, deshalb gepackt: Zeile für Zeile, je Bitplane
   40 Byte, siehe eb_leinwand_bild */
static void titelbild_256(const char *ordner)
{
    static uint8_t vorlage[EB_TITELBILD_HOEHE * EB_TITELBILD_BREITE];
    const int himmel = TITEL_HOEHE - EB_TITELBILD_HOEHE / 2;
    char pfad[1024];
    FILE *f;
    int x, y, i, k, e;

    eb_szene_titelbild(vorlage);
    for (y = 0; y < TITEL_HOEHE; y++) {
        const int vy = y < himmel ? 0 : 2 * (y - himmel);

        for (x = 0; x < TITEL_BREITE; x++) {
            for (k = 0; k < 3; k++) {
                int summe = 2;

                for (i = 0; i < 4; i++) {
                    summe += eb_grafik_farbe(vorlage[(vy + i / 2) * EB_TITELBILD_BREITE + 2 * x + i % 2])[k];
                }
                titel_rgb[y * TITEL_BREITE + x][k] = (uint8_t)(summe / 4);
            }
        }
    }
    titel_palette();
    if (snprintf(pfad, sizeof(pfad), "%s/titel_aga.bld", ordner) >= (int)sizeof(pfad)
        || (f = fopen(pfad, "wb")) == NULL) {
        fprintf(stderr, "altgrafik: Titelbild laesst sich nicht schreiben\n");
        exit(1);
    }
    titel_byte = 0;
    for (y = 0; y < TITEL_HOEHE; y++) {
        for (e = 0; e < 8; e++) {
            uint8_t zeile[TITEL_BREITE / 8] = {0};

            for (x = 0; x < TITEL_BREITE; x++) {
                zeile[x / 8] |= (uint8_t)((titel_farbe[y * TITEL_BREITE + x] >> e & 1) << (7 - x % 8));
            }
            titel_byte += packen_bytes(f, zeile, TITEL_BREITE / 8);
        }
    }
    if (ferror(f) != 0 || fclose(f) != 0 || titel_byte > 65000) {
        fprintf(stderr, "altgrafik: Schreibfehler oder Titelbild zu gross (%d Byte)\n", titel_byte);
        exit(1);
    }
}

/* Für den Schwarzweiß-Monitor des Atari ST: 640 x 400 Punkte, 1 = schwarz. Der
   Himmel oben kommt dazu, sonst ist es die Vorlage Punkt für Punkt */
static void titelbild_sw(const char *ordner)
{
    static const uint8_t raster[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    static uint8_t vorlage[EB_TITELBILD_HOEHE * EB_TITELBILD_BREITE];
    char pfad[1024];
    FILE *f;
    int x, y;

    eb_szene_titelbild(vorlage);
    if (snprintf(pfad, sizeof(pfad), "%s/titel_sw.bld", ordner) >= (int)sizeof(pfad)
        || (f = fopen(pfad, "wb")) == NULL) {
        fprintf(stderr, "altgrafik: Titelbild laesst sich nicht schreiben\n");
        exit(1);
    }
    for (y = 0; y < 400; y++) {
        const int vy = y < 400 - EB_TITELBILD_HOEHE ? 0 : y - (400 - EB_TITELBILD_HOEHE);
        int byte = 0;

        for (x = 0; x < EB_TITELBILD_BREITE; x++) {
            const uint8_t *c = eb_grafik_farbe(vorlage[vy * EB_TITELBILD_BREITE + x]);
            const int hell = (3 * c[0] + 6 * c[1] + c[2]) / 10;

            /* Etwas mehr Kontrast, Dunkles wird ganz schwarz und Helles ganz weiß */
            byte = (byte & 127) << 1 | ((hell - 40) * 32 < (raster[y & 3][x & 3] * 2 + 1) * 180);
            if (x % 8 == 7) {
                fputc(byte, f);
            }
        }
    }
    if (ferror(f) != 0 || fclose(f) != 0) {
        fprintf(stderr, "altgrafik: Schreibfehler\n");
        exit(1);
    }
}

/* --- Ausgabe --- */

static const char *const hinweis = "/* Automatisch erzeugt von altgrafik. Nicht von Hand ändern. */\n";

static FILE *oeffnen(const char *ordner, const char *name)
{
    char pfad[1024];
    FILE *f;

    if (snprintf(pfad, sizeof(pfad), "%s/%s", ordner, name) >= (int)sizeof(pfad)
        || (f = fopen(pfad, "w")) == NULL) {
        fprintf(stderr, "altgrafik: %s laesst sich nicht schreiben\n", name);
        exit(1);
    }
    fputs(hinweis, f);
    return f;
}

/* Zeichnet alle Stücke und merkt sich, ab welcher Nummer welche Sorte steht */
static void merken(FILE *kopf, const char *name)
{
    if (ebenen != 4) { /* mit 16 Farben wie mit 32 */
        fprintf(kopf, "#define EB_AG_%s %d\n", name, anzahl_stuecke);
    }
}

static void alles_zeichnen(FILE *kopf)
{
    /* Wohin ein Teil gehört: eigenes Feld, links, rechts, oben, links oben,
       rechts oben */
    static const int8_t teil_x[6] = {1, 0, 2, 1, 0, 2}, teil_y[6] = {1, 1, 1, 0, 0, 0};
    int art, i, t, stufe;

    anzahl_stuecke = 0;
    anzahl_worte = 0;
    if (ebenen != 4) {
        fprintf(kopf, "#if EB_EBENEN %s 8\n", ebenen == 8 ? "==" : "!=");
    }
    /* + (Art - 1) * 24 + (y & 1) * 12 + (x & 1) * 6 + Teil, mit 256 Farben
       + (Art - 1) * 96 + (y & 3) * 24 + (x & 3) * 6 + Teil */
    merken(kopf, "GEWAECHS");
    for (art = EB_WALD; art <= EB_BERG; art++) {
        for (i = 0; i < (ebenen == 8 ? 16 : 4); i++) {
            if (ebenen == 8) {
                gewaechs_256(art, i & 3, i >> 2);
            } else {
                gewaechs(art, i & 1, i >> 1);
            }
            for (t = 0; t < 6; t++) {
                stueck(48, teil_x[t] * F, teil_y[t] * F, F, -1);
            }
        }
    }
    merken(kopf, "HAUS_NAH");
    for (i = 0; i < HAEUSER; i++) {
        viertel_nah(i);
        stueck(F, 0, 0, F, -1);
    }
    merken(kopf, "HAUS_MITTEL");
    for (i = 0; i < HAEUSER; i++) {
        viertel_mittel(i);
        stueck(F, 0, 0, F, -1);
    }
    merken(kopf, "HAUS_WEIT");
    for (i = 0; i < HAEUSER; i++) {
        viertel_weit(i);
        stueck(F, 0, 0, F, -1);
    }
    merken(kopf, "BETRIEB_NAH"); /* + Art * 2 + Hälfte. 32 Zeilen */
    for (i = 0; i < BETRIEBE; i++) {
        leeren();
        eb_bauten_betrieb(&flaeche, i, 15, 26);
        stueck(48, 0, 0, 2 * F, -1);
        stueck(48, F, 0, 2 * F, -1);
    }
    merken(kopf, "BETRIEB_MITTEL");
    for (i = 0; i < BETRIEBE; i++) {
        leeren();
        betrieb_mittel(i, 8, 11);
        stueck(F, 0, 0, F, -1);
    }
    merken(kopf, "BAHNHOF_NAH");
    bahnhof_nah();
    stueck(F, 0, 0, F, -1);
    merken(kopf, "BAHNHOF_MITTEL");
    bahnhof_mittel();
    stueck(F, 0, 0, F, -1);
    merken(kopf, "FAHRZEUG"); /* + (Stufe - 2) * 16 + Bild, jede Zeile mit Füllung */
    for (stufe = 2; stufe <= 4; stufe++) {
        for (i = 0; i < 16; i++) {
            fahrzeug(stufe, i);
            stueck(F, 0, 0, F, i < 8 ? MARKE : G_MESSING);
        }
    }
    if (ebenen == 8) { /* Kohle, Erz und leer haben am Desktop eine eigene Zeichnung */
        static const uint8_t waren[3] = {2, 3, EB_LEER};

        merken(kopf, "WAGEN_NAH"); /* + Art * 4 + Achse */
        for (i = 0; i < 12; i++) {
            const eb_blick b = {{bild, F, 0, F}, 0, 0, 4};

            leeren();
            eb_bauten_fahrzeug(&b, 128, 128, (i & 3) == 0 ? 0 : 64, (i & 3) == 2 ? 0 : (i & 3) == 3 ? 64 : -64,
                               waren[i >> 2], 0);
            stueck(F, 0, 0, F, MARKE);
        }
    }
    merken(kopf, "STUECKE");
    if (ebenen != 4) {
        fprintf(kopf, "#endif\n");
    }
}

static void worte_schreiben(FILE *f, int nr)
{
    int i, x, y, e, art, stufe;

    if (ebenen == 8) {
        fprintf(f, "const uint8_t eb_ag_palette[EB_AG_FARBEN][3] = {");
        for (i = 0; i < PALETTE; i++) {
            const uint8_t *c = palette_256[i];

            fprintf(f, "{%d,%d,%d},", c[0], c[1], c[2]);
        }
    } else {
        fprintf(f, "const uint16_t eb_ag_palette[1 << EB_EBENEN] = {");
        for (i = 0; i < 1 << ebenen; i++) {
            fprintf(f, "0x%03X,", (unsigned)paletten[nr][i]);
        }
    }
    fprintf(f, "};\nconst eb_ag_stueck eb_ag_stuecke[EB_AG_STUECKE] = {");
    for (i = 0; i < anzahl_stuecke; i++) {
        fprintf(f, "%s{%d,%d,%d},", i % 8 == 0 ? "\n    " : "", stuecke[i].ab, stuecke[i].von,
                stuecke[i].zeilen);
    }
    fprintf(f, "\n};\nconst uint16_t eb_ag_worte[%d]%s = {", anzahl_worte,
            ebenen == 8 ? " __attribute__((aligned(4)))" : "");
    for (i = 0; i < anzahl_worte; i++) {
        fprintf(f, "%s0x%X,", i % 16 == 0 ? "\n    " : "", (unsigned)worte[i]);
    }
    if (ebenen == 8) {
        kleines_gelaende_256(f);
        gelaende_256(f);
    } else {
        fprintf(f, "\n};\nconst uint16_t eb_ag_klein[2][4][16][EB_EBENEN] = {");
    }
    for (stufe = 2; ebenen < 8 && stufe <= 3; stufe++) {
        fprintf(f, "\n    {");
        for (art = 0; art < 4; art++) {
            fprintf(f, "{");
            for (y = 0; y < F; y++) {
                fprintf(f, "{");
                for (e = 0; e < ebenen; e++) {
                    int wort = 0;

                    for (x = 0; x < F; x++) {
                        wort |= ((platz[kleines_gelaende(stufe, art, x, y)] >> e) & 1) << (15 - x);
                    }
                    fprintf(f, "0x%X,", (unsigned)wort);
                }
                fprintf(f, "},");
            }
            fprintf(f, "},\n    ");
        }
        fprintf(f, "},");
    }
    fprintf(f, "%s/* Farbe der Ladung je Ware, zuletzt ein leerer Wagen */\n"
               "const uint8_t eb_ag_ladung[EB_AG_LADUNGEN] = {", ebenen == 8 ? "" : "\n};\n");
    for (i = 0; i < 11; i++) {
        const eb_blick b = {{bild, F, 0, F}, 0, 0, 4};

        leeren();
        if (i < 10) {
            eb_bauten_fahrzeug(&b, 128, 128, 64, 0, (uint8_t)i, 0);
        }
        fprintf(f, "%d,", platz[i < 10 ? bild[7 * F + 7] : G_HOLZ2]);
    }
    fprintf(f, "};\n");
}

int main(int argc, char *argv[])
{
    /* Farben, die das Spiel beim Zusammensetzen selbst braucht */
    static const struct {
        const char *name;
        uint8_t farbe;
    } namen[] = {{"WIESE", G_WIESE}, {"GRAS", G_WIESE2}, {"WALD", G_LAUB1}, {"HANG", G_HANG2},
                 {"UFER", G_UFER}, {"WASSER", G_WASSER}, {"WELLE", G_WASSER3},
                 {"BODEN", G_BODEN}, {"SCHOTTER2", G_SCHOTTER2}, {"ZIEGEL2", G_ZIEGEL2},
                 {"TIEF", G_TIEF}, {"WASSER_HELL", G_WASSER2},
                 {"BETT", G_SCHOTTER}, {"BRUECKE", G_PUTZ2}, {"SCHWELLE", G_SCHWELLE},
                 {"SCHIENE", G_DUNKEL}, {"KANTE", G_DUNKEL}, {"STEIG", G_PUTZ},
                 {"SCHWARZ", G_SCHWARZ}, {"DUNKEL", G_DUNKEL}, {"PUTZ2", G_PUTZ2}, {"MESSING", G_MESSING},
                 {"HIMMEL", G_HIMMEL2}, {"RAUCH", G_RAUCH2}};
    FILE *kopf, *f;
    int nr, i;

    if (argc != 2) {
        fprintf(stderr, "Aufruf: altgrafik Zielordner\n");
        return 1;
    }
    eb_grafik_start();
    linien_nummerieren();
    kopf = oeffnen(argv[1], "eb_altgrafik.h");
    f = oeffnen(argv[1], "eb_altgrafik.c");
    fprintf(kopf, "#ifndef EB_ALTGRAFIK_H\n#define EB_ALTGRAFIK_H\n\n#include <stdint.h>\n\n"
                  "#define EB_AG_FLUSSLINIEN %d\n#define EB_AG_GLEISLINIEN 20\n#define EB_AG_ECKMASKEN %d\n"
                  "#define EB_AG_LADUNGEN 11\n#define EB_AG_BETRIEBE %d\n\n"
                  "typedef struct {\n    uint16_t ab; /* in eb_ag_worte */\n    uint8_t von, zeilen;\n"
                  "} eb_ag_stueck;\n\n"
                  "typedef struct {\n    uint16_t ab; /* in eb_ag_gepackt */\n    uint8_t breite, zeilen;\n"
                  "    int8_t hoch; /* so weit liegt die erste Zeile über dem Fuß */\n} eb_ag_bild;\n\n",
            anzahl_linien, M_SCHIENE + 1, BETRIEBE);
    fprintf(f, "#include \"eb_altgrafik.h\"\n\n");
    for (nr = 0; nr < 3; nr++) {
        ebenen = nr == 2 ? 8 : 5 - nr;
        farben_zuordnen(ebenen);
        fprintf(f, "#if EB_EBENEN == %d\n", ebenen);
        fprintf(kopf, "#if EB_EBENEN == %d\n", ebenen);
        for (i = 0; i < (int)(sizeof(namen) / sizeof(namen[0])); i++) {
            fprintf(kopf, "#define EB_AG_F_%s %d\n", namen[i].name, platz[namen[i].farbe]);
        }
        /* Flüsse in den kleinen Stufen: am Desktop mischt sich dort das Ufer mit dem Wasser */
        fprintf(kopf, "#define EB_AG_F_UFER_KLEIN %d\n#define EB_AG_F_WASSER_KLEIN %d\n",
                platz[ebenen == 8 ? G_WASSER : G_UFER], platz[ebenen == 8 ? G_WASSER2 : G_WASSER]);
        /* Leisten: Mit 16 Farben ist das Braun der Bilder dafür zu dunkel */
        fprintf(kopf, "#define EB_AG_F_HOLZ %d\n#define EB_AG_F_HOLZ_HELL %d\n",
                ebenen != 4 ? platz[G_HOLZ2] : 9, ebenen != 4 ? platz[G_HOLZ] : 8);
        fprintf(kopf, "#endif\n");
        if (ebenen == 8) { /* zuerst, denn es bestimmt einen Teil der Palette */
            titelbild_256(argv[1]);
            fprintf(kopf, "#if EB_EBENEN == 8\n#define EB_AG_F_SEPIA %d\n#define EB_AG_F_SEPIA2 %d\n"
                          "#define EB_AG_TITEL_BYTE %d /* so lang ist die Datei */\n#endif\n",
                    G_SEPIA, G_SEPIA2, titel_byte);
        }
        alles_zeichnen(kopf);
        worte_schreiben(f, nr);
        bilder_zeichnen(kopf);
        bilder_schreiben(f, nr);
        if (ebenen < 8) {
            titelbild(argv[1]);
        }
        if (ebenen == 4) {
            titelbild_sw(argv[1]);
        }
        fprintf(f, "#endif\n");
    }
    linien_schreiben(f);
    fprintf(kopf, "\n#if EB_EBENEN == 8\n#define EB_AG_FARBEN %d\n#define EB_AG_DRUCKFARBEN %d\n"
                  "extern const uint8_t eb_ag_palette[EB_AG_FARBEN][3];\n"
                  "#else\n#define EB_AG_DRUCKFARBEN 32\nextern const uint16_t eb_ag_palette[1 << EB_EBENEN];\n#endif\n"
                  "extern const eb_ag_stueck eb_ag_stuecke[EB_AG_STUECKE];\n"
                  "extern const uint16_t eb_ag_worte[];\n"
                  "/* Bilder für Leisten und Fenster. Je Byte eine Farbe (untere 5 Bit) und wie oft\n"
                  "   sie vorkommt (obere 3 Bit, 0 = einmal). Mit 256 Farben zwei Byte: Anzahl - 1, Farbe */\n"
                  "extern const eb_ag_bild eb_ag_bilder[EB_AG_BILDER];\n"
                  "extern const uint8_t eb_ag_gepackt[];\n"
                  "extern const uint8_t eb_ag_druck[]; /* dieselbe Farbe in Brauntönen, mit 256 Farben\n"
                  "    zweimal: erst für jeden geraden Punkt (x + y), dann für die anderen */\n"
                  "#if EB_EBENEN == 8\n"
                  "extern const uint16_t eb_ag_rahmenbild[EB_AG_RAHMEN_HOCH][EB_AG_RAHMEN_WORTE][EB_EBENEN];\n"
                  "extern const uint32_t eb_ag_holz[EB_AG_HOLZ_HOCH][10][EB_EBENEN];\n"
                  "/* Gelände wie am Desktop, siehe gelaende_256.c */\n"
                  "extern const uint16_t eb_ag_klein[2][4][4][16][EB_EBENEN]; /* weit, mittel */\n"
                  "extern const uint16_t eb_ag_boden[2][16][16][EB_EBENEN];\n"
                  "extern const uint8_t eb_ag_rand[4][16][8], eb_ag_rand_mittel[4][16][4], eb_ag_rand_weit[4][16][4];\n"
                  "extern const uint16_t eb_ag_fluss[4][EB_AG_FLUSSLINIEN][16], eb_ag_flussecke[4][4][16];\n"
                  "extern const uint16_t eb_ag_ufergras[16], eb_ag_schotter[16], eb_ag_wellen[16][16];\n"
                  "#else\n"
                  "extern const uint16_t eb_ag_klein[2][4][16][EB_EBENEN]; /* weit, mittel */\n"
                  "extern const uint16_t eb_ag_ufer[EB_AG_FLUSSLINIEN][16], eb_ag_wasser[EB_AG_FLUSSLINIEN][16];\n"
                  "#endif\n"
                  "extern const uint8_t eb_ag_ladung[EB_AG_LADUNGEN];\n"
                  "extern const uint8_t eb_ag_bogen[8][8];\n"
                  "extern const uint16_t eb_ag_bett[EB_AG_GLEISLINIEN][16], eb_ag_schwelle[EB_AG_GLEISLINIEN][16],\n"
                  "    eb_ag_schiene[EB_AG_GLEISLINIEN][16], eb_ag_bett2[EB_AG_GLEISLINIEN][16],\n"
                  "    eb_ag_schwelle2[EB_AG_GLEISLINIEN][16], eb_ag_schiene2[EB_AG_GLEISLINIEN][16],\n"
                  "    eb_ag_kante[EB_AG_GLEISLINIEN][16], eb_ag_steig[EB_AG_GLEISLINIEN][16],\n"
                  "    eb_ag_mitte[EB_AG_GLEISLINIEN][16];\n"
                  "/* Linien, die genau über eine Ecke führen: NO, SO, SW, NW */\n"
                  "extern const uint16_t eb_ag_ecke[EB_AG_ECKMASKEN][4][16];\n"
                  "extern const uint8_t eb_ag_mittel[4][EB_AG_FLUSSLINIEN][8];\n\n#endif\n", PALETTE, EB_G_FARBEN);
    if (ferror(f) != 0 || ferror(kopf) != 0 || fclose(f) != 0 || fclose(kopf) != 0) {
        fprintf(stderr, "altgrafik: Schreibfehler\n");
        return 1;
    }
    return 0;
}
