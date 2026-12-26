/* Stil "Ruhig", siehe docs/stilprobe-alt.md. Fertige Kacheln für jedes Feld
   bräuchten 160 KB. Deshalb wird aus wenigen Stücken zusammengesetzt: Boden,
   Fluss und dann alles, was vom Feld selbst und seinen Nachbarn hereinragt. */
#include "gelaende.h"

#include <string.h>

#include "eb_kacheln.h"
#include "gelaende_teile.h"

static uint16_t fertig[EB_KACHELN_FERTIG][EB_ZELLE][EB_EBENEN] __attribute__((aligned(4)));
/* Nur Boden: Wiese mit und ohne Gras, Waldboden, Hang */
static uint16_t boden[4][EB_ZELLE][EB_EBENEN] __attribute__((aligned(4)));
#define B_GRAS 0
#define B_WIESE 1
#define B_WALD 2
#define B_HANG 3
static const uint8_t bodenfarbe[4] = {EB_AG_F_WIESE, EB_AG_F_WIESE, EB_AG_F_WALD, EB_AG_F_HANG};
/* Boden je Geländeart: Ebene, Wald, Hügel, Berg, Fluss, Stadt */
static const uint8_t boden_von[8] = {B_WIESE, B_WALD, B_HANG, B_HANG, B_WIESE, B_WIESE, B_WIESE, B_WIESE};
/* Vier gleiche Felder nebeneinander */
static const uint32_t gleich[8] = {0, 0x01010101UL, 0x02020202UL, 0x03030303UL,
                                   0x04040404UL, 0x05050505UL, 0x06060606UL, 0x07070707UL};

/* Vier Zeilen einer Zelle, ganz oder nur die Punkte der Maske */
static inline void vier_zeilen(uint16_t *ziel, const uint16_t *quelle)
{
    doppelwort *z = (doppelwort *)(void *)ziel;
    const doppelwort *q = (const doppelwort *)(const void *)quelle;
    uint8_t i;

#pragma GCC unroll 16
    for (i = 0; i < 2 * EB_EBENEN; i++) {
        *z++ = *q++;
    }
}

static void vier_zeilen_maske(uint16_t *ziel, const uint16_t *quelle, uint16_t maske)
{
    doppelwort *z = (doppelwort *)(void *)ziel;
    const doppelwort *q = (const doppelwort *)(const void *)quelle;
    const uint32_t m = ((uint32_t)maske << 16) | maske;
    uint8_t i;

#pragma GCC unroll 16
    for (i = 0; i < 2 * EB_EBENEN; i++, z++) {
        /* Punkte der Maske aus der Quelle, die anderen bleiben */
        *z ^= (*z ^ *q++) & m;
    }
}

static void fluss_nah(const eb_karte *karte, uint8_t x, uint8_t y,
                      uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    static const uint16_t welle[2] = {0x0F00, 0x01E0};
    uint8_t linien[EB_MAX_LINIEN];
    uint8_t breit;
    const uint8_t arme = flussarme(karte, x, y, &breit);
    const uint8_t anzahl = eb_zelle_linien(arme, 0, linien);
    uint8_t i, k;

    for (i = 0; i < anzahl; i++) {
        eb_zelle_maske(ziel, eb_ag_ufer[linien[i]], EB_AG_F_UFER);
    }
    for (i = 0; i < anzahl; i++) {
        eb_zelle_maske(ziel, eb_ag_wasser[linien[i]], EB_AG_F_WASSER);
    }
    for (i = 0; i < 4; i++) {
        if (((breit >> i) & 1) != 0) {
            const uint8_t von = (uint8_t)(i == 1 || i == 2 ? 8 : 0);

            for (k = von; k < von + 8; k++) {
                eb_zelle_faerben(ziel[k], i < 2 ? 0x00FF : 0xFF00, EB_AG_F_WASSER);
            }
        }
    }
    if (arme == 0x44) { /* kurze Wellen, nur wo der Fluss waagerecht fließt */
        eb_zelle_faerben(ziel[6], welle[0], EB_AG_F_WELLE);
        eb_zelle_faerben(ziel[10], welle[1], EB_AG_F_WELLE);
    }
}

/* Setzt ein Feld der nahen Stufe aus Stücken zusammen */
static void zusammensetzen(const eb_karte *karte, const uint8_t n[9], uint8_t x, uint8_t y,
                           uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    /* Nachbar daneben und darüber oder darunter, je Ecke NO, SO, SW, NW */
    static const uint8_t seite[4] = {5, 5, 3, 3};
    static const uint8_t hoch[4] = {1, 7, 7, 1};
    /* Was hereinragt: Nachbar, Teil des Stücks, und wo der Nachbar liegt. Die
       Reihenfolge ist auf der ganzen Karte dieselbe, sonst passt es nicht */
    static const uint8_t von_wem[6] = {3, 4, 5, 6, 7, 8};
    /* Teil des Stücks, dazu 6 für ungerade Spalten und 12 für ungerade Zeilen */
#define TEILE(w, m, u, v) {(w) + (u) + 2, (w) + (m), (w) + (u) + 1, (v) + (u) + 5, (v) + (m) + 3, (v) + (u) + 4}
    static const uint8_t teile[4][6] = {TEILE(0, 0, 6, 12), TEILE(0, 6, 0, 12),
                                        TEILE(12, 0, 6, 0), TEILE(12, 6, 0, 0)};
#undef TEILE
    static const uint16_t erstes[4] = {0, EB_AG_GEWAECHS, EB_AG_GEWAECHS + 24, EB_AG_GEWAECHS + 48};
    const uint8_t *teil = teile[((y & 1) << 1) | (x & 1)];
    const uint8_t mitte = n[MITTE];
    uint8_t b = boden_von[mitte];
    uint8_t i, k;

    if (b == B_WIESE && mitte == EB_EBENE && ((x + y) & 1) == 0) {
        b = B_GRAS;
    }
    kopieren(ziel[0], boden[b][0]);
    for (i = 0; i < 4; i++) {
        const uint8_t s = n[seite[i]];

        /* Abgerundete Ecken zu einer anderen Geländeart */
        if (s != mitte && s == n[hoch[i]] && bodenfarbe[boden_von[s]] != bodenfarbe[b]) {
            const uint8_t farbe = bodenfarbe[boden_von[s]];

            for (k = 0; k < 7; k++) {
                const uint16_t m = (uint16_t)(i < 2 ? (1U << (7 - k)) - 1 : 0xFFFFU << (9 + k));

                eb_zelle_faerben(ziel[i == 1 || i == 2 ? 15 - k : k], m, farbe);
            }
        }
    }
    if (mitte == EB_FLUSS) {
        fluss_nah(karte, x, y, ziel);
    }
    for (i = 0; i < 6; i++) {
        const uint8_t art = n[von_wem[i]];

        if (art >= EB_WALD && art <= EB_BERG) {
            eb_zelle_stueck(ziel, (uint16_t)(erstes[art] + teil[i]), 0, 0);
        }
    }
    if (mitte != EB_FLUSS) { /* Führt ein Fluss schräg über eine Ecke? */
        for (i = 0; i < 4; i++) {
            static const uint8_t ecke[4] = {2, 8, 6, 0};

            if (n[seite[i]] == EB_FLUSS && n[hoch[i]] == EB_FLUSS && n[ecke[i]] != EB_FLUSS) {
                eb_zelle_maske(ziel, eb_ag_ecke[EB_ECKE_UFER][i], EB_AG_F_UFER);
                eb_zelle_maske(ziel, eb_ag_ecke[EB_ECKE_WASSER][i], EB_AG_F_WASSER);
            }
        }
    }
}

void eb_gelaende_start(void)
{
    uint8_t i, k;

    memset(boden, 0, sizeof(boden));
    for (i = 0; i < 4; i++) {
        for (k = 0; k < EB_ZELLE; k++) {
            eb_zelle_faerben(boden[i][k], 0xFFFFU, bodenfarbe[i]);
        }
    }
    for (i = 0; i < 2; i++) { /* Grasbüschel */
        eb_zelle_faerben(boden[B_GRAS][4 + 7 * i], (uint16_t)(0x1400U >> (7 * i)), EB_AG_F_GRAS);
        eb_zelle_faerben(boden[B_GRAS][5 + 7 * i], (uint16_t)(0x0800U >> (7 * i)), EB_AG_F_GRAS);
    }
    for (i = 0; i < EB_KACHELN_FERTIG; i++) {
        uint8_t n[9];

        memset(n, i >> 2, sizeof(n));
        zusammensetzen(NULL, n, i & 1, (i >> 1) & 1, fertig[i]);
    }
    fluesse_vorbereiten();
}

uint8_t eb_gelaende_kachel(const eb_karte *karte, uint8_t x, uint8_t y)
{
    const uint8_t *g = &karte->gelaende[((uint16_t)y << 8) | x];
    const uint8_t art = art_von[*g & 7];

    /* Von oben und von den unteren Ecken ragt nichts herein, was nicht auch bei
       gleichen Nachbarn da wäre. Das prüft "altkarte pruefen" für die ganze Karte */
    if (art > EB_BERG || x == 0 || x == EB_KARTE_BREITE - 1 || y == EB_KARTE_HOEHE - 1
        || art_von[g[-1] & 7] != art || art_von[g[1] & 7] != art || art_von[g[256] & 7] != art) {
        return EB_KEINE_KACHEL;
    }
    return (uint8_t)((art << 2) | ((y & 1) << 1) | (x & 1));
}

uint8_t eb_gelaende_kachel_blass(const eb_karte *karte, uint8_t x, uint8_t y)
{
    const uint8_t *g = &karte->gelaende[((uint16_t)y << 8) | x];

    if (x == 0 || x == EB_KARTE_BREITE - 1 || y == EB_KARTE_HOEHE - 1 || (g[0] & 7) == EB_FLUSS
        || (g[-1] & 7) == EB_FLUSS || (g[1] & 7) == EB_FLUSS || (g[256] & 7) == EB_FLUSS) {
        return EB_KEINE_KACHEL;
    }
    return (uint8_t)(((y & 1) << 1) | (x & 1));
}

const uint16_t (*eb_gelaende_fertig(uint8_t kachel))[EB_EBENEN]
{
    return (const uint16_t (*)[EB_EBENEN])fertig[kachel];
}

/* Mittlere Stufe: abgerundete Ecken zu einer anderen Geländeart, wie nah */
static void ecken_runden(const uint8_t *g, uint8_t x, uint8_t y, uint8_t fx, uint8_t fy,
                         uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    /* Flüsse stehen auf der Wiese */
    const uint8_t art = (uint8_t)(art_von[*g & 7] & 3);
    const uint8_t oben = (uint8_t)(y > 0 ? art_von[g[-256] & 7] & 3 : art);
    const uint8_t unten = (uint8_t)(y < EB_KARTE_HOEHE - 1 ? art_von[g[256] & 7] & 3 : art);
    uint8_t seite;

    if (oben == art && unten == art) {
        return;
    }
    for (seite = 0; seite < 2; seite++) { /* links, rechts */
        static const uint16_t masken[2][3] = {{0xE000, 0xC000, 0x8000}, {0x0700, 0x0300, 0x0100}};
        uint8_t neben, hoch;

        if (seite ? x == EB_KARTE_BREITE - 1 : x == 0) {
            continue;
        }
        neben = (uint8_t)(art_von[g[seite ? 1 : -1] & 7] & 3);
        if (neben == art) {
            continue;
        }
        for (hoch = 0; hoch < 2; hoch++) {
            uint8_t k;

            if ((hoch ? oben : unten) != neben) {
                continue;
            }
            for (k = 0; k < 3; k++) {
                const uint8_t zeile = (uint8_t)((fy << 3) + (hoch ? k : 7 - k));
                const uint16_t m = (uint16_t)(fx ? masken[seite][k] >> 8 : masken[seite][k]);
                const uint16_t *q = eb_ag_klein[1][neben][zeile];
                uint16_t *z = ziel[zeile];
                uint8_t e;

#pragma GCC unroll 5
                for (e = 0; e < EB_EBENEN; e++, z++) {
                    *z = (uint16_t)(*z ^ ((*z ^ *q++) & m));
                }
            }
        }
    }
}

/* Je vier Felder in mehreren Reihen untereinander */
static uint8_t einheitlich(const uint8_t *g, uint8_t reihen, uint32_t vier)
{
    for (; reihen > 0; reihen--, g += 256) {
        if ((*(const doppelwort *)(const void *)g & 0x07070707UL) != vier) {
            return 0;
        }
    }
    return 1;
}

/* Zwei mal zwei Felder und die Reihen darüber und darunter */
static uint8_t einheitlich_halb(const uint8_t *g, uint32_t vier)
{
    const wort zwei = (wort)vier;

    return (uint8_t)((*(const wort *)(const void *)g & 0x0707U) == zwei
                     && (*(const wort *)(const void *)(g + 256) & 0x0707U) == zwei
                     && (*(const wort *)(const void *)(g - 256) & 0x0707U) == zwei
                     && (*(const wort *)(const void *)(g + 512) & 0x0707U) == zwei);
}

static void fluss_klein(const eb_karte *karte, uint8_t stufe, uint8_t x, uint8_t y, uint8_t fx,
                        uint8_t fy, uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    uint8_t linien[EB_MAX_LINIEN];
    uint8_t breit, anzahl, i;
    const uint8_t arme = flussarme(karte, x, y, &breit);

    if (stufe == EB_STUFE_WEIT) {
        static const uint16_t viertel[4] = {0x3300, 0x0033, 0x00CC, 0xCC00};
        uint16_t muster = fluss_weit[arme];

        for (i = 0; i < 4; i++) {
            muster |= ((breit >> i) & 1) != 0 ? viertel[i] : 0;
        }
        for (i = 0; i < 4; i++, muster = (uint16_t)(muster << 4)) {
            const uint16_t m = (uint16_t)((muster & 0xF000U) >> (fx << 2));

            if (m != 0) {
                eb_zelle_faerben(ziel[(fy << 2) + i], m, EB_AG_F_WASSER_KLEIN);
            }
        }
        return;
    }
    anzahl = eb_zelle_linien(arme, 0, linien);
    eb_zelle_linien_klein(ziel, fx, fy, EB_LINIE_UFER, linien, anzahl, 0, EB_AG_F_UFER_KLEIN);
    eb_zelle_linien_klein(ziel, fx, fy, EB_LINIE_WASSER, linien, anzahl, 0, EB_AG_F_WASSER_KLEIN);
    for (i = 0; i < 16; i++) {
        const uint8_t ecke = (uint8_t)(i < 8 ? (i < 4 ? 0 : 1) : (i < 12 ? 2 : 3));
        const uint8_t zeile = (uint8_t)((i & 3) + (ecke == 1 || ecke == 2 ? 4 : 0));

        if (((breit >> ecke) & 1) != 0) {
            eb_zelle_faerben(ziel[(fy << 3) + zeile],
                             (uint16_t)((ecke < 2 ? 0x0F00U : 0xF000U) >> (fx << 3)), EB_AG_F_WASSER_KLEIN);
        }
    }
}

/* Mittel und weit: Jede Art hat ein Muster, das eine ganze Zelle füllt. Jedes Feld
   zeigt davon seinen Teil. */
static void zelle_klein(const eb_karte *karte, uint8_t stufe, uint8_t links, uint8_t oben,
                        uint8_t blass, uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t weit = (uint8_t)(stufe == EB_STUFE_WEIT);
    const uint8_t je_zelle = (uint8_t)(weit ? 4 : 2);
    const uint16_t (*klein)[EB_ZELLE][EB_EBENEN] = eb_ag_klein[stufe - EB_STUFE_WEIT];
    const uint8_t *g = &karte->gelaende[((uint16_t)oben << 8) | links];
    const uint8_t alles = g[0] & 7;
    uint8_t fx, fy;

    /* Meistens ist die ganze Zelle samt den Feldern darüber und darunter gleich */
    if (!blass && alles != EB_FLUSS
        && (weit ? einheitlich(g, 4, gleich[alles])
                 : oben > 0 && oben + 2 < EB_KARTE_HOEHE && einheitlich_halb(g, gleich[alles]))) {
        kopieren(ziel[0], klein[art_von[alles] & 3][0]);
        return;
    }
    for (fy = 0; fy < je_zelle; fy++, g += 256) {
        const uint8_t zeile = (uint8_t)(fy << stufe);
        const uint8_t y = (uint8_t)(oben + fy);
        const uint8_t erste = g[0] & 7;
        const uint8_t basis = (uint8_t)(blass ? 0 : art_von[erste] & 3); /* Fluss: Wiese */
        uint16_t masken[4] = {0, 0, 0, 0};
        uint16_t m = (uint16_t)(weit ? 0xF000U : 0xFF00U);
        uint8_t fluesse = 0;

        vier_zeilen(ziel[zeile], klein[basis][zeile]);
        if (!weit) {
            vier_zeilen(ziel[zeile + 4], klein[basis][zeile + 4]);
        }
        /* Alle Felder der Reihe gleich? Das ist der häufigste Fall */
        if (erste != EB_FLUSS
            && (weit ? (*(const doppelwort *)(const void *)g & 0x07070707UL) == gleich[erste]
                     : (g[1] & 7) == erste && !blass)) {
            for (fx = 0; !weit && fx < 2; fx++) {
                if (y == 0 || y == EB_KARTE_HOEHE - 1
                    || (((g[fx] ^ g[fx - 256]) | (g[fx] ^ g[fx + 256])) & 7) != 0) {
                    ecken_runden(&g[fx], (uint8_t)(links + fx), y, fx, fy, ziel);
                }
            }
            continue;
        }
        for (fx = 0; fx < je_zelle; fx++, m = (uint16_t)(m >> (weit ? 4 : 8))) {
            const uint8_t art = art_von[g[fx] & 7];

            masken[art & 3] |= m;
            if (art == EB_FLUSS) {
                fluesse = (uint8_t)(fluesse | (1 << fx));
            }
        }
        for (fx = 0; !blass && fx < 4; fx++) {
            if (fx != basis && masken[fx] != 0) {
                vier_zeilen_maske(ziel[zeile], klein[fx][zeile], masken[fx]);
                if (!weit) {
                    vier_zeilen_maske(ziel[zeile + 4], klein[fx][zeile + 4], masken[fx]);
                }
            }
        }
        for (fx = 0; !weit && !blass && fx < 2; fx++) {
            ecken_runden(&g[fx], (uint8_t)(links + fx), y, fx, fy, ziel);
        }
        for (fx = 0; fluesse != 0; fx++, fluesse = (uint8_t)(fluesse >> 1)) {
            if ((fluesse & 1) != 0) {
                fluss_klein(karte, stufe, (uint8_t)(links + fx), y, fx, fy, ziel);
            }
        }
    }
}

void eb_gelaende_einzeln(const eb_karte *karte, uint8_t x, uint8_t y, uint8_t blass,
                         uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    uint8_t n[9];
    uint8_t i;

    nachbarn_lesen(karte, x, y, n);
    for (i = 0; blass && i < 9; i++) {
        n[i] = n[i] == EB_FLUSS ? EB_FLUSS : EB_EBENE;
    }
    zusammensetzen(karte, n, x, y, ziel);
}

void eb_gelaende_zelle(const eb_karte *karte, uint8_t stufe, int16_t x, int16_t y, uint8_t blass,
                       uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t links = (uint8_t)(x << (4 - stufe));
    const uint8_t oben = (uint8_t)(y << (4 - stufe));
    uint8_t kachel;

    if (stufe != EB_STUFE_NAH) {
        zelle_klein(karte, stufe, links, oben, blass, ziel);
        return;
    }
    kachel = blass ? eb_gelaende_kachel_blass(karte, links, oben) : eb_gelaende_kachel(karte, links, oben);
    if (kachel != EB_KEINE_KACHEL) {
        kopieren(ziel[0], fertig[kachel][0]);
        return;
    }
    eb_gelaende_einzeln(karte, links, oben, blass, ziel);
}
