#include "eb_szene.h"

#include "eb_bauten.h"
#include "eb_landschaft.h"
#include "eb_lokbild.h"
#include "eb_zeichnen.h"

static void kasten(const eb_flaeche *f, int x, int y, int breite, int hoehe, uint8_t farbe)
{
    int i, j;

    for (j = y; j < y + hoehe; j++) {
        for (i = x; i < x + breite; i++) {
            eb_g_punkt(f, i, j, farbe);
        }
    }
}

/* Weiche Hügellinie, 0 bis 255. weite: Punkte von Kuppe zu Kuppe */
static int huegellinie(int x, int weite, int nummer)
{
    const int i = x / weite, t = x % weite;
    const int a = eb_grafik_wurf(i, nummer, 21), b = eb_grafik_wurf(i + 1, nummer, 21);
    /* 3t² - 2t³ in Schritten von 1/64 */
    const int u = t * 64 / weite;
    const int w = (3 * 64 - 2 * u) * u * u / (64 * 64);

    return a + (b - a) * w / 64;
}

/* Farbverlauf mit Raster zwischen den Stufen */
static uint8_t verlauf(const uint8_t *farben, int anzahl, int x, int y, int hoehe)
{
    static const uint8_t raster[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const int wert = y * (anzahl - 1) * 16 / hoehe;
    const int stufe = wert / 16 + (wert % 16 > raster[y & 3][x & 3]);

    return farben[stufe >= anzahl ? anzahl - 1 : stufe];
}

static void wolke(const eb_flaeche *f, int x, int y, int breit, int nummer)
{
    int i, j;

    for (i = 0; i < breit; i++) {
        const int rand = i < breit - i ? i : breit - i;
        const int hoch = 1 + (rand > 16 ? 16 : rand) * (60 + huegellinie(i, 9, nummer)) / 500;

        for (j = 0; j < hoch; j++) {
            eb_g_punkt(f, x + i, y - j, j < 2 ? G_HIMMEL4 : G_WEISS);
        }
    }
}

static void gleisbett(const eb_flaeche *f, int x, int y, int breite)
{
    int i;

    /* y ist die Oberkante der Schiene */
    for (i = 0; i < breite; i++) {
        const uint8_t w = eb_grafik_wurf(i, y, 31);

        kasten(f, x + i, y + 2, 1, 1, i % 6 < 4 ? G_SCHWELLE : G_SCHOTTER2);
        kasten(f, x + i, y + 3, 1, 2, w < 90 ? G_SCHOTTER2 : G_SCHOTTER);
        eb_g_punkt(f, x + i, y, G_STAHL);
        eb_g_punkt(f, x + i, y + 1, G_DUNKEL);
    }
}

void eb_szene_landschaft(const eb_flaeche *ziel, int x, int y, int breite, int hoehe)
{
    static const uint8_t himmel[4] = {G_HIMMEL, G_HIMMEL2, G_HIMMEL3, G_HIMMEL4};
    eb_flaeche f = *ziel;
    const int boden = hoehe - 20;
    int i, j;

    f.oben = y;
    f.unten = y + hoehe;
    for (i = 0; i < breite; i++) {
        const int fern = boden - 5 - huegellinie(i, 60, 1) * 14 / 255;
        const int nah = boden - huegellinie(i + 30, 44, 2) * 8 / 255;

        for (j = 0; j < hoehe; j++) {
            eb_g_punkt(&f, x + i, y + j,
                       j >= boden + 2 ? (eb_grafik_wurf(i, j, 33) < 40 ? G_WIESE2 : G_WIESE)
                       : j >= nah    ? G_WIESE2
                       : j >= fern   ? (j == fern ? G_FERN : G_FERN2)
                                     : verlauf(himmel, 4, i, j, boden));
        }
    }
    wolke(&f, x + breite / 5, y + 12, 34, 3);
    wolke(&f, x + breite * 3 / 5, y + 9, 46, 4);
    for (i = 6; i < breite - 8; i += 9 + eb_grafik_wurf(i, 1, 35) % 22) {
        eb_landschaft_baum(&f, x + i, y + boden + 3 + eb_grafik_wurf(i, 2, 35) % 4,
                           eb_grafik_wurf(i, 3, 35) < 110);
    }
    gleisbett(&f, x, y + hoehe - EB_SZENE_SCHIENE, breite);
}

/* --- Zeitung --- */

#define DRUCK_BREITE 320
#define DRUCK_HOEHE 80

static void dampf(const eb_flaeche *f, int x, int y, int anzahl)
{
    int i, a, b;

    for (i = 0; i < anzahl; i++) {
        const int r = 2 + i * 2 / 3, mx = x - i * (5 + i / 2), my = y - 2 - i * 3 / 2;

        for (b = -r; b <= r; b++) {
            for (a = -r; a <= r; a++) {
                if (a * a + b * b <= r * r + 1) {
                    eb_g_punkt(f, mx + a, my + b, a + b > r / 2 ? G_RAUCH2 : a + b < -r / 2 ? G_WEISS : G_RAUCH);
                }
            }
        }
    }
}

void eb_szene_druck(const eb_flaeche *ziel, int x, int y, int breite, int hoehe, int motiv)
{
    static uint8_t puffer[DRUCK_HOEHE * DRUCK_BREITE];
    const eb_flaeche f = {puffer, DRUCK_BREITE, 0, DRUCK_HOEHE};
    const int schiene = hoehe - EB_SZENE_SCHIENE;
    int i, j, vorn;

    if (breite > DRUCK_BREITE || hoehe > DRUCK_HOEHE) {
        return;
    }
    eb_szene_landschaft(&f, 0, 0, breite, hoehe);
    if (motiv == EB_DRUCK_KRISE) {
        /* Stillgelegte Fabrik, davor ein leerer Wagen */
        eb_bauten_betrieb(&f, 5, 60, hoehe - 14);
        eb_bauten_betrieb(&f, 4, 100, hoehe - 14);
        eb_bauten_stadthaus(&f, 130, hoehe - 25, 1);
        eb_bauten_stadthaus(&f, 143, hoehe - 25, 2);
        eb_bauten_haus(&f, 160, hoehe - 24, 4);
        (void)eb_lokbild_wagen(&f, breite - 50, schiene, 2, 1);
    } else if (motiv == EB_DRUCK_BAU) {
        /* Das Gleis hört auf, Schienen und Schwellen liegen bereit */
        kasten(&f, breite / 2 + 20, schiene, breite, 5, G_WIESE);
        for (i = 0; i < 4; i++) {
            kasten(&f, breite / 2 + 34 + 2 * i, schiene - 2 * i + 2, 24 - 4 * i, 1, G_SCHWELLE);
        }
        (void)eb_lokbild_wagen(&f, breite / 2 + 6, schiene, 4, 0);
        (void)eb_lokbild_wagen(&f, breite / 2 - 21, schiene, 4, 0);
        for (i = 0; i < 5; i++) { /* Arbeiter */
            const int ax = breite / 2 + 22 + 17 * i;

            kasten(&f, ax, schiene - 7, 2, 2, G_PUTZ);
            kasten(&f, ax - 1, schiene - 5, 4, 5, i % 2 != 0 ? G_DUNKEL : G_WASSER);
            kasten(&f, ax, schiene, 1, 3, G_SCHWARZ);
            kasten(&f, ax + 2, schiene, 1, 3, G_SCHWARZ);
            kasten(&f, ax + 3, schiene - 8 + i % 3, 1, 8, G_HOLZ2);
        }
    } else {
        const uint8_t lok = (uint8_t)(motiv < EB_LOKBILDER ? motiv : 1);

        vorn = breite - (motiv < EB_LOKBILDER ? 80 : 60);
        i = vorn - eb_lokbild_lok(&f, vorn, schiene, lok);
        for (j = 0; j < 4; j++) {
            static const uint8_t waren[4] = {0, 1, 1, 2};

            i -= eb_lokbild_wagen(&f, i, schiene, waren[j], 0);
        }
        dampf(&f, vorn - eb_lokbild_schornstein(lok), schiene - 32, 6);
    }
    /* Helligkeit statt Farbe, mit feinem Raster wie im Druck */
    for (j = 0; j < hoehe; j++) {
        for (i = 0; i < breite; i++) {
            const uint8_t *c = eb_grafik_farbe(puffer[j * DRUCK_BREITE + i]);
            const int hell = (3 * c[0] + 6 * c[1] + c[2]) / 10 + ((i + j) % 2 != 0 ? 14 : -6);
            const int stufe = hell < 66 ? 0 : (hell - 26) / 44;

            eb_g_punkt(ziel, x + i, y + j, (uint8_t)(G_SEPIA + (stufe > 4 ? 4 : stufe)));
        }
    }
}

/* --- Titelbild --- */

/* Ein Punkt der verdoppelten Vorlage, schräge Kanten geglättet */
static uint8_t doppelt(const uint8_t *q, int breite, int hoehe, int x, int y)
{
    const int a = x / 2, b = y / 2;
    const uint8_t e = q[b * breite + a];
    uint8_t senkrecht, waagerecht, gegen_s, gegen_w;

    if (a < 1 || b < 1 || a >= breite - 1 || b >= hoehe - 1) {
        return e;
    }
    senkrecht = q[(b + ((y & 1) != 0 ? 1 : -1)) * breite + a];
    gegen_s = q[(b + ((y & 1) != 0 ? -1 : 1)) * breite + a];
    waagerecht = q[b * breite + a + ((x & 1) != 0 ? 1 : -1)];
    gegen_w = q[b * breite + a + ((x & 1) != 0 ? -1 : 1)];
    return senkrecht == waagerecht && senkrecht != gegen_w && waagerecht != gegen_s ? senkrecht : e;
}

#define ZUG_BREITE 320
#define ZUG_HOEHE 60

/* Der Zug im Vordergrund, doppelt so groß wie in den Fenstern */
static void titelzug(const eb_flaeche *f, int schiene)
{
    static const uint8_t waren[8] = {0, 1, 1, 1, 6, 2, 2, 2};
    static uint8_t puffer[ZUG_HOEHE * ZUG_BREITE];
    const eb_flaeche z = {puffer, ZUG_BREITE, 0, ZUG_HOEHE};
    int x = 284, i;

    kasten(&z, 0, 0, ZUG_BREITE, ZUG_HOEHE, 255);
    dampf(&z, x - eb_lokbild_schornstein(7), ZUG_HOEHE - 34, 9);
    x -= eb_lokbild_lok(&z, x, ZUG_HOEHE - 1, 7);
    for (i = 0; i < 8; i++) {
        x -= eb_lokbild_wagen(&z, x, ZUG_HOEHE - 1, waren[i], 0);
    }
    for (i = 0; i < 4 * ZUG_BREITE * ZUG_HOEHE; i++) {
        const int px = i % (2 * ZUG_BREITE), py = i / (2 * ZUG_BREITE);
        const uint8_t farbe = doppelt(puffer, ZUG_BREITE, ZUG_HOEHE, px, py);

        if (farbe != 255) {
            eb_g_punkt(f, px, schiene - 2 * ZUG_HOEHE + 2 + py, farbe);
        }
    }
}

static void telegrafenmast(const eb_flaeche *f, int x, int y)
{
    int i;

    kasten(f, x, y - 62, 2, 62, G_HOLZ2);
    kasten(f, x, y - 62, 1, 62, G_HOLZ);
    for (i = 0; i < 2; i++) {
        kasten(f, x - 8, y - 58 + 8 * i, 18, 2, G_HOLZ2);
        kasten(f, x - 7, y - 60 + 8 * i, 2, 2, G_WEISS);
        kasten(f, x + 7, y - 60 + 8 * i, 2, 2, G_WEISS);
    }
}

void eb_szene_titelbild(uint8_t *punkte)
{
    static const uint8_t himmel[6] = {G_HIMMEL, G_HIMMEL, G_HIMMEL2, G_HIMMEL3, G_HIMMEL4, G_ABEND};
    const eb_flaeche f = {punkte, EB_TITELBILD_BREITE, 0, EB_TITELBILD_HOEHE};
    const int boden = 212, schiene = 316;
    int x, y, i;

    for (x = 0; x < EB_TITELBILD_BREITE; x++) {
        const int fern = 186 - huegellinie(x, 130, 5) * 46 / 255;
        const int mitte = 206 - huegellinie(x + 60, 90, 6) * 30 / 255;

        for (y = 0; y < EB_TITELBILD_HOEHE; y++) {
            const int dx = x - 548, dy = y - 128;
            uint8_t farbe;

            if (y < fern) {
                farbe = dx * dx + dy * dy < 24 * 24 ? G_WEISS
                        : dx * dx + dy * dy < 29 * 29 && (x + y) % 2 != 0 ? G_WEISS
                                                       : verlauf(himmel, 6, x, y, 186);
            } else if (y < mitte) {
                farbe = y < fern + 2 ? G_FERN : (x + y) % 2 != 0 && y < fern + 5 ? G_FERN : G_FERN2;
            } else if (y < boden) {
                farbe = y == mitte ? G_WIESE2 : G_BODEN;
            } else {
                const uint8_t w = eb_grafik_wurf(x, y, 41);

                farbe = w < 24 ? G_WIESE2 : w > 240 ? G_WIESE3 : G_WIESE;
            }
            punkte[y * EB_TITELBILD_BREITE + x] = farbe;
        }
    }
    wolke(&f, 40, 92, 90, 7);
    wolke(&f, 150, 64, 60, 8);
    wolke(&f, 430, 78, 84, 9);
    wolke(&f, 566, 100, 62, 10);
    /* Wald am Hang, von hinten nach vorn */
    for (y = 206; y < 224; y += 3) {
        for (x = eb_grafik_wurf(y, 1, 43) % 7; x < EB_TITELBILD_BREITE; x += 5 + eb_grafik_wurf(x, y, 43) % 5) {
            if (huegellinie(x, 70, 11) > 60 + (y - 206) * 7) {
                eb_landschaft_baum(&f, x, y, eb_grafik_wurf(x, y, 44) < 110);
            }
        }
    }
    /* Links die Stadt, rechts die Industrie */
    eb_bauten_kirche(&f, 74, 222);
    for (i = 0; i < 34; i++) {
        const int reihe = i / 9;
        const int hx = 8 + (i % 9) * 17 + (reihe & 1) * 8, hy = 226 + reihe * 10;

        if (hx > 62 && hx < 90 && reihe == 0) {
            continue;
        }
        if (reihe < 2 && eb_grafik_wurf(i, 1, 45) < 120) {
            eb_bauten_stadthaus(&f, hx, hy + 1, i);
        } else {
            eb_bauten_haus(&f, hx, hy, i);
        }
    }
    eb_bauten_betrieb(&f, 0, 500, 240);
    eb_bauten_betrieb(&f, 4, 536, 238);
    eb_bauten_betrieb(&f, 5, 574, 240);
    eb_bauten_betrieb(&f, 7, 612, 238);
    eb_bauten_betrieb(&f, 6, 486, 258);
    for (i = 0; i < 9; i++) {
        eb_bauten_haus(&f, 508 + i * 14, 247 + (i & 1) * 6, i + 2);
    }
    /* Brücke im Vordergrund: Bögen über dem Fluss */
    for (y = schiene + 10; y < EB_TITELBILD_HOEHE; y++) {
        for (x = 0; x < EB_TITELBILD_BREITE; x++) {
            const int bogen = x % 64 - 32, unten = y - (schiene + 40);
            const int offen = unten >= 0 ? bogen > -25 && bogen < 25
                                         : bogen * bogen + unten * unten < 25 * 25;

            punkte[y * EB_TITELBILD_BREITE + x] =
                offen ? (y > schiene + 28 + (x / 7 % 3) ? (eb_grafik_wurf(x / 6, y, 47) < 40 ? G_WASSER3 : G_WASSER) : G_TANNE)
                : y < schiene + 13 ? G_PUTZ
                : (y + (y / 5 & 1) * 3) % 5 == 0 || (x + y / 5 * 5) % 11 == 0 ? G_PUTZ2 : G_SCHOTTER;
        }
    }
    for (x = 40; x < EB_TITELBILD_BREITE; x += 140) {
        telegrafenmast(&f, x, schiene);
        for (i = 0; i < 140; i++) { /* durchhängender Draht */
            eb_g_punkt(&f, x + i, schiene - 58 + (i * (140 - i)) / 500, G_DUNKEL);
            eb_g_punkt(&f, x + i, schiene - 50 + (i * (140 - i)) / 500, G_DUNKEL);
        }
    }
    kasten(&f, 0, schiene + 6, EB_TITELBILD_BREITE, 4, G_SCHOTTER);
    for (x = 0; x < EB_TITELBILD_BREITE; x++) {
        kasten(&f, x, schiene, 1, 2, G_STAHL);
        kasten(&f, x, schiene + 2, 1, 1, G_DUNKEL);
        kasten(&f, x, schiene + 3, 1, 3, x % 10 < 6 ? G_SCHWELLE : G_SCHOTTER2);
    }
    titelzug(&f, schiene);
}

/* --- Erkennungsbild --- */

#define HALB (EB_ERKENNUNGSBILD_SEITE / 2)

void eb_szene_erkennungsbild(uint8_t *punkte)
{
    static uint8_t puffer[HALB * HALB];
    const uint8_t lok = 3; /* Reihenfolge wie in daten/spiel/loks.txt */
    const eb_flaeche f = {punkte, EB_ERKENNUNGSBILD_SEITE, 0, EB_ERKENNUNGSBILD_SEITE};
    const eb_flaeche halb = {puffer, HALB, 0, HALB};
    const int schiene = EB_ERKENNUNGSBILD_SEITE - EB_SZENE_SCHIENE, mast = 12, oben = 13;
    int x, y, i;

    eb_szene_landschaft(&f, 0, 0, EB_ERKENNUNGSBILD_SEITE, EB_ERKENNUNGSBILD_SEITE);
    kasten(&f, mast, oben - 4, 3, schiene - oben + 4, G_HOLZ2);
    kasten(&f, mast, oben - 4, 1, schiene - oben + 4, G_HOLZ);
    for (i = 0; i < 2; i++) { /* zwei Querträger mit durchhängenden Drähten */
        y = oben + 9 * i;
        kasten(&f, mast - 9, y, 21, 2, G_HOLZ2);
        kasten(&f, mast - 8, y - 3, 3, 3, G_WEISS);
        kasten(&f, mast + 8, y - 3, 3, 3, G_WEISS);
        for (x = mast + 11; x < EB_ERKENNUNGSBILD_SEITE; x++) {
            eb_g_punkt(&f, x, y - 2 + (x - mast - 11) * (150 - x) / 900, G_DUNKEL);
        }
    }
    /* Lok und Dampf doppelt so groß wie in den Fenstern */
    kasten(&halb, 0, 0, HALB, HALB, 255);
    dampf(&halb, HALB - 3 - eb_lokbild_schornstein(lok), HALB - 30, 4);
    (void)eb_lokbild_lok(&halb, HALB - 3, HALB - 1, lok);
    for (y = 0; y < EB_ERKENNUNGSBILD_SEITE; y++) {
        for (x = 0; x < EB_ERKENNUNGSBILD_SEITE; x++) {
            const uint8_t farbe = doppelt(puffer, HALB, HALB, x, y);

            if (farbe != 255) {
                eb_g_punkt(&f, x, y + schiene - EB_ERKENNUNGSBILD_SEITE + 2, farbe);
            }
        }
    }
    for (i = 0; i < EB_ERKENNUNGSBILD_SEITE; i++) { /* dunkler Rand */
        eb_g_punkt(&f, i, 0, G_DUNKEL);
        eb_g_punkt(&f, i, EB_ERKENNUNGSBILD_SEITE - 1, G_DUNKEL);
        eb_g_punkt(&f, 0, i, G_DUNKEL);
        eb_g_punkt(&f, EB_ERKENNUNGSBILD_SEITE - 1, i, G_DUNKEL);
    }
}
