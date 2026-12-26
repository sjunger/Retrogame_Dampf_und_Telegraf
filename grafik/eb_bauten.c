#include "eb_netz.h"
#include "eb_bauten.h"

#include "eb_kreuzung.h"
#include "eb_landschaft.h"

#define F 16 /* Punkte je Feld in der nahen Stufe */

static void kasten(const eb_flaeche *f, int x, int y, int breite, int hoehe, uint8_t farbe)
{
    int i, j;

    for (j = y; j < y + hoehe; j++) {
        for (i = x; i < x + breite; i++) {
            eb_g_punkt(f, i, j, farbe);
        }
    }
}

static void linie(const eb_flaeche *f, int x, int y, int x2, int y2, uint8_t farbe)
{
    const int n = (y2 > y ? y2 - y : y - y2) + (x2 > x ? x2 - x : x - x2);
    int i;

    for (i = 0; i <= n; i++) {
        eb_g_punkt(f, x + (x2 - x) * i / n, y + (y2 - y) * i / n, farbe);
    }
}

static void scheibe(const eb_flaeche *f, int x, int y, int radius, uint8_t farbe)
{
    int i, j;

    for (j = -radius; j <= radius; j++) {
        for (i = -radius; i <= radius; i++) {
            if (i * i + j * j <= radius * radius + radius / 2) {
                eb_g_punkt(f, x + i, y + j, farbe);
            }
        }
    }
}

/* --- Häuser, nahe Stufe. x, y ist links oben --- */

void eb_bauten_haus(const eb_flaeche *f, int x, int y, int n)
{
    const int breit = 7 + n % 3;
    const int schiefer = n % 3 == 1, ziegel = n % 4 == 0;
    int i;

    kasten(f, x + 2, y + 9, breit, 1, G_SCHATTEN);
    kasten(f, x + breit, y + 4, 2, 5, G_SCHATTEN);
    kasten(f, x, y + 5, breit, 4, ziegel ? G_ZIEGEL : G_PUTZ);
    kasten(f, x + breit - 1, y + 5, 1, 4, ziegel ? G_ZIEGEL2 : G_PUTZ2);
    for (i = x + 1; i < x + breit - 1; i += 2) {
        eb_g_punkt(f, i, y + 6, G_DUNKEL);
    }
    kasten(f, x + 1, y, breit - 2, 1, schiefer ? G_STAHL : G_ROT3);
    kasten(f, x, y + 1, breit, 2, schiefer ? G_SCHIEFER : G_ROT);
    kasten(f, x, y + 3, breit, 2, schiefer ? G_SCHIEFER2 : G_ROT2);
    eb_g_punkt(f, x + breit - 3, y - 1, G_ZIEGEL2);
}

/* Mietshaus der wachsenden Städte: zwei Stockwerke mehr */
void eb_bauten_stadthaus(const eb_flaeche *f, int x, int y, int n)
{
    const uint8_t wand = n % 3 == 0 ? G_ZIEGEL : n % 3 == 1 ? G_PUTZ : G_PUTZ2;
    int i, j;

    kasten(f, x + 10, y + 1, 2, 9, G_SCHATTEN);
    kasten(f, x + 2, y + 10, 9, 1, G_SCHATTEN);
    kasten(f, x, y, 10, 10, wand);
    kasten(f, x + 9, y, 1, 10, n % 3 == 1 ? G_PUTZ2 : G_ZIEGEL2);
    for (j = 1; j < 9; j += 3) {
        for (i = 1; i < 9; i += 2) {
            kasten(f, x + i, y + j, 1, 2, G_DUNKEL);
        }
    }
    kasten(f, x + 1, y - 4, 8, 1, G_STAHL);
    kasten(f, x, y - 3, 10, 2, G_SCHIEFER);
    kasten(f, x, y - 1, 10, 1, G_SCHIEFER2);
    eb_g_punkt(f, x + 2, y - 5, G_ZIEGEL2);
    eb_g_punkt(f, x + 7, y - 5, G_ZIEGEL2);
}

void eb_bauten_kirche(const eb_flaeche *f, int x, int y)
{
    int i;

    kasten(f, x + 4, y + 11, 11, 1, G_SCHATTEN);
    kasten(f, x + 4, y + 6, 9, 5, G_PUTZ);
    kasten(f, x + 4, y + 2, 9, 2, G_SCHIEFER);
    kasten(f, x + 4, y + 4, 9, 2, G_SCHIEFER2);
    kasten(f, x, y, 5, 11, G_PUTZ);
    kasten(f, x + 4, y, 1, 11, G_PUTZ2);
    for (i = 0; i < 6; i++) {
        kasten(f, x + 2 - i / 2, y - 6 + i, i / 2, 1, G_STAHL);
        kasten(f, x + 2, y - 6 + i, i / 2 + 1, 1, G_SCHIEFER2);
    }
    eb_g_punkt(f, x + 2, y + 3, G_DUNKEL);
    for (i = 6; i < 12; i += 2) {
        eb_g_punkt(f, x + i, y + 8, G_DUNKEL);
    }
}

/* --- Betriebe, nahe Stufe. x, y ist die Mitte unten, höchstens 24 x 20 --- */

static void halle(const eb_flaeche *f, int x, int y, int breite, uint8_t dach, uint8_t dach2,
                  uint8_t wand)
{
    int i;

    kasten(f, x + 1, y, breite, 1, G_SCHATTEN);
    kasten(f, x, y - 5, breite, 5, wand);
    for (i = 2; i < breite - 1; i += 3) {
        kasten(f, x + i, y - 4, 1, 2, G_DUNKEL);
    }
    kasten(f, x, y - 8, breite, 2, dach);
    kasten(f, x, y - 6, breite, 1, dach2);
}

static void schornstein(const eb_flaeche *f, int x, int y, int hoehe)
{
    kasten(f, x, y - hoehe, 3, hoehe, G_ZIEGEL);
    kasten(f, x + 2, y - hoehe, 1, hoehe, G_ZIEGEL2);
    kasten(f, x, y - hoehe, 3, 1, G_DUNKEL);
    scheibe(f, x + 3, y - hoehe - 3, 1, G_RAUCH2);
    scheibe(f, x + 6, y - hoehe - 5, 2, G_RAUCH);
}

static void foerderturm(const eb_flaeche *f, int x, int y, uint8_t halde)
{
    int i;

    halle(f, x - 1, y, 11, G_SCHIEFER, G_SCHIEFER2, G_ZIEGEL);
    linie(f, x - 6, y - 15, x - 9, y - 1, G_HOLZ2);
    linie(f, x - 5, y - 15, x - 2, y - 1, G_HOLZ2);
    kasten(f, x - 8, y - 8, 6, 1, G_HOLZ);
    scheibe(f, x - 6, y - 16, 2, G_DUNKEL);
    eb_g_punkt(f, x - 6, y - 16, G_STAHL);
    for (i = 0; i < 4; i++) { /* Halde */
        kasten(f, x + 10 - i, y - 3 + i, 1 + 2 * i, 1, halde);
    }
}

static void feld_mit(const eb_flaeche *f, int x, int y, int breite, int hoehe)
{
    int i;

    for (i = 0; i < hoehe; i++) {
        kasten(f, x, y + i, breite, 1, i % 2 != 0 ? G_KORN2 : G_KORN);
    }
}

static void windmuehle(const eb_flaeche *f, int x, int y)
{
    int i;

    for (i = 0; i < 11; i++) {
        kasten(f, x - 2 - i / 4, y - 11 + i, 5 + i / 4 * 2, 1, i < 3 ? G_SCHIEFER2 : G_PUTZ);
        eb_g_punkt(f, x + 2 + i / 4, y - 11 + i, G_PUTZ2);
    }
    kasten(f, x - 1, y - 3, 2, 3, G_HOLZ2);
    kasten(f, x - 3, y, 9, 1, G_SCHATTEN);
    linie(f, x - 7, y - 16, x + 7, y - 4, G_DUNKEL);
    linie(f, x + 6, y - 17, x - 6, y - 3, G_DUNKEL);
    linie(f, x - 7, y - 15, x - 3, y - 11, G_WEISS);
    linie(f, x + 7, y - 16, x + 3, y - 12, G_WEISS);
    linie(f, x + 7, y - 5, x + 3, y - 9, G_WEISS);
    linie(f, x - 6, y - 4, x - 2, y - 8, G_WEISS);
}

/* Reihenfolge wie in daten/spiel/betriebe.txt, für weitere gibt es eine Halle */
void eb_bauten_betrieb(const eb_flaeche *f, int art, int x, int y)
{
    int i;

    switch (art) {
    case 0: /* Zeche */
        foerderturm(f, x, y, G_KOHLE);
        break;
    case 1: /* Erzgrube */
        foerderturm(f, x, y, G_ERZ);
        break;
    case 2: /* Schäferei */
        kasten(f, x - 10, y - 9, 20, 10, G_WIESE3);
        for (i = 0; i < 20; i += 3) {
            kasten(f, x - 10 + i, y - 10, 1, 2, G_HOLZ2);
            kasten(f, x - 10 + i, y, 1, 2, G_HOLZ2);
        }
        kasten(f, x - 10, y - 9, 20, 1, G_HOLZ);
        kasten(f, x - 10, y + 1, 20, 1, G_HOLZ);
        for (i = 0; i < 6; i++) {
            const int sx = x - 8 + i * 5 % 16, sy = y - 7 + i * 7 % 6;

            kasten(f, sx, sy, 3, 2, G_WEISS);
            eb_g_punkt(f, sx + 3, sy, G_DUNKEL);
            eb_g_punkt(f, sx, sy + 2, G_SCHATTEN);
        }
        break;
    case 3: /* Bauernhof */
        feld_mit(f, x - 11, y - 11, 9, 12);
        halle(f, x, y, 11, G_ROT, G_ROT2, G_HOLZ);
        kasten(f, x + 4, y - 4, 3, 4, G_HOLZ2);
        break;
    case 4: /* Hütte */
        halle(f, x - 10, y, 14, G_SCHIEFER, G_SCHIEFER2, G_ZIEGEL);
        for (i = 0; i < 3; i++) {
            kasten(f, x - 8 + 4 * i, y - 4, 2, 2, G_GLUT);
        }
        kasten(f, x + 5, y - 9, 5, 9, G_SCHIEFER2);
        kasten(f, x + 6, y - 11, 3, 2, G_DUNKEL);
        kasten(f, x + 6, y - 2, 3, 2, G_GLUT);
        schornstein(f, x - 5, y - 8, 7);
        break;
    case 5: /* Weberei: Sheddach */
        for (i = 0; i < 18; i++) {
            const int hoch = i % 6 / 2;

            kasten(f, x - 10 + i, y - 7 - hoch, 1, 2 + hoch, i % 6 == 5 ? G_STAHL : G_SCHIEFER);
        }
        kasten(f, x - 10, y - 5, 18, 5, G_ZIEGEL);
        kasten(f, x - 9, y, 20, 1, G_SCHATTEN);
        for (i = 2; i < 17; i += 3) {
            kasten(f, x - 10 + i, y - 4, 1, 2, G_MESSING);
        }
        schornstein(f, x + 8, y, 14);
        break;
    case 6: /* Mühle */
        windmuehle(f, x, y);
        break;
    case 7: /* Maschinenfabrik */
        halle(f, x - 10, y, 9, G_ROT, G_ROT2, G_ZIEGEL);
        halle(f, x - 1, y, 9, G_SCHIEFER, G_SCHIEFER2, G_ZIEGEL);
        schornstein(f, x + 8, y, 13);
        break;
    default:
        halle(f, x - 8, y, 16, G_SCHIEFER, G_SCHIEFER2, G_PUTZ);
        break;
    }
}

/* Die mittlere Stufe: dasselbe in halber Größe, auf das Wichtigste verkürzt */
static void haus_mittel(const eb_flaeche *f, int x, int y, int n, int gross)
{
    const int schiefer = gross || n % 3 == 1;

    kasten(f, x + 1, y + 4 + gross, 4, 1, G_SCHATTEN);
    kasten(f, x, y + 2, 4, 2 + gross, n % 4 == 0 ? G_ZIEGEL : G_PUTZ);
    if (gross) {
        eb_g_punkt(f, x + 1, y + 3, G_DUNKEL);
        eb_g_punkt(f, x + 3, y + 3, G_DUNKEL);
    }
    kasten(f, x, y, 4, 1, schiefer ? G_SCHIEFER : G_ROT);
    kasten(f, x, y + 1, 4, 1, schiefer ? G_SCHIEFER2 : G_ROT2);
}

static void betrieb_mittel(const eb_flaeche *f, int art, int x, int y)
{
    if (art == 2) {
        kasten(f, x - 5, y - 4, 10, 5, G_WIESE3);
        kasten(f, x - 4, y - 3, 2, 1, G_WEISS);
        kasten(f, x, y - 2, 2, 1, G_WEISS);
        kasten(f, x + 2, y - 4, 2, 1, G_WEISS);
        return;
    }
    if (art == 6) {
        kasten(f, x - 1, y - 5, 3, 5, G_PUTZ);
        linie(f, x - 3, y - 8, x + 3, y - 2, G_DUNKEL);
        linie(f, x + 3, y - 8, x - 3, y - 2, G_DUNKEL);
        return;
    }
    kasten(f, x - 4, y, 9, 1, G_SCHATTEN);
    kasten(f, x - 4, y - 3, 8, 3, art == 3 ? G_HOLZ : G_ZIEGEL);
    kasten(f, x - 4, y - 5, 8, 2, art == 3 ? G_ROT : G_SCHIEFER);
    if (art == 3) {
        feld_mit(f, x - 8, y - 4, 4, 5);
    } else if (art < 2) {
        linie(f, x - 5, y - 9, x - 7, y - 1, G_HOLZ2);
        kasten(f, x - 6, y - 9, 2, 2, G_DUNKEL);
        kasten(f, x + 5, y - 2, 3, 2, art == 0 ? G_KOHLE : G_ERZ);
    } else {
        kasten(f, x + 4, y - 8, 1, 8, G_ZIEGEL2);
        kasten(f, x + 5, y - 10, 2, 2, G_RAUCH2);
        if (art == 4) {
            kasten(f, x - 2, y - 2, 3, 1, G_GLUT);
        }
    }
}

/* --- Wo was steht --- */

/* Abstand eines Kartenpunkts zum nächsten Gleis in 1/16 Punkt, höchstens 255 */
static uint8_t gleis_abstand(const eb_karte *k, int x, int y)
{
    const int fx = x / F, fy = y / F;
    uint8_t bester = 255;
    int i, j, n;

    for (j = fy - 1; j <= fy + 1; j++) {
        for (i = fx - 1; i <= fx + 1; i++) {
            const eb_linie *linien[EB_MAX_GLEISLINIEN];
            const int px = x - i * F + EB_LINIE_RAND, py = y - j * F + EB_LINIE_RAND;
            uint8_t gleise;

            if (i < 0 || j < 0 || i >= EB_KARTE_BREITE || j >= EB_KARTE_HOEHE || px < 0 || py < 0
                || px >= EB_LINIE_SEITE || py >= EB_LINIE_SEITE) {
                continue;
            }
            gleise = k->gleise[eb_karte_feld((uint8_t)i, (uint8_t)j)];
            for (n = gleise != 0 ? eb_grafik_gleise(gleise, linien) : 0; n > 0; n--) {
                const uint8_t d = linien[n - 1]->abstand[py][px];

                bester = d < bester ? d : bester;
            }
        }
    }
    return bester;
}

/* Ein Rechteck auf der Karte ohne Gleis, Bahnhof und Wasser. x, y: Mitte */
static int frei(const eb_karte *k, int x, int y, int halb_x, int halb_y)
{
    int i, j;

    if (x - halb_x < 0 || y - halb_y < 0 || x + halb_x >= EB_KARTE_BREITE * F
        || y + halb_y >= EB_KARTE_HOEHE * F) {
        return 0;
    }
    for (j = -1; j <= 1; j++) {
        for (i = -1; i <= 1; i++) {
            const int px = x + i * halb_x, py = y + j * halb_y;

            if (gleis_abstand(k, px, py) < 80 || eb_landschaft_fluss(k, px, py) < 104) {
                return 0;
            }
        }
    }
    for (j = (y - halb_y - 8) / F; j <= (y + halb_y + 8) / F; j++) {
        for (i = (x - halb_x - 8) / F; i <= (x + halb_x + 8) / F; i++) {
            if (i >= 0 && j >= 0 && i < EB_KARTE_BREITE && j < EB_KARTE_HOEHE
                && eb_karte_bahnhof(k, eb_karte_feld((uint8_t)i, (uint8_t)j))) {
                return 0;
            }
        }
    }
    return 1;
}

int eb_bauten_haeuser(int32_t einwohner)
{
    const int32_t e = einwohner / 16; /* damit die Wurzel in 32 Bit bleibt */

    return 2 + eb_grafik_wurzel(e < 0 ? 0 : e > 100000 ? 100000 : e) / 2;
}

#define MAX_HAEUSER 110
#define REIHEN 6 /* Bauplätze in jede Richtung um die Mitte */
#define PLATZ 11 /* Punkte von Haus zu Haus */
#define PLAETZE ((2 * REIHEN + 1) * (2 * REIHEN + 1))
#define KIRCHE 1000
#define BETRIEB 2000

typedef struct {
    int16_t x, y; /* Mitte auf der Karte in Punkten der nahen Stufe */
    uint16_t was; /* Hausnummer, KIRCHE oder BETRIEB + Art */
    uint8_t gross;
} bau;

/* Bauplätze, von der Mitte nach außen */
static int8_t platz_x[PLAETZE], platz_y[PLAETZE];
static uint8_t plaetze_fertig;

static int entfernung(int x, int y)
{
    return x * x * 4 + y * y * 5 + eb_grafik_wurf(x + 20, y + 20, 5) % 9;
}

static void plaetze_ordnen(void)
{
    int n = 0, x, y, j;

    for (y = -REIHEN; y <= REIHEN; y++) {
        for (x = -REIHEN; x <= REIHEN; x++) {
            for (j = n++; j > 0 && entfernung(platz_x[j - 1], platz_y[j - 1]) > entfernung(x, y); j--) {
                platz_x[j] = platz_x[j - 1];
                platz_y[j] = platz_y[j - 1];
            }
            platz_x[j] = (int8_t)x;
            platz_y[j] = (int8_t)y;
        }
    }
    plaetze_fertig = 1;
}

static int stadt_planen(const eb_karte *k, const eb_stadt *stadt, uint8_t nummer, bau *liste)
{
    static const int8_t ring_x[12] = {30, 26, 15, 0, -15, -26, -30, -26, -15, 0, 15, 26};
    static const int8_t ring_y[12] = {0, 15, 26, 30, 26, 15, 0, -15, -26, -30, -26, -15};
    const int mx = stadt->ort.x * F + F / 2, my = stadt->ort.y * F + F / 2;
    const int soll = eb_bauten_haeuser(stadt->einwohner);
    int anzahl = 0, betriebe, haeuser = 0;
    int i, j, n;

    /* Zuerst die Betriebe: Sie bleiben, wo sie sind, wenn die Stadt wächst */
    for (i = 0; i < EB_MAX_BETRIEBSARTEN; i++) {
        if (((stadt->betriebe >> i) & 1) == 0) {
            continue;
        }
        for (n = 0; n < 24; n++) {
            const int r = (eb_grafik_wurf(nummer, 3, 3) + anzahl * 5 + n * 5) % 12;
            const int weit = n < 12 ? 2 : 3;
            const int x = mx + ring_x[r] * weit / 2, y = my + ring_y[r] * weit / 2;
            int passt = frei(k, x, y, 12, 11);

            for (j = 0; j < anzahl; j++) {
                const int dx = liste[j].x - x, dy = liste[j].y - y;

                passt = passt && (dx > 25 || dx < -25 || dy > 22 || dy < -22);
            }
            if (passt) {
                liste[anzahl].x = (int16_t)x;
                liste[anzahl].y = (int16_t)y;
                liste[anzahl].gross = 0;
                liste[anzahl++].was = (uint16_t)(BETRIEB + i);
                break;
            }
        }
    }
    betriebe = anzahl;
    for (i = 0; i < PLAETZE && haeuser < soll && haeuser < MAX_HAEUSER; i++) {
        const int a = platz_x[i], b = platz_y[i];
        const int ist_kirche = i == 1;
        const int x = mx + a * PLATZ + (b & 1) * 5 + eb_grafik_wurf(nummer, a, b) % 3 - 1;
        const int y = my + b * PLATZ + eb_grafik_wurf(nummer, a, b + 50) % 3 - 1;
        int passt = frei(k, x, y, ist_kirche ? 7 : 5, ist_kirche ? 7 : 5);

        for (j = 0; j < betriebe; j++) {
            const int dx = liste[j].x - x, dy = liste[j].y - y;

            passt = passt && (dx > 17 || dx < -17 || dy > 16 || dy < -16);
        }
        if (!passt) {
            continue;
        }
        liste[anzahl].x = (int16_t)x;
        liste[anzahl].y = (int16_t)y;
        liste[anzahl].was = (uint16_t)(ist_kirche ? KIRCHE : eb_grafik_wurf(nummer, a, b + 90));
        /* Große Städte wachsen innen in die Höhe */
        liste[anzahl++].gross = (uint8_t)(haeuser < (soll - 18) / 2);
        haeuser++;
    }
    /* Von hinten nach vorn */
    for (i = 1; i < anzahl; i++) {
        const bau h = liste[i];

        for (j = i; j > 0 && liste[j - 1].y > h.y; j--) {
            liste[j] = liste[j - 1];
        }
        liste[j] = h;
    }
    return anzahl;
}

void eb_bauten_staedte(const eb_blick *b, const eb_welt *welt)
{
    static bau liste[MAX_HAEUSER + EB_MAX_BETRIEBSARTEN];
    const eb_flaeche *f = &b->flaeche;
    const int teiler = 1 << (4 - b->stufe);
    uint8_t s;
    int i;

    if (!plaetze_fertig) {
        plaetze_ordnen();
    }
    for (s = 0; s < welt->anzahl_staedte; s++) {
        const eb_stadt *stadt = &welt->staedte[s];
        const int sx = (stadt->ort.x << b->stufe) - b->links, sy = (stadt->ort.y << b->stufe) - b->oben;
        const int weit = 5 << b->stufe;
        int anzahl;

        if (sx < -weit || sx > f->breite + weit || sy < f->oben - weit || sy > f->unten + weit) {
            continue;
        }
        anzahl = stadt_planen(&welt->karte, stadt, s, liste);
        /* Zuerst wird gerodet, sonst stehen die Häuser auf den Bäumen */
        for (i = 0; i < anzahl && teiler < 4; i++) {
            const int gross = liste[i].was >= BETRIEB;
            const uint8_t art = eb_karte_art(
                &welt->karte, eb_karte_feld((uint8_t)(liste[i].x / F), (uint8_t)(liste[i].y / F)));

            scheibe(f, liste[i].x / teiler - b->links, liste[i].y / teiler - b->oben,
                    (gross ? 14 : 9) / teiler,
                    art == EB_HUEGEL || art == EB_BERG ? G_HANG2 : G_WIESE);
        }
        for (i = 0; i < anzahl; i++) {
            const bau *h = &liste[i];
            const int x = h->x / teiler - b->links, y = h->y / teiler - b->oben;

            if (teiler == 1) {
                if (h->was >= BETRIEB) {
                    eb_bauten_betrieb(f, h->was - BETRIEB, x, y + 9);
                } else if (h->was == KIRCHE) {
                    eb_bauten_kirche(f, x - 7, y - 4);
                } else if (h->gross) {
                    eb_bauten_stadthaus(f, x - 5, y - 4, h->was);
                } else {
                    eb_bauten_haus(f, x - 4, y - 5, h->was);
                }
            } else if (teiler == 2) {
                if (h->was >= BETRIEB) {
                    betrieb_mittel(f, h->was - BETRIEB, x, y + 4);
                } else if (h->was == KIRCHE) {
                    haus_mittel(f, x, y - 1, 1, 0);
                    kasten(f, x - 2, y - 2, 2, 5, G_PUTZ);
                    kasten(f, x - 2, y - 4, 1, 2, G_SCHIEFER);
                    kasten(f, x - 1, y - 4, 1, 2, G_SCHIEFER2);
                } else {
                    haus_mittel(f, x - 2, y - 2, h->was, h->gross);
                }
            } else {
                const uint8_t dach = h->was >= BETRIEB ? G_DUNKEL
                                     : h->gross || h->was % 3 == 1 ? G_SCHIEFER : G_ROT;

                kasten(f, x, y - 1, 2, 1, dach);
                kasten(f, x, y, 2, 1, h->was >= BETRIEB ? G_ZIEGEL : G_PUTZ);
            }
        }
    }
}

/* --- Gleise --- */

typedef struct {
    int links, oben, rechts, unten;
} ausschnitt;

static ausschnitt sichtbar(const eb_blick *b)
{
    ausschnitt a;

    a.links = (b->links >> b->stufe) - 1;
    a.oben = ((b->oben + b->flaeche.oben) >> b->stufe) - 1;
    a.rechts = ((b->links + b->flaeche.breite) >> b->stufe) + 1;
    a.unten = ((b->oben + b->flaeche.unten) >> b->stufe) + 1;
    a.links = a.links < 0 ? 0 : a.links;
    a.oben = a.oben < 0 ? 0 : a.oben;
    a.rechts = a.rechts >= EB_KARTE_BREITE ? EB_KARTE_BREITE - 1 : a.rechts;
    a.unten = a.unten >= EB_KARTE_HOEHE ? EB_KARTE_HOEHE - 1 : a.unten;
    return a;
}

/* Farbe eines Punkts mit diesem Abstand zur Gleismitte, 255 = nichts */
static uint8_t gleisfarbe(int ebene, int d, int schwelle, int breit, int halt, uint8_t schiene,
                          uint8_t wurf)
{
    if (ebene == 0) { /* Bettung und Bahnsteige */
        if (halt && d >= 64 && d < 112) {
            return d < 76 ? G_DUNKEL : d < 100 ? G_PUTZ : G_PUTZ2;
        }
        return d < (breit ? 100 : 60) || (d < (breit ? 108 : 68) && wurf < 128)
                   ? (wurf < 76 ? G_SCHOTTER2 : G_SCHOTTER)
                   : 255;
    }
    if (ebene == 1) {
        return schwelle && d < (breit ? 84 : 52) ? G_SCHWELLE : 255;
    }
    if (breit) { /* zwei Gleise nebeneinander */
        return (d >= 8 && d < 24) || (d >= 56 && d < 72) ? schiene : 255;
    }
    return d >= 24 && d < 40 ? schiene : 255;
}

static void gleisfeld(const eb_blick *b, const eb_karte *k, int fx, int fy, uint8_t gleise,
                      uint8_t schiene, int ebene)
{
    const eb_flaeche *f = &b->flaeche;
    const eb_linie *linien[EB_MAX_GLEISLINIEN];
    const uint16_t feld = eb_karte_feld((uint8_t)fx, (uint8_t)fy);
    /* Ein Signal ohne Weiche stammt aus einem alten Spielstand, das zweite Gleis
       ist dort nur gemalt */
    const int breit = eb_karte_ausweichstelle(k, feld) && !eb_karte_bahnhof(k, feld)
                      && !eb_netz_ist_knoten(k->gleise[feld], 0);
    const int halt = eb_karte_bahnhof(k, feld);
    const int schritt = b->stufe == 4 ? 1 : 2;
    const int links = (fx << b->stufe) - b->links - EB_LINIE_RAND / schritt;
    const int oben = (fy << b->stufe) - b->oben - EB_LINIE_RAND / schritt;
    int n, x, y;

    for (n = eb_grafik_gleise(gleise, linien); n > 0; n--) {
        const eb_linie *l = linien[n - 1];

        for (y = 0; y < EB_LINIE_SEITE / schritt; y++) {
            for (x = 0; x < EB_LINIE_SEITE / schritt; x++) {
                const int d = l->abstand[y * schritt][x * schritt];
                const int px = links + x, py = oben + y;
                uint8_t farbe;

                if (d >= 112 || px < 0 || px >= f->breite || py < f->oben || py >= f->unten) {
                    continue;
                }
                if (schritt == 1) {
                    farbe = gleisfarbe(ebene, d, l->schwelle[y][x], breit, halt, schiene,
                                       eb_grafik_wurf(x & 15, y & 15, 13));
                } else {
                    farbe = ebene == 0 ? (d < (halt || breit ? 80 : 44) ? G_SCHOTTER : 255)
                            : ebene == 2 && d < 17 ? schiene : 255;
                }
                if (farbe == 255) {
                    continue;
                }
                if (ebene == 0) { /* über Wasser eine Brücke */
                    const uint8_t vorher = f->punkte[py * f->breite + px];

                    if (vorher >= G_UFER && vorher <= G_WASSER3) {
                        farbe = d < 40 ? G_PUTZ2 : G_ZIEGEL2;
                    }
                }
                f->punkte[py * f->breite + px] = farbe;
            }
        }
    }
}

void eb_bauten_gleise(const eb_blick *b, const eb_welt *welt, uint8_t ich)
{
    const ausschnitt a = sichtbar(b);
    int ebene, x, y;
    uint8_t firma;

    for (ebene = 0; ebene < 3; ebene++) {
        for (y = a.oben; y <= a.unten; y++) {
            for (x = a.links; x <= a.rechts; x++) {
                const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);

                if (welt->karte.gleise[feld] == 0) {
                    continue;
                }
                for (firma = 0; firma < EB_MAX_FIRMEN; firma++) {
                    const uint8_t gleise = eb_kreuzung_gleise(welt, feld, firma);

                    if (gleise != 0) {
                        gleisfeld(b, &welt->karte, x, y, gleise,
                                  firma == ich ? G_DUNKEL : EB_FARBE_FIRMA(firma), ebene);
                    }
                }
            }
        }
    }
}

/* --- Bahnhöfe und Signale --- */

/* Die Seite, auf der am wenigsten Gleise liegen */
static int bahnhofsseite(uint8_t gleise)
{
    static const uint8_t seiten[4] = {0, 4, 6, 2}; /* Norden, Süden, Westen, Osten */
    int bester = 99, wahl = 0, i;

    for (i = 0; i < 4; i++) {
        const int r = seiten[i];
        const int last = 4 * ((gleise >> r) & 1) + ((gleise >> ((r + 1) & 7)) & 1)
                         + ((gleise >> ((r + 7) & 7)) & 1);

        if (last < bester) {
            bester = last;
            wahl = r;
        }
    }
    return wahl;
}

static void bahnhof(const eb_blick *b, int x, int y, uint8_t gleise, uint8_t farbe)
{
    const eb_flaeche *f = &b->flaeche;
    const int seite = bahnhofsseite(gleise);
    int i;

    if (b->stufe != 4) {
        x += seite == 2 ? 6 : seite == 6 ? -6 : 0;
        y += seite == 4 ? 7 : seite == 0 ? -5 : 0;
        kasten(f, x - 4, y - 4, 9, 8, G_SCHWARZ);
        kasten(f, x - 3, y - 3, 7, 3, farbe);
        kasten(f, x - 3, y, 7, 3, G_WEISS);
        eb_g_punkt(f, x - 1, y + 1, G_DUNKEL);
        eb_g_punkt(f, x + 1, y + 1, G_DUNKEL);
        return;
    }
    x += seite == 2 ? 15 : seite == 6 ? -15 : 0;
    y += seite == 4 ? 19 : seite == 0 ? -7 : 5; /* y ist die Unterkante */
    kasten(f, x - 6, y, 16, 1, G_SCHATTEN);
    kasten(f, x - 7, y - 7, 15, 7, G_PUTZ);
    kasten(f, x + 7, y - 7, 1, 7, G_PUTZ2);
    for (i = -5; i <= 5; i += 5) {
        kasten(f, x + i, y - 5, 2, 3, G_DUNKEL);
    }
    kasten(f, x, y - 4, 2, 4, G_HOLZ2);
    kasten(f, x - 8, y - 12, 17, 5, G_SCHWARZ); /* Dach in der Firmenfarbe */
    kasten(f, x - 7, y - 11, 15, 3, farbe);
    kasten(f, x - 7, y - 11, 15, 1, G_WEISS);
    kasten(f, x - 2, y - 15, 5, 5, G_SCHWARZ); /* Uhr */
    kasten(f, x - 1, y - 14, 3, 3, G_WEISS);
    eb_g_punkt(f, x, y - 13, G_SCHWARZ);
}

void eb_bauten_bahnhoefe(const eb_blick *b, const eb_welt *welt)
{
    const ausschnitt a = sichtbar(b);
    int x, y;

    for (y = a.oben; y <= a.unten; y++) {
        for (x = a.links; x <= a.rechts; x++) {
            const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);
            const int px = (x << b->stufe) + (1 << b->stufe) / 2 - b->links;
            const int py = (y << b->stufe) + (1 << b->stufe) / 2 - b->oben;
            const uint8_t firma = eb_karte_besitzer(&welt->karte, feld);

            if (eb_karte_bahnhof(&welt->karte, feld)) {
                bahnhof(b, px, py, welt->karte.gleise[feld],
                        firma > 0 ? EB_FARBE_FIRMA(firma - 1) : EB_FARBE_GRAU);
            } else if (eb_karte_ausweichstelle(&welt->karte, feld)) {
                const eb_flaeche *f = &b->flaeche;

                if (b->stufe == 4) { /* Signal */
                    kasten(f, px + 7, py - 14, 1, 9, G_SCHWARZ);
                    kasten(f, px + 8, py - 14, 5, 3, G_SCHWARZ);
                    kasten(f, px + 8, py - 13, 4, 1, G_WEISS);
                } else {
                    kasten(f, px - 2, py - 2, 4, 4, G_DUNKEL);
                    kasten(f, px - 1, py - 1, 2, 2, G_WEISS);
                }
            }
        }
    }
}

/* --- Züge --- */

/* Ladung wie in daten/spiel/waren.txt: Post, Passagiere, Kohle, Eisenerz, Stahl,
   Wolle, Textilien, Getreide, Lebensmittel, Maschinen */
static const uint8_t ladung[10] = {G_MESSING, G_PUTZ, G_KOHLE, G_ERZ, G_STAHL,
                                   G_WEISS, G_WASSER2, G_KORN, G_LAUB3, G_SCHIEFER};

static uint8_t lokfarbe(int t, int q, uint8_t firma)
{
    if (t < -16) {
        return firma; /* Führerstand */
    }
    if (t < -8) {
        return G_SCHWARZ;
    }
    if (q >= -12 && q < 12 && ((t >= 8 && t < 24) || (t >= 48 && t < 64))) {
        return t < 30 ? G_MESSING : G_STAHL; /* Dom und Schornstein */
    }
    return q < -8 ? G_SCHIEFER : G_KOHLE;
}

static uint8_t wagenfarbe(int t, int q, uint8_t ware)
{
    if (ware == EB_LEER) {
        return q >= 24 || q < -24 ? G_HOLZ : G_HOLZ2;
    }
    if (ware == 1) { /* Personenwagen: helles Dach, Fenster an der Seite */
        return q >= 16 ? ((t + 64) / 16 % 2 != 0 ? G_DUNKEL : G_ROT2) : q < -16 ? G_WEISS : G_PUTZ;
    }
    if (ware < 10) {
        return q >= 24 ? G_HOLZ2 : (ware == 2 || ware == 3) && eb_grafik_wurf(t / 16 + 8, q / 16 + 8, ware) < 60
                                       ? G_SCHIEFER2
                                       : ladung[ware];
    }
    return G_HOLZ;
}

void eb_bauten_fahrzeug(const eb_blick *b, int x, int y, int dx, int dy, uint8_t ware,
                        uint8_t firmenfarbe)
{
    /* Maße in 1/16 Punkt der nahen Stufe */
    const int halb = ware == EB_LOK ? 88 : 66;
    const int teiler = 1 << (4 - b->stufe);
    const int lang = eb_grafik_wurzel(dx * dx + dy * dy);
    const int mx = x / teiler - b->links * 16, my = y / teiler - b->oben * 16; /* 1/16 Punkt */
    int px, py;

    if (lang == 0) {
        return;
    }
    for (py = my / 16 - 8; py <= my / 16 + 8; py++) {
        for (px = mx / 16 - 8; px <= mx / 16 + 8; px++) {
            const int ax = (px * 16 + 8 - mx) * teiler, ay = (py * 16 + 8 - my) * teiler;
            const int t = (ax * dx + ay * dy) / lang;
            int q = (ay * dx - ax * dy) / lang;
            const int rand = teiler == 1 ? 16 : 24;

            /* q > 0 ist immer die Seite, die der Betrachter sieht */
            q = dx < 0 || (dx == 0 && dy > 0) ? -q : q;
            if (t < -halb || t >= halb || q < -56 || q >= 56) {
                continue;
            }
            if (t < -halb + rand || t >= halb - rand || q < -56 + rand || q >= 56 - rand) {
                eb_g_punkt(&b->flaeche, px, py, G_SCHWARZ);
            } else if (teiler == 1) {
                eb_g_punkt(&b->flaeche, px, py,
                           ware == EB_LOK ? lokfarbe(t, q, firmenfarbe) : wagenfarbe(t, q, ware));
            } else {
                eb_g_punkt(&b->flaeche, px, py,
                           ware == EB_LOK ? (t < 16 ? firmenfarbe : G_KOHLE)
                           : ware == EB_LEER ? G_HOLZ : ware < 10 ? ladung[ware] : G_HOLZ);
            }
        }
    }
}

void eb_bauten_rauch(const eb_blick *b, int x, int y, int alter)
{
    const int teiler = 1 << (4 - b->stufe);
    const int px = x / (16 * teiler) - b->links;
    const int py = y / (16 * teiler) - b->oben - (4 + alter / 16) / teiler;
    const int r = (1 + alter / 80) / teiler;

    scheibe(&b->flaeche, px + 1, py + 1, r, G_RAUCH2);
    scheibe(&b->flaeche, px, py, r, G_RAUCH);
    if (r > 1) {
        scheibe(&b->flaeche, px - 1, py - 1, r - 2, G_WEISS);
    }
}
