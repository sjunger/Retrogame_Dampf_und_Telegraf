/* Stilprobe für Phase 5a: die Modellbahn mit 32 Farben (Amiga OCS) und mit
   16 Farben (Atari ST), je drei Entwürfe in 320 x 200 Punkten.

     stilprobe_alt Ordner

   Zeichnet wie der Desktop, nur mit eigenem Gelände, und setzt das Bild danach
   auf die Palette des Geräts um. Zählt dazu, wie viele verschiedene
   Geländekacheln die ganze Karte braucht. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_landschaft.h"
#include "eb_schmuck.h"
#include "png.h"
#include "vorfuehrung.h"

/* Der Bildaufbau des Desktops, mit dem Gelände von hier und einfachen Leisten,
   wie sie Amiga und Atari ST zeigen */
static void probe_feld(const eb_karte *k, uint8_t x, uint8_t y, int seite, uint8_t *punkte);
#define eb_landschaft_feld probe_feld
#define eb_schmuck(f, art, x, y, breite, hoehe, wert) \
    ((void)(f), (void)(art), (void)(x), (void)(y), (void)(breite), (void)(hoehe), (void)(wert), (uint8_t)0)
#include "eb_bild.c"
#undef eb_landschaft_feld
#undef eb_schmuck

#define BREITE 320
#define HOEHE 200
#define SEITE 16

enum { GETUPFT, RUHIG, KRAEFTIG, ENTWUERFE };
static int entwurf;

/* --- Gelände für B und C: wenige, sich wiederholende Kacheln --- */

#define PERIODE 2 /* nach so vielen Feldern wiederholt sich alles */

static uint8_t art(const eb_karte *k, int x, int y)
{
    uint8_t a;

    x = x < 0 ? 0 : x >= EB_KARTE_BREITE ? EB_KARTE_BREITE - 1 : x;
    y = y < 0 ? 0 : y >= EB_KARTE_HOEHE ? EB_KARTE_HOEHE - 1 : y;
    a = (uint8_t)(k->gelaende[(uint16_t)(y * EB_KARTE_BREITE + x)] & 7);
    return a == EB_STADT ? EB_EBENE : a;
}

/* Buchstaben: 0 bis 3 = dunkel bis hell, s = Schatten, r = Rand, h = Stamm */
static const char *const laub_ruhig[] = {
    "...1111...", "..122221..", ".12333221.", ".12332221.", "1123222211", "1122222111", ".11221110.",
    ".01111100.", "..000000..", 0};
static const char *const tanne_ruhig[] = {
    "....2....", "....21...", "...221...", "...2211..", "..22110..", "..222110.", ".2221110.", ".22111100",
    "222111100", "..00000..", 0};
static const char *const laub_kraeftig[] = {
    "....rrrr....", "..rr2222rr..", ".r23333221r.", ".r23332221r.", "r2333322221r", "r2333222211r",
    "r2232222111r", "r1222211110r", ".r11111100r.", ".r01111000r.", "..rrr00rrr..", ".....hh.....",
    ".....hh.....", 0};
static const char *const tanne_kraeftig[] = {
    ".....r.....", "....r2r....", "....r21r...", "...r221r...", "...r2110r..", "..r22110r..",
    ".rr22110rr.", "..r222110r.", ".r2221110r.", ".r22111100r", "r222111100r", "rrrrrrrrrrr", ".....h.....",
    0};

static void muster(const eb_flaeche *f, int x, int y, const char *const *zeilen, uint8_t farbe)
{
    int i;

    for (; *zeilen != NULL; zeilen++, y++) {
        for (i = 0; (*zeilen)[i] != 0; i++) {
            const char c = (*zeilen)[i];

            if (c >= '0' && c <= '3') {
                eb_g_punkt(f, x + i, y, (uint8_t)(farbe + c - '0'));
            } else if (c != '.') {
                eb_g_punkt(f, x + i, y, c == 'r' ? G_DUNKEL : G_HOLZ2);
            }
        }
    }
}

static void strich(const eb_flaeche *f, int x, int y, int breite, uint8_t farbe)
{
    for (; breite > 0; breite--) {
        eb_g_punkt(f, x++, y, farbe);
    }
}

/* Kuppe mit glatten Flächen, das Licht kommt von links oben. x, y: Fuß */
static void kuppe(const eb_flaeche *f, int x, int y, int umriss)
{
    static const uint8_t halb[8] = {3, 5, 6, 7, 7, 8, 8, 8};
    int i, j;

    for (j = 0; j < 8; j++) {
        for (i = -halb[j]; i <= halb[j]; i++) {
            const int licht = -2 * i - 3 * (j - 3);
            const int rand = i == -halb[j] || i == halb[j] || j == 0;

            eb_g_punkt(f, x + i, y - 7 + j,
                       umriss && rand ? G_HANG
                       : licht > 8  ? G_HANG4
                       : licht > -9 ? G_HANG3
                                    : G_HANG1);
        }
    }
    strich(f, x - 6, y + 1, 16, umriss ? G_DUNKEL : G_HANG);
}

static void gipfel(const eb_flaeche *f, int x, int y, int umriss)
{
    int i, j;

    for (j = 0; j < 15; j++) {
        const int w = (j * 9 + 5) / 15;
        const int grat = j < 5 ? 0 : j < 9 ? 1 : 0; /* die Kante zwischen Licht und Schatten */

        for (i = -w; i <= w; i++) {
            uint8_t farbe = i < grat ? (i + j / 2 < -1 ? G_FELS3 : G_FELS2) : G_FELS1;

            if (j < 3) {
                farbe = i < grat ? G_WEISS : G_FELS3;
            }
            if ((umriss && (i == -w || i == w)) || i == w) {
                farbe = umriss ? G_DUNKEL : G_FELS;
            }
            eb_g_punkt(f, x + i, y - 14 + j, farbe);
        }
    }
    strich(f, x - 8, y + 1, 19, umriss ? G_DUNKEL : G_FELS);
}

static uint8_t boden(uint8_t a)
{
    return a == EB_WALD ? (entwurf == RUHIG ? G_LAUB1 : G_BODEN)
           : a == EB_HUEGEL || a == EB_BERG ? G_HANG2 : G_WIESE;
}

typedef struct {
    int x, y; /* Fuß, ab der linken oberen Ecke des Felds */
    int was;  /* Geländeart, bei Wald + 10 für Tannen */
} ding;

static int dinge_sammeln(const eb_karte *k, int fx, int fy, int dx, int dy, ding *liste, int anzahl)
{
    static const int8_t ruhig_x[4] = {3, 11, 7, 15}, ruhig_y[4] = {6, 7, 13, 15};
    static const int8_t stark_x[2] = {4, 12}, stark_y[2] = {7, 15};
    const int a = (fx + dx) % PERIODE, b = (fy + dy) % PERIODE;
    const int n = entwurf == RUHIG ? 4 : 2;
    const uint8_t was = art(k, fx + dx, fy + dy);
    int i;

    if (was == EB_HUEGEL || was == EB_BERG) {
        /* Von Reihe zu Reihe um ein halbes Feld versetzt */
        liste[anzahl].x = dx * SEITE + (b == 0 ? 3 : 11) + (was == EB_HUEGEL ? 0 : a);
        liste[anzahl].y = dy * SEITE + (was == EB_BERG ? 13 + 2 * a : 10 + 4 * (a ^ b));
        liste[anzahl++].was = was;
    }
    for (i = 0; was == EB_WALD && i < n; i++) {
        const int x = entwurf == RUHIG ? ruhig_x[i] + (a ^ b) : stark_x[i] + (b != 0 ? 1 : 0);
        const int y = entwurf == RUHIG ? ruhig_y[i] : stark_y[i];

        if (eb_landschaft_fluss(k, (fx + dx) * SEITE + x, (fy + dy) * SEITE + y) < 144) {
            continue; /* Die Kronen sollen nicht im Wasser stehen */
        }
        liste[anzahl].x = dx * SEITE + x;
        liste[anzahl].y = dy * SEITE + y;
        liste[anzahl++].was = (a * 2 + b * 3 + i) % 4 == 1 ? EB_WALD + 10 : EB_WALD;
    }
    return anzahl;
}

static void probe_nah(const eb_karte *k, int fx, int fy, uint8_t *punkte)
{
    const eb_flaeche f = {punkte, SEITE, 0, SEITE};
    const int umriss = entwurf == KRAEFTIG;
    ding dinge[9 * 4];
    int anzahl = 0, fluss = 0, i, j, x, y;

    for (y = 0; y < SEITE; y++) {
        for (x = 0; x < SEITE; x++) {
            /* Abgerundete Ecken: Gehören beide Nachbarn an der Ecke zu einer
               anderen Art, bekommt sie ein Viertel davon */
            const int ex = x < 8 ? -1 : 1, ey = y < 8 ? -1 : 1;
            const int rx = x < 8 ? x : 15 - x, ry = y < 8 ? y : 15 - y;
            const uint8_t n = art(k, fx + ex, fy);
            uint8_t g = art(k, fx, fy);

            if (rx + ry < 7 && n == art(k, fx, fy + ey) && boden(n) != boden(g)) {
                g = n;
            }
            punkte[y * SEITE + x] = boden(g);
        }
    }
    if (art(k, fx, fy) == EB_EBENE && (fx + fy) % PERIODE == 0) {
        for (i = 0; i < 2; i++) { /* Grasbüschel */
            uint8_t *g = &punkte[(4 + 7 * i) * SEITE + 3 + 7 * i];

            g[0] = g[2] = g[SEITE + 1] = G_WIESE2;
        }
    }
    for (y = -1; y <= 1; y++) {
        for (x = -1; x <= 1; x++) {
            anzahl = dinge_sammeln(k, fx, fy, x, y, dinge, anzahl);
        }
    }
    for (i = 1; i < anzahl; i++) { /* von hinten nach vorn */
        const ding d = dinge[i];

        for (j = i; j > 0 && (dinge[j - 1].y > d.y || (dinge[j - 1].y == d.y && dinge[j - 1].x > d.x)); j--) {
            dinge[j] = dinge[j - 1];
        }
        dinge[j] = d;
    }
    for (i = 0; i < anzahl; i++) {
        const ding *d = &dinge[i];

        switch (d->was) {
        case EB_HUEGEL:
            kuppe(&f, d->x, d->y, umriss);
            break;
        case EB_BERG:
            gipfel(&f, d->x, d->y, umriss);
            break;
        case EB_WALD:
            strich(&f, d->x - 3, d->y + 1, umriss ? 10 : 8, G_LAUB);
            if (umriss) {
                muster(&f, d->x - 6, d->y - 12, laub_kraeftig, G_LAUB);
            } else {
                muster(&f, d->x - 5, d->y - 8, laub_ruhig, G_LAUB);
            }
            break;
        default:
            strich(&f, d->x - 3, d->y + 1, umriss ? 10 : 8, G_LAUB);
            if (umriss) {
                muster(&f, d->x - 5, d->y - 12, tanne_kraeftig, G_TANNE);
            } else {
                muster(&f, d->x - 4, d->y - 9, tanne_ruhig, G_TANNE);
            }
            break;
        }
    }
    for (y = -2; y <= 2; y++) {
        for (x = -2; x <= 2; x++) {
            fluss = fluss || art(k, fx + x, fy + y) == EB_FLUSS;
        }
    }
    for (y = 0; fluss && y < SEITE; y++) {
        for (x = 0; x < SEITE; x++) {
            const int d = eb_landschaft_fluss(k, fx * SEITE + x, fy * SEITE + y);
            uint8_t farbe = d < 56 ? G_WASSER2 : umriss && d < 74 ? G_WASSER2 : G_WASSER;

            if (d < 42 && (y == 4 || y == 11) && (x + y) % 8 < 4) {
                farbe = G_WASSER3; /* kurze Wellen */
            }
            if (d < 84) {
                punkte[y * SEITE + x] = farbe;
            } else if (d < 95) {
                punkte[y * SEITE + x] = umriss ? G_DUNKEL : G_UFER;
            }
        }
    }
}

static void probe_feld(const eb_karte *k, uint8_t x, uint8_t y, int seite, uint8_t *punkte)
{
    if (entwurf == GETUPFT || seite != SEITE) {
        eb_landschaft_feld(k, x, y, seite, punkte);
    } else {
        probe_nah(k, x, y, punkte);
    }
}

/* --- Paletten. Je Kanal eine Ziffer: Amiga 0 bis F, Atari ST 0 bis 7 --- */

/* Die Plätze 0 bis 15 haben in Fenstern, Text und Leisten feste Aufgaben, siehe
   eb_kacheln.h. 16 bis 18 sind die Gegner. */
static const uint16_t amiga[2][32] = {
    /* A und B: gedämpft wie am Desktop */
    {0x111, 0xEDB, 0x322, 0xCA7, 0x8A5, 0x794, 0x243, 0x574, 0xBA6, 0x643, 0xBAA, 0x667, 0x369, 0x6AC,
     0xB42, 0xFFE, 0x92B, 0xF80, 0x0BB, 0x353, 0x795, 0x763, 0x257, 0x985, 0xDC8, 0x964, 0x832, 0xA54,
     0x544, 0x988, 0xDA4, 0x354},
    /* C: kräftiger */
    {0x111, 0xEDB, 0x322, 0xCA7, 0x8B4, 0x693, 0x142, 0x482, 0xDB5, 0x742, 0xBBB, 0x668, 0x27B, 0x6CE,
     0xD31, 0xFFF, 0x92B, 0xF80, 0x0BB, 0x363, 0x7A3, 0x9C5, 0x148, 0xA84, 0xFD7, 0xA63, 0x921, 0xC64,
     0x444, 0x999, 0xEB3, 0x254}};
static const uint16_t atari[2][16] = {
    {0x000, 0x765, 0x211, 0x653, 0x453, 0x342, 0x121, 0x232, 0x553, 0x422, 0x555, 0x333, 0x135, 0x356,
     0x621, 0x777},
    {0x000, 0x765, 0x211, 0x653, 0x452, 0x342, 0x021, 0x131, 0x652, 0x421, 0x555, 0x334, 0x036, 0x367,
     0x710, 0x777}};

/* Von Hand bestimmte Farben für 16 Farben, sonst gilt die ähnlichste */
static const uint8_t von_hand_16[][2] = {
    {EB_FARBEN, 12}, {EB_FARBEN + 1, 9}, {EB_FARBEN + 2, 11}, /* Gegner, wie bisher */
    {G_WIESE, 4}, {G_WIESE2, 5}, {G_WIESE3, 4}, {G_BODEN, 5},
    {G_LAUB, 6}, {G_LAUB1, 7}, {G_LAUB2, 5}, {G_LAUB3, 4},
    {G_TANNE, 6}, {G_TANNE1, 6}, {G_TANNE2, 7}, {G_TANNE3, 5},
    {G_HANG, 9}, {G_HANG1, 5}, {G_HANG2, 8}, {G_HANG3, 8}, {G_HANG4, 3},
    {G_FELS, 2}, {G_FELS1, 11}, {G_FELS2, 10}, {G_FELS3, 10}, {G_FELS4, 15},
    {G_UFER, 3}, {G_TIEF, 12}, {G_WASSER, 12}, {G_WASSER2, 12}, {G_WASSER3, 13},
    {G_SCHATTEN, 7}, {G_SCHWARZ, 0}, {G_DUNKEL, 2}, {G_WEISS, 15}, {G_ROT, 14}, {G_ROT2, 9},
    {G_ROT3, 14}, {G_PUTZ, 1}, {G_PUTZ2, 3}, {G_ZIEGEL, 9}, {G_ZIEGEL2, 2}, {G_SCHIEFER, 11},
    {G_SCHIEFER2, 2}, {G_SCHOTTER, 10}, {G_SCHOTTER2, 10}, {G_SCHWELLE, 9}, {G_STAHL, 10},
    {G_MESSING, 3}, {G_HOLZ, 9}, {G_HOLZ2, 2}, {G_GLUT, 14}, {G_KORN, 3}, {G_KORN2, 8},
    {G_KOHLE, 0}, {G_ERZ, 9}, {G_RAUCH, 15}, {G_RAUCH2, 10}};

typedef struct {
    int farben;
    uint8_t rgb[32][3];
    uint8_t eins[EB_G_FARBEN], zwei[EB_G_FARBEN]; /* Mischung aus zwei Farben */
    uint8_t anteil[EB_G_FARBEN];                  /* der zweiten, in Vierteln */
} umsetzung;

static int32_t weite(const uint8_t *a, int r, int g, int b)
{
    const int32_t dr = a[0] - r, dg = a[1] - g, db = a[2] - b;

    return 2 * dr * dr + 4 * dg * dg + 3 * db * db;
}

static void umsetzung_rechnen(umsetzung *u, int st)
{
    const uint16_t *worte = st ? atari[entwurf == KRAEFTIG] : amiga[entwurf == KRAEFTIG];
    int i, k, a, b, t;

    u->farben = st ? 16 : 32;
    for (i = 0; i < u->farben; i++) {
        for (k = 0; k < 3; k++) {
            const int wert = worte[i] >> (8 - 4 * k) & 15;

            u->rgb[i][k] = (uint8_t)(st ? wert * 255 / 7 : wert * 17);
        }
    }
    for (i = 0; i < EB_G_FARBEN; i++) {
        const uint8_t *c = eb_grafik_farbe((uint8_t)i);
        int32_t bester = INT32_MAX;

        u->anteil[i] = 0;
        u->eins[i] = u->zwei[i] = (uint8_t)i;
        if (i < EB_FARBEN + (st ? 0 : EB_G_FIRMEN)) {
            continue;
        }
        for (a = 0; a < u->farben; a++) {
            if ((a < EB_FARBEN || a >= EB_FARBEN + EB_G_FIRMEN) && weite(u->rgb[a], c[0], c[1], c[2]) < bester) {
                bester = weite(u->rgb[a], c[0], c[1], c[2]);
                u->eins[i] = u->zwei[i] = (uint8_t)a;
            }
        }
        /* Nur das Gelände wird gerastert, sonst zerfallen Häuser und Züge */
        for (a = 0; entwurf == GETUPFT && i >= G_WIESE && i < G_LANDSCHAFT_ENDE && a < u->farben; a++) {
            for (b = 0; b < u->farben; b++) {
                for (t = 1; t <= 2; t++) {
                    const uint8_t *p = u->rgb[a], *q = u->rgb[b];
                    /* Zwei sehr verschiedene Farben flimmern */
                    const int32_t fehler = weite(p, q[0], q[1], q[2]) / 24
                                           + weite(c, (p[0] * (4 - t) + q[0] * t) / 4,
                                                   (p[1] * (4 - t) + q[1] * t) / 4,
                                                   (p[2] * (4 - t) + q[2] * t) / 4);

                    if (fehler < bester) {
                        bester = fehler;
                        u->eins[i] = (uint8_t)a;
                        u->zwei[i] = (uint8_t)b;
                        u->anteil[i] = (uint8_t)t;
                    }
                }
            }
        }
    }
    for (i = 0; st && i < (int)(sizeof(von_hand_16) / sizeof(von_hand_16[0])); i++) {
        const uint8_t g = von_hand_16[i][0];

        if (entwurf != GETUPFT || g < G_WIESE || g >= G_LANDSCHAFT_ENDE) {
            u->eins[g] = u->zwei[g] = von_hand_16[i][1];
        }
    }
    if (entwurf == RUHIG) { /* Kuppen müssen sich vom Boden abheben */
        u->eins[G_HANG1] = u->zwei[G_HANG1] = st ? 5 : 21;
        u->eins[G_HANG3] = u->zwei[G_HANG3] = st ? 3 : 8;
        u->eins[G_HANG] = u->zwei[G_HANG] = st ? 5 : 9;
    }
    if (entwurf == KRAEFTIG && st) {
        u->eins[G_HANG3] = u->zwei[G_HANG3] = 3;
        u->eins[G_HANG1] = u->zwei[G_HANG1] = 9;
    }
    if (entwurf == KRAEFTIG) { /* dieselben Aufgaben, andere Töne */
        static const uint8_t fuer_32[][2] = {
            {G_WIESE, 4}, {G_WIESE2, 5}, {G_BODEN, 7}, {G_LAUB, 6}, {G_LAUB1, 19}, {G_LAUB2, 7},
            {G_LAUB3, 20}, {G_TANNE, 6}, {G_TANNE1, 31}, {G_TANNE2, 19}, {G_HANG, 9}, {G_HANG1, 23},
            {G_HANG2, 23}, {G_HANG3, 8}, {G_HANG4, 24}, {G_WASSER, 12}, {G_WASSER2, 12}, {G_WASSER3, 13},
            {G_ROT, 14}, {G_ROT2, 26}, {G_ROT3, 27}};

        for (i = 0; !st && i < (int)(sizeof(fuer_32) / sizeof(fuer_32[0])); i++) {
            u->eins[fuer_32[i][0]] = u->zwei[fuer_32[i][0]] = fuer_32[i][1];
        }
    }
}

static uint8_t umsetzen(const umsetzung *u, int x, int y, uint8_t farbe)
{
    static const uint8_t raster[2][2] = {{0, 2}, {3, 1}};

    /* anteil 1: jeder vierte Punkt, 2: Schachbrett */
    return raster[y & 1][x & 1] < u->anteil[farbe] ? u->zwei[farbe] : u->eins[farbe];
}

/* --- Bilder --- */

static eb_welt w;
static eb_spiel s;

static int bild(const char *ordner, const char *name, int st, int x0, int y0, int breite, int hoehe, int mal)
{
    static uint8_t punkte[720][640];
    umsetzung u;
    char pfad[1024];
    int x, y, farben = 0;
    uint8_t benutzt[32] = {0};

    umsetzung_rechnen(&u, st);
    for (y = 0; y < hoehe * mal; y++) {
        for (x = 0; x < breite * mal; x++) {
            const int bx = x0 + x / mal, by = y0 + y / mal;

            punkte[y][x] = umsetzen(&u, bx, by, eb_bild[by][bx]);
            benutzt[punkte[y][x]] = 1;
        }
    }
    for (x = 0; x < 32; x++) {
        farben += benutzt[x];
    }
    if (snprintf(pfad, sizeof(pfad), "%s/%s.png", ordner, name) >= (int)sizeof(pfad)
        || png_schreiben(pfad, &punkte[0][0], 640, breite * mal, hoehe * mal,
                         (const uint8_t (*)[3])u.rgb, u.farben, NULL) != 0) {
        exit(1);
    }
    return farben;
}

/* Derselbe Ausschnitt aus allen Entwürfen nebeneinander, für jedes Gerät. Je
   Entwurf gibt es bis zu 32 Farben, zusammen 96 */
#define TEIL_B 104
#define TEIL_H 120
#define TEIL_X 108
#define TEIL_Y 66
static uint8_t vergleich[2][2 * TEIL_H][640];
static uint8_t vergleichsfarben[2][32 * ENTWUERFE + 1][3];

static void vergleich_sammeln(int st)
{
    umsetzung u;
    int x, y;

    umsetzung_rechnen(&u, st);
    memcpy(vergleichsfarben[st][32 * entwurf], u.rgb, sizeof(u.rgb));
    memset(vergleichsfarben[st][32 * ENTWUERFE], 255, 3);
    for (y = 0; y < 2 * TEIL_H; y++) {
        uint8_t *zeile = &vergleich[st][y][entwurf * (2 * TEIL_B + 8)];

        for (x = 0; x < 2 * TEIL_B; x++) {
            const int bx = TEIL_X + x / 2, by = TEIL_Y + y / 2;

            zeile[x] = (uint8_t)(32 * entwurf + umsetzen(&u, bx, by, eb_bild[by][bx]));
        }
        for (; x < 2 * TEIL_B + 8 && entwurf < ENTWUERFE - 1; x++) {
            zeile[x] = 32 * ENTWUERFE;
        }
    }
}

/* Verschiedene Kacheln auf der ganzen Karte nach dem Umsetzen */
static int kacheln_zaehlen(int st)
{
    static uint8_t kacheln[EB_KARTE_FELDER][SEITE * SEITE];
    static uint32_t summen[EB_KARTE_FELDER];
    umsetzung u;
    int anzahl = 0, x, y, i;

    umsetzung_rechnen(&u, st);
    for (y = 0; y < EB_KARTE_HOEHE; y++) {
        for (x = 0; x < EB_KARTE_BREITE; x++) {
            uint8_t *neu = kacheln[anzahl];
            uint32_t summe = 2166136261U;

            probe_feld(&w.karte, (uint8_t)x, (uint8_t)y, SEITE, neu);
            for (i = 0; i < SEITE * SEITE; i++) {
                neu[i] = umsetzen(&u, i % SEITE, i / SEITE, neu[i]);
                summe = (summe ^ neu[i]) * 16777619U;
            }
            for (i = 0; i < anzahl && (summen[i] != summe || memcmp(kacheln[i], neu, SEITE * SEITE) != 0); i++) {
            }
            if (i == anzahl) {
                summen[anzahl++] = summe;
            }
        }
    }
    return anzahl;
}

int main(int argc, char *argv[])
{
    static const char *const namen[ENTWUERFE] = {"a-getupft", "b-ruhig", "c-kraeftig"};
    /* Dortmund mit Fluss, Hügeln und Konkurrenz, Hagen mit Bergen */
    static const uint8_t orte[2][2] = {{111, 63}, {107, 80}};
    char name[64];
    int ort, st;

    if (argc != 2) {
        fprintf(stderr, "Aufruf: stilprobe_alt Ordner\n");
        return 1;
    }
    if (eb_vorfuehrung(&w, (uint32_t)sizeof(w), 1838) == NULL || !eb_vorfuehrung_konkurrenz(&w)) {
        return 1;
    }
    eb_bild_start();
    if (!eb_spiel_start(&s, &w, 0, BREITE, HOEHE)) {
        return 1;
    }
    eb_spiel_tempo(&s, 1);
    while (w.tick < (uint32_t)400 * EB_TICKS_PRO_TAG) {
        eb_spiel_zeit(&s, 100);
        while (s.fenster >= EB_FENSTER_ZEITUNG) {
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        }
    }
    for (entwurf = 0; entwurf < ENTWUERFE; entwurf++) {
        memset(fertig, 0, sizeof(fertig));
        for (ort = 0; ort < 2; ort++) {
            eb_ansicht_zentrieren(&s.ansicht, orte[ort][0], orte[ort][1]);
            eb_bild_zeichnen(&s, 0);
            for (st = 0; st < 2; st++) {
                int farben;

                snprintf(name, sizeof(name), "%s-%s%s", st ? "atari" : "amiga", namen[entwurf],
                         ort == 0 ? "" : "-berge");
                farben = bild(argv[1], name, st, 0, 0, BREITE, HOEHE, 2);
                printf("%s: %d Farben\n", name, farben);
                if (ort == 0) {
                    vergleich_sammeln(st);
                }
            }
        }
        for (st = 0; st < 2; st++) {
            const int anzahl = kacheln_zaehlen(st);

            printf("%s %s: %d Kacheln auf der ganzen Karte, %d KB\n", st ? "atari" : "amiga", namen[entwurf],
                   anzahl, anzahl * SEITE * SEITE * (st ? 4 : 5) / 8 / 1024);
        }
    }
    for (st = 0; st < 2; st++) {
        char pfad[1024];

        if (snprintf(pfad, sizeof(pfad), "%s/vergleich-%s.png", argv[1], st ? "atari" : "amiga")
                >= (int)sizeof(pfad)
            || png_schreiben(pfad, &vergleich[st][0][0], 640, 640, 2 * TEIL_H,
                             (const uint8_t (*)[3])vergleichsfarben[st], 32 * ENTWUERFE + 1, NULL) != 0) {
            return 1;
        }
    }
    return 0;
}
