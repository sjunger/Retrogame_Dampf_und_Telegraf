#include "eb_landschaft.h"

#define F 16 /* Punkte je Feld */

/* Muster: Ziffern sind Farben ab der hellsten Stelle in der Palette des Baums */
static const char *const busch[] = {".233.", "23321", "22211", ".110.", 0};
static const char *const baum[] = {"..233..", ".23332.", "2333221", "2322211", "1222110", ".11100.",
                                   "...h...", 0};
static const char *const tanne[] = {"...3...", "..32...", "..321..", ".3221..", ".32211.", ".22110.",
                                    "3222110", "2211100", "...h...", 0};

/* Außerhalb der Karte geht es so weiter wie am Rand */
static uint8_t art(const eb_karte *k, int x, int y)
{
    uint8_t a;

    x = x < 0 ? 0 : x >= EB_KARTE_BREITE ? EB_KARTE_BREITE - 1 : x;
    y = y < 0 ? 0 : y >= EB_KARTE_HOEHE ? EB_KARTE_HOEHE - 1 : y;
    a = (uint8_t)(k->gelaende[(uint16_t)(y * EB_KARTE_BREITE + x)] & 7);
    return a == EB_STADT ? EB_EBENE : a;
}

/* --- Flüsse --- */

static uint8_t verbindungen(const eb_karte *k, int x, int y)
{
    static const int8_t dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    uint8_t bits = 0;
    int i;

    for (i = 0; i < 8; i++) {
        /* Schräg nur, wo es nicht auch gerade um die Ecke geht */
        if (art(k, x + dx[i], y + dy[i]) == EB_FLUSS
            && ((i & 1) == 0 || (art(k, x + dx[i], y) != EB_FLUSS && art(k, x, y + dy[i]) != EB_FLUSS))) {
            bits = (uint8_t)(bits | 1 << i);
        }
    }
    return bits;
}

uint8_t eb_landschaft_fluss(const eb_karte *k, int x, int y)
{
    const int fx = x >= 0 ? x / F : -1, fy = y >= 0 ? y / F : -1;
    uint8_t bester = 255;
    int i, j, n;

    for (j = fy - 1; j <= fy + 1; j++) {
        for (i = fx - 1; i <= fx + 1; i++) {
            const int px = x - i * F + EB_LINIE_RAND, py = y - j * F + EB_LINIE_RAND;
            const eb_linie *linien[8];

            if (px < 0 || py < 0 || px >= EB_LINIE_SEITE || py >= EB_LINIE_SEITE
                || art(k, i, j) != EB_FLUSS) {
                continue;
            }
            /* Vier Flussfelder im Quadrat sind eine breite Stelle, kein Kringel */
            if (px >= 16 && py >= 16 && art(k, i + 1, j) == EB_FLUSS && art(k, i, j + 1) == EB_FLUSS
                && art(k, i + 1, j + 1) == EB_FLUSS) {
                return 0;
            }
            n = eb_grafik_linien(verbindungen(k, i, j), linien);
            for (; n > 0; n--) {
                const uint8_t d = linien[n - 1]->abstand[py][px];

                bester = d < bester ? d : bester;
            }
        }
    }
    return bester;
}

/* --- Übergänge --- */

/* Wie sehr gehört dieser Punkt zu den Geländearten in bits? 0 bis 256. Zwischen
   den Feldmitten weich, dazu eine feste Unruhe, damit der Rand natürlich wirkt */
static int anteil(const uint8_t nachbarn[3][3], int px, int py, int bits)
{
    static const int8_t welle[F] = {0, 24, 45, 59, 64, 59, 45, 24, 0, -24, -45, -59, -64, -59, -45, -24};
    const int i = px < F / 2 ? 0 : 1, j = py < F / 2 ? 0 : 1;
    const int u = i == 0 ? 2 * px + 17 : 2 * px - 15; /* 0 bis 32 */
    const int v = j == 0 ? 2 * py + 17 : 2 * py - 15;
    int s = 0;

    s += ((bits >> nachbarn[j][i]) & 1) * (32 - u) * (32 - v);
    s += ((bits >> nachbarn[j][i + 1]) & 1) * u * (32 - v);
    s += ((bits >> nachbarn[j + 1][i]) & 1) * (32 - u) * v;
    s += ((bits >> nachbarn[j + 1][i + 1]) & 1) * u * v;
    s /= 4;
    if (s > 50 && s < 206) {
        s += welle[(px + 2) % F] * welle[(py + 4) % F] / 132;
    }
    return s;
}

/* --- Was darauf steht --- */

enum { D_BAUM, D_TANNE, D_BUSCH, D_HUEGEL, D_BERG };

typedef struct {
    int16_t x, y; /* Fuß, gezählt ab der linken oberen Ecke des Felds */
    uint8_t was;
    uint8_t art; /* kleine Unterschiede */
} ding;

static void muster(const eb_flaeche *f, int x, int y, const char *const *zeilen, uint8_t farbe)
{
    for (; *zeilen != 0; zeilen++, y++) {
        int i;

        for (i = 0; (*zeilen)[i] != 0; i++) {
            const char c = (*zeilen)[i];

            if (c != '.') {
                eb_g_punkt(f, x + i, y, c == 'h' ? G_HOLZ2 : (uint8_t)(farbe + c - '0'));
            }
        }
    }
}

void eb_landschaft_baum(const eb_flaeche *f, int x, int y, uint8_t tannenbaum)
{
    int i;

    for (i = 0; i < 6; i++) {
        eb_g_punkt(f, x + i, y + 1, G_LAUB); /* Schatten */
    }
    muster(f, x - 3, y - (tannenbaum ? 8 : 6), tannenbaum ? tanne : baum, tannenbaum ? G_TANNE : G_LAUB);
}

/* Halbkugel im Licht von links oben, gerastert */
static void huegel(const eb_flaeche *f, int x, int y)
{
    static const uint8_t halb[8] = {4, 6, 7, 8, 8, 9, 9, 9};
    int i, j;

    for (j = 0; j < 8; j++) {
        for (i = -halb[j]; i <= halb[j]; i++) {
            /* Helligkeit in Zehnteln */
            const int licht = 19 - 29 * i / 10 + 13 * (8 - j) / 8 + ((i + j) % 2 != 0 ? 5 : 0);
            const int stufe = licht / 10;

            eb_g_punkt(f, x + i, y - 7 + j, (uint8_t)(G_HANG + (stufe < 0 ? 0 : stufe > 4 ? 4 : stufe)));
        }
    }
    for (i = -7; i < 11; i += 2) {
        eb_g_punkt(f, x + i, y + 1, G_HANG);
    }
}

static void berg(const eb_flaeche *f, int x, int y, int halb)
{
    static const int8_t grat[14] = {0, 1, 2, 1, -1, -2, -1, 0, 1, 1, 0, -1, -2, -1};
    int i, j;

    for (j = 0; j < 14; j++) {
        const int w = halb * (j + 1) / 14;

        for (i = -w; i <= w; i++) {
            int s;

            if (i < grat[j]) {
                s = j < 4 ? 4 : (i * 3 + j * 2) % 7 != 0 ? 3 : 2;
            } else {
                s = i > w - 2 ? 0 : (i * 2 - j) % 5 != 0 ? 1 : 2;
            }
            eb_g_punkt(f, x + i, y - 13 + j, (uint8_t)(G_FELS + s));
        }
    }
}

/* Alles, was von einem Feld aus wächst. x, y: Lage zum gezeichneten Feld */
static int dinge_sammeln(const eb_karte *k, int fx, int fy, int x, int y, ding *liste, int anzahl)
{
    const int a = (fx + x) & 7, b = (fy + y) & 7;
    int i;

    switch (art(k, fx + x, fy + y)) {
    case EB_WALD:
        for (i = 0; i < 5; i++) {
            const int px = (i * 7 + eb_grafik_wurf(a, b, i) % 5) % F;
            const int py = 1 + eb_grafik_wurf(a, b, i + 20) % 15;

            /* Die Kronen sollen nicht im Wasser stehen */
            if (eb_landschaft_fluss(k, (fx + x) * F + px, (fy + y) * F + py) < 112) {
                continue;
            }
            liste[anzahl].x = (int16_t)(x * F + px);
            liste[anzahl].y = (int16_t)(y * F + py);
            liste[anzahl++].was = eb_grafik_wurf(a, b, i + 40) < 100 ? D_TANNE : D_BAUM;
        }
        break;
    case EB_HUEGEL:
        liste[anzahl].x = (int16_t)(x * F + 6 + eb_grafik_wurf(a, b, 1) % 5);
        liste[anzahl].y = (int16_t)(y * F + 11 + eb_grafik_wurf(a, b, 2) % 3);
        liste[anzahl++].was = D_HUEGEL;
        if (eb_grafik_wurf(a, b, 3) < 70
            && eb_landschaft_fluss(k, (fx + x) * F + 2, (fy + y) * F + 15) >= 112) {
            liste[anzahl].x = (int16_t)(x * F + 2);
            liste[anzahl].y = (int16_t)(y * F + 15);
            liste[anzahl++].was = D_BUSCH;
        }
        break;
    case EB_BERG:
        liste[anzahl].x = (int16_t)(x * F + 6 + eb_grafik_wurf(a, b, 1) % 5);
        liste[anzahl].y = (int16_t)(y * F + 15);
        liste[anzahl].art = (uint8_t)(eb_grafik_wurf(a, b, 2) % 3);
        liste[anzahl++].was = D_BERG;
        break;
    default:
        break;
    }
    return anzahl;
}

static void ding_zeichnen(const eb_flaeche *f, const ding *d)
{
    int i;

    if (d->was == D_HUEGEL) {
        huegel(f, d->x, d->y);
    } else if (d->was == D_BERG) {
        berg(f, d->x, d->y, 8 + d->art);
    } else if (d->was != D_BUSCH) {
        eb_landschaft_baum(f, d->x, d->y, d->was == D_TANNE);
    } else {
        for (i = 0; i < 6; i++) {
            eb_g_punkt(f, d->x + i, d->y + 1, G_LAUB); /* Schatten */
        }
        muster(f, d->x - 3, d->y - 3, busch, G_LAUB);
    }
}

static void ordnen(ding *dinge, int anzahl)
{
    int i, j;

    /* Von hinten nach vorn. Gleich weit vorn: von links nach rechts, damit
       benachbarte Felder dieselbe Reihenfolge haben */
    for (i = 1; i < anzahl; i++) {
        const ding d = dinge[i];

        for (j = i; j > 0 && (dinge[j - 1].y > d.y || (dinge[j - 1].y == d.y && dinge[j - 1].x > d.x)); j--) {
            dinge[j] = dinge[j - 1];
        }
        dinge[j] = d;
    }
}

void eb_landschaft_bewuchs(const eb_flaeche *f, const eb_karte *k, int x, int y, int links, int oben)
{
    ding dinge[5];
    const int anzahl = dinge_sammeln(k, x, y, 0, 0, dinge, 0);
    int i;

    ordnen(dinge, anzahl);
    for (i = 0; i < anzahl; i++) {
        dinge[i].x = (int16_t)(dinge[i].x + links);
        dinge[i].y = (int16_t)(dinge[i].y + oben);
        ding_zeichnen(f, &dinge[i]);
    }
}

uint8_t eb_landschaft_uebergang(const uint8_t nachbarn[3][3], int x, int y, int bits)
{
    const int s = anteil(nachbarn, x, y, bits);

    return (uint8_t)(s > 128 || (s > 107 && (x + y) % 2 != 0));
}

static void grund(const uint8_t nachbarn[3][3], int fx, int fy, uint8_t *punkte)
{
    int x, y;

    for (y = 0; y < F; y++) {
        for (x = 0; x < F; x++) {
            const uint8_t z = eb_grafik_wurf((fx & 3) * F + x, (fy & 3) * F + y, 7);
            const int wald = anteil(nachbarn, x, y, 1 << EB_WALD);
            const int hang = anteil(nachbarn, x, y, 1 << EB_HUEGEL | 1 << EB_BERG);
            uint8_t farbe = z < 18 ? G_WIESE2 : z > 243 ? G_WIESE3 : G_WIESE;

            if (wald > 128 || (wald > 107 && (x + y) % 2 != 0)) {
                farbe = G_BODEN;
            } else if (hang > 128) {
                farbe = z < 128 ? G_HANG2 : G_HANG1;
            } else if (hang > 107 && (x + y) % 2 != 0) {
                farbe = G_HANG2;
            }
            punkte[y * F + x] = farbe;
        }
    }
    if (nachbarn[1][1] == EB_EBENE) {
        for (x = 0; x < 2; x++) { /* zwei Grasbüschel */
            uint8_t *g = &punkte[(1 + eb_grafik_wurf(fx & 3, fy & 3, x + 60) % 13) * F + 1
                                 + eb_grafik_wurf(fx & 3, fy & 3, x + 70) % 13];

            g[0] = g[2] = g[F + 1] = G_WIESE2;
        }
    }
}

static void wasser(const eb_karte *k, int fx, int fy, uint8_t *punkte)
{
    int x, y;

    for (y = 0; y < F; y++) {
        for (x = 0; x < F; x++) {
            const int d = eb_landschaft_fluss(k, fx * F + x, fy * F + y);

            if (d < 83) {
                uint8_t farbe = d < 42 ? G_WASSER2 : d < 69 ? G_WASSER : G_TIEF;

                /* Kurze helle Wellen */
                if (d < 58 && eb_grafik_wurf((fx * F + x) / 3 % 32, (fy * F + y) % 32, 9) < 22) {
                    farbe = G_WASSER3;
                }
                punkte[y * F + x] = farbe;
            } else if (d < 102) {
                punkte[y * F + x] = eb_grafik_wurf(x, y, 11) < 205 ? G_UFER : G_WIESE2;
            }
        }
    }
}

static void nah(const eb_karte *k, int fx, int fy, uint8_t *punkte)
{
    const eb_flaeche f = {punkte, F, 0, F};
    uint8_t nachbarn[3][3];
    ding dinge[9 * 5];
    int anzahl = 0, fluss = 0;
    int i, x, y;

    for (y = -2; y <= 2; y++) {
        for (x = -2; x <= 2; x++) {
            const uint8_t a = art(k, fx + x, fy + y);

            fluss = fluss || a == EB_FLUSS;
            if (x >= -1 && x <= 1 && y >= -1 && y <= 1) {
                nachbarn[y + 1][x + 1] = a;
            }
        }
    }
    grund(nachbarn, fx, fy, punkte);
    for (y = -1; y <= 1; y++) {
        for (x = -1; x <= 1; x++) {
            anzahl = dinge_sammeln(k, fx, fy, x, y, dinge, anzahl);
        }
    }
    ordnen(dinge, anzahl);
    for (i = 0; i < anzahl; i++) {
        ding_zeichnen(&f, &dinge[i]);
    }
    if (fluss) {
        wasser(k, fx, fy, punkte);
    }
}

void eb_landschaft_feld(const eb_karte *k, uint8_t x, uint8_t y, int seite, uint8_t *punkte)
{
    const int block = F / seite;
    uint8_t gross[F * F];
    int mitte[3] = {0, 0, 0};
    int px, py, i;

    if (block == 1) {
        nah(k, x, y, punkte);
        return;
    }
    /* Kleinere Stufen: je Block die Mischfarbe, dazu etwas von der des ganzen
       Felds. Sonst flimmern Wälder und Berge. */
    nah(k, x, y, gross);
    for (i = 0; i < F * F; i++) {
        for (px = 0; px < 3; px++) {
            mitte[px] += eb_grafik_farbe(gross[i])[px];
        }
    }
    for (py = 0; py < seite; py++) {
        for (px = 0; px < seite; px++) {
            int summe[3] = {0, 0, 0};
            int n;

            for (i = 0; i < block * block; i++) {
                const uint8_t *c =
                    eb_grafik_farbe(gross[(py * block + i / block) * F + px * block + i % block]);

                summe[0] += c[0];
                summe[1] += c[1];
                summe[2] += c[2];
            }
            i = block * block;
            for (n = 0; n < 3; n++) {
                summe[n] = (summe[n] * (4 - block / 2) / 4 + mitte[n] * (block / 2) / 4 * i / (F * F));
            }
            punkte[py * seite + px] = eb_grafik_naechste(summe[0] / i, summe[1] / i, summe[2] / i,
                                                         G_WIESE, G_LANDSCHAFT_ENDE);
            if (art(k, x, y) != EB_BERG && punkte[py * seite + px] >= G_FELS
                && punkte[py * seite + px] <= G_FELS4) { /* sonst bekommen Ufer graue Ränder */
                punkte[py * seite + px] = eb_grafik_naechste(summe[0] / i, summe[1] / i,
                                                             summe[2] / i, G_WIESE, G_FELS);
            }
        }
    }
}
