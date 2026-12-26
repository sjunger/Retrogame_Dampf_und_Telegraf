/* Gelände mit 256 Farben: dasselbe wie am Desktop (grafik/eb_landschaft.c), nur aus
   Stücken zusammengesetzt, die werkzeuge/altgrafik.c beim Bauen damit zeichnet.
   Übergänge und Flüsse stimmen Punkt für Punkt. Bäume, Hügel und Berge wiederholen
   sich alle vier Felder, am Desktop alle acht. */
#include "gelaende.h"

#include <string.h>

#include "eb_kacheln.h"
#include "gelaende_teile.h"

/* Je Geländeart 4 x 4 Felder, dann wiederholt sich alles */
static uint16_t fertig[EB_KACHELN_FERTIG][EB_ZELLE][EB_EBENEN] __attribute__((aligned(4)));
#define PLATZ(x, y) ((uint8_t)((((y) & 3) << 2) | ((x) & 3)))

/* Vier Felder auf einmal, auch von ungeraden Adressen: Das kann der 68020 */
static inline uint32_t vier(const uint8_t *g)
{
    uint32_t w;

    memcpy(&w, g, sizeof(w));
    return w;
}
static uint32_t drei_felder; /* Maske: die Geländeart der ersten drei von vier Feldern */
static const uint32_t gleich[8] = {0, 0x01010101UL, 0x02020202UL, 0x03030303UL,
                                   0x04040404UL, 0x05050505UL, 0x06060606UL, 0x07070707UL};

/* Welche Punkte eines Felds gehören zu den Geländearten in bits? In jedem Viertel
   hängt das vom Feld selbst und seinen drei Nachbarn dort ab. Ergebnis 0 = keine */
static uint8_t ecken_lesen(const uint8_t n[9], uint8_t bits, uint8_t ecken[4])
{
    const uint8_t mitte = (uint8_t)((bits >> n[MITTE]) & 1);
#define DA(i, wert) (((bits >> n[i]) & 1) != 0 ? (wert) : 0)
    const uint8_t o = DA(1, 1), r = DA(5, 1), u = DA(7, 1), l = DA(3, 1);

    /* NO, SO, SW, NW: Feld, daneben, darüber oder darunter, Ecke */
    ecken[0] = (uint8_t)(mitte | r << 1 | o << 2 | DA(2, 8));
    ecken[1] = (uint8_t)(mitte | r << 1 | u << 2 | DA(8, 8));
    ecken[2] = (uint8_t)(mitte | l << 1 | u << 2 | DA(6, 8));
    ecken[3] = (uint8_t)(mitte | l << 1 | o << 2 | DA(0, 8));
#undef DA
    return (uint8_t)(ecken[0] | ecken[1] | ecken[2] | ecken[3]);
}

/* Zwei Bitplanes einer Farbe, soweit sie zu den Punkten in m gehört. Die Farbe steht
   beim Übersetzen fest, übrig bleiben nur Befehle für ihre gesetzten Bits */
#ifdef __m68k__
#define VORN 0xFFFF0000UL /* das erste Wort im Speicher */
#else
#define VORN 0x0000FFFFUL
#endif
#define EBENEN(m, farbe, e) \
    ((((farbe) >> (e)) & 1 ? (m) & VORN : 0) | (((farbe) >> ((e) + 1)) & 1 ? (m) & ~VORN : 0))

static inline uint32_t doppelt(uint16_t maske)
{
    return (uint32_t)maske << 16 | maske;
}

/* Alle Farben des Flusses in einem Durchgang */
static void fluss_nah(const uint16_t band[4][EB_ZELLE], uint8_t platz,
                      uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    doppelwort *z = (doppelwort *)(void *)ziel;
    uint8_t i;

    for (i = 0; i < EB_ZELLE; i++, z += 4) {
        const uint16_t ufer = band[0][i];
        uint32_t frei, sand, gras, tief, wasser, hell, welle;

        if (ufer == 0) {
            continue;
        }
        frei = ~doppelt(ufer);
        wasser = doppelt(band[2][i]);
        hell = doppelt(band[3][i]);
        welle = wasser & doppelt(eb_ag_wellen[platz][i]);
        tief = doppelt(band[1][i]) & ~(wasser | hell);
        sand = ~(frei | tief | wasser | hell);
        gras = sand & doppelt(eb_ag_ufergras[i]);
        sand &= ~gras;
        wasser &= ~(hell | welle);
        hell &= ~welle;
#define ZWEI(e) \
        z[(e) / 2] = (z[(e) / 2] & frei) | EBENEN(sand, EB_AG_F_UFER, e) | EBENEN(gras, EB_AG_F_GRAS, e) \
                   | EBENEN(tief, EB_AG_F_TIEF, e) | EBENEN(wasser, EB_AG_F_WASSER, e) \
                   | EBENEN(hell, EB_AG_F_WASSER_HELL, e) | EBENEN(welle, EB_AG_F_WELLE, e)
        ZWEI(0);
        ZWEI(2);
        ZWEI(4);
        ZWEI(6);
#undef ZWEI
    }
}

/* Ufer, Rand, Wasser und helle Mitte eines Flussfelds. Dieselben Formen kommen immer
   wieder vor, deshalb bleiben die letzten fertig liegen */
#define FLUSSFORMEN 64
#define FLUSSPLATZ(arme, breit) \
    ((uint8_t)(((arme) ^ ((arme) >> 5) ^ ((breit) << 2)) & (FLUSSFORMEN - 1)))
static struct {
    uint16_t form; /* + 1, 0 = leer */
    uint16_t band[4][EB_ZELLE];
} flussformen[FLUSSFORMEN];

static const uint16_t (*fluss_baender(const eb_karte *karte, uint8_t x, uint8_t y))[EB_ZELLE]
{
    uint8_t linien[EB_MAX_LINIEN];
    uint8_t breit, anzahl, i, k, b;
    const uint8_t arme = flussarme(karte, x, y, &breit);
    const uint16_t form = (uint16_t)(((uint16_t)breit << 8 | arme) + 1);
    const uint8_t nr = FLUSSPLATZ(arme, breit);
    uint16_t (*band)[EB_ZELLE] = flussformen[nr].band;

    if (flussformen[nr].form == form) {
        return (const uint16_t (*)[EB_ZELLE])band;
    }
    flussformen[nr].form = form;
    memset(band, 0, sizeof(flussformen[nr].band));
    anzahl = eb_zelle_linien(arme, 0, linien);
    for (b = 0; b < 4; b++) {
        for (i = 0; i < anzahl; i++) {
            const uint16_t *q = eb_ag_fluss[b][linien[i]];

            for (k = 0; k < EB_ZELLE; k++) {
                band[b][k] |= q[k];
            }
        }
        for (i = 0; i < 4; i++) {
            if (((breit >> i) & 1) != 0) {
                const uint8_t von = (uint8_t)(i == 1 || i == 2 ? 8 : 0);

                for (k = von; k < von + 8; k++) {
                    band[b][k] |= i < 2 ? 0x00FFU : 0xFF00U;
                }
            }
        }
    }
    return (const uint16_t (*)[EB_ZELLE])band;
}

uint8_t eb_gelaende_wasser(const eb_karte *karte, uint8_t x, uint8_t y, uint16_t maske[EB_ZELLE])
{
    if ((karte->gelaende[((uint16_t)y << 8) | x] & 7) != EB_FLUSS) {
        return 0;
    }
    memcpy(maske, fluss_baender(karte, x, y)[0], EB_ZELLE * sizeof(*maske));
    return 1;
}

/* Welche Punkte eines Felds gehören zu einer Art? Je Feld ringsum ein Bit, zeilenweise,
   links oben das höchste. Einmal ausgerechnet, denn weit sind es 16 Felder je Zelle */
static uint16_t rand_nah[512][EB_ZELLE];
static uint16_t rand_weit[512];
static uint8_t rand_mittel[512][8];

static void raender_vorbereiten(void)
{
    uint16_t w;
    uint8_t i, k;

    for (w = 0; w < 512; w++) {
        uint8_t n[9], ecken[4];

        for (i = 0; i < 9; i++) {
            n[i] = ((w >> (8 - i)) & 1) != 0 ? EB_WALD : EB_EBENE;
        }
        (void)ecken_lesen(n, 1 << EB_WALD, ecken);
        for (k = 0; k < 8; k++) {
            rand_nah[w][k] = (uint16_t)(eb_ag_rand[3][ecken[3]][k] << 8 | eb_ag_rand[0][ecken[0]][k]);
            rand_nah[w][k + 8] = (uint16_t)(eb_ag_rand[2][ecken[2]][k] << 8
                                            | eb_ag_rand[1][ecken[1]][k]);
        }
        for (k = 0; k < 4; k++) {
            rand_mittel[w][k] = (uint8_t)(eb_ag_rand_mittel[3][ecken[3]][k] << 4
                                          | eb_ag_rand_mittel[0][ecken[0]][k]);
            rand_mittel[w][k + 4] = (uint8_t)(eb_ag_rand_mittel[2][ecken[2]][k] << 4
                                              | eb_ag_rand_mittel[1][ecken[1]][k]);
        }
        for (k = 0; k < 2; k++) {
            const uint16_t oben = (uint16_t)(eb_ag_rand_weit[3][ecken[3]][k] << 2
                                             | eb_ag_rand_weit[0][ecken[0]][k]);
            const uint16_t unten = (uint16_t)(eb_ag_rand_weit[2][ecken[2]][k] << 2
                                              | eb_ag_rand_weit[1][ecken[1]][k]);

            rand_weit[w] = (uint16_t)(rand_weit[w] | oben << (12 - 4 * k) | unten << (4 - 4 * k));
        }
    }
}

/* Wiese, Boden der Hügel und Waldboden, Zeile für Zeile gleich richtig */
static void boden_zeichnen(const uint8_t n[9], uint8_t platz, uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const doppelwort *wiese = (const doppelwort *)(const void *)eb_ag_boden[0][platz];
    const doppelwort *hang = (const doppelwort *)(const void *)eb_ag_boden[1][platz];
    doppelwort *z = (doppelwort *)(void *)ziel;
    uint16_t huegel = 0, wald = 0;
    const uint16_t *huegelrand, *waldrand;
    uint8_t k, e;

    for (k = 0; k < 9; k++) {
        const uint8_t art = *n++;

        wald = (uint16_t)(wald << 1 | (art == EB_WALD));
        huegel = (uint16_t)(huegel << 1 | (art == EB_HUEGEL || art == EB_BERG));
    }
    if ((huegel | wald) == 0) {
        kopieren(ziel[0], eb_ag_boden[0][platz][0]);
        return;
    }
    waldrand = rand_nah[wald];
    if (huegel == 0) { /* fast immer, deshalb eine eigene, kurze Schleife */
        for (k = EB_ZELLE; k > 0; k--, wiese += 4) {
            const uint16_t w = *waldrand++;

            if (w == 0) {
                *z++ = wiese[0];
                *z++ = wiese[1];
                *z++ = wiese[2];
                *z++ = wiese[3];
            } else {
                const uint32_t m = doppelt(w);

                *z++ = (wiese[0] & ~m) | EBENEN(m, EB_AG_F_BODEN, 0);
                *z++ = (wiese[1] & ~m) | EBENEN(m, EB_AG_F_BODEN, 2);
                *z++ = (wiese[2] & ~m) | EBENEN(m, EB_AG_F_BODEN, 4);
                *z++ = (wiese[3] & ~m) | EBENEN(m, EB_AG_F_BODEN, 6);
            }
        }
        return;
    }
    huegelrand = rand_nah[huegel];
    for (k = 0; k < EB_ZELLE; k++, z += 4, wiese += 4, hang += 4) {
        const uint32_t w = doppelt(waldrand[k]);
        const uint32_t h = doppelt(huegelrand[k]);
        const doppelwort *q = h == 0xFFFFFFFFUL ? hang : wiese;

        if (w == 0xFFFFFFFFUL) {
            z[0] = EBENEN(w, EB_AG_F_BODEN, 0);
            z[1] = EBENEN(w, EB_AG_F_BODEN, 2);
            z[2] = EBENEN(w, EB_AG_F_BODEN, 4);
            z[3] = EBENEN(w, EB_AG_F_BODEN, 6);
            continue;
        }
        z[0] = (q[0] & ~w) | EBENEN(w, EB_AG_F_BODEN, 0);
        z[1] = (q[1] & ~w) | EBENEN(w, EB_AG_F_BODEN, 2);
        z[2] = (q[2] & ~w) | EBENEN(w, EB_AG_F_BODEN, 4);
        z[3] = (q[3] & ~w) | EBENEN(w, EB_AG_F_BODEN, 6);
        if (h != 0 && q == wiese) {
            const uint32_t m = h & ~w;

            for (e = 0; e < 4; e++) {
                z[e] ^= (z[e] ^ hang[e]) & m;
            }
        }
    }
}

/* Wie eb_zelle_stueck, nur ohne Verschieben */
static inline void stueck_setzen(uint16_t ziel[EB_ZELLE][EB_EBENEN], const eb_ag_stueck *s)
{
    const doppelwort *q = (const doppelwort *)(const void *)&eb_ag_worte[s->ab];
    doppelwort *z = (doppelwort *)(void *)ziel[(uint8_t)s->von];
    int16_t zeilen = s->zeilen;

    for (; zeilen > 0; zeilen--) {
        const uint32_t m = ~*q++;

        z[0] = (z[0] & m) | *q++;
        z[1] = (z[1] & m) | *q++;
        z[2] = (z[2] & m) | *q++;
        z[3] = (z[3] & m) | *q++;
        z += 4;
    }
}

/* Setzt ein Feld der nahen Stufe aus Stücken zusammen */
static void zusammensetzen(const eb_karte *karte, const uint8_t n[9], uint8_t x, uint8_t y,
                           uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    /* Was hereinragt: von links, vom Feld selbst, von rechts und dann dasselbe eine
       Reihe tiefer. Von oben ragt nichts herein. Weiter vorn steht, was weiter unten
       wächst */
    static const uint8_t teil[6] = {2, 0, 1, 5, 3, 4};
    const uint8_t platz = PLATZ(x, y);
    const uint8_t fluss = (uint8_t)(n[1] == EB_FLUSS || n[7] == EB_FLUSS);
    uint8_t i;

    boden_zeichnen(n, platz, ziel);
    for (i = 0; i < 6; i++) {
        const uint8_t art = n[3 + i];

        if (art >= EB_WALD && art <= EB_BERG) {
            const uint8_t p = PLATZ(x + (i < 3 ? i : i - 3) - 1, i < 3 ? y : y + 1);

            stueck_setzen(ziel, &eb_ag_stuecke[EB_AG_GEWAECHS + (art - 1) * 96 + p * 6 + teil[i]]);
        }
    }
    if (n[MITTE] == EB_FLUSS) {
        fluss_nah(fluss_baender(karte, x, y), platz, ziel);
        return;
    }
    for (i = 0; fluss && i < 4; i++) { /* Führt ein Fluss schräg über eine Ecke? */
        static const uint8_t seite[4] = {5, 5, 3, 3};
        static const uint8_t hoch[4] = {1, 7, 7, 1};
        static const uint8_t ecke[4] = {2, 8, 6, 0};

        if (n[seite[i]] == EB_FLUSS && n[hoch[i]] == EB_FLUSS && n[ecke[i]] != EB_FLUSS) {
            fluss_nah(eb_ag_flussecke[i], platz, ziel);
        }
    }
}

void eb_gelaende_start(void)
{
    static const uint8_t drei[4] = {7, 7, 7, 0};
    uint8_t i;

    memcpy(&drei_felder, drei, sizeof(drei_felder));
    raender_vorbereiten();
    for (i = 0; i < EB_KACHELN_FERTIG; i++) {
        uint8_t n[9];

        memset(n, i >> 4, sizeof(n));
        zusammensetzen(NULL, n, i & 3, (i >> 2) & 3, fertig[i]);
    }
    fluesse_vorbereiten();
}

uint8_t eb_gelaende_kachel(const eb_karte *karte, uint8_t x, uint8_t y)
{
    const uint8_t *g = &karte->gelaende[((uint16_t)y << 8) | x];
    const uint8_t art = *g & 7;
    const uint32_t soll = gleich[art] & drei_felder;

    if (art > EB_BERG || x == 0 || x >= EB_KARTE_BREITE - 2 || y == 0 || y == EB_KARTE_HOEHE - 1
        || (vier(g - 1) & drei_felder) != soll || (vier(g + 255) & drei_felder) != soll
        || (vier(g - 257) & drei_felder) != soll) {
        return EB_KEINE_KACHEL;
    }
    return (uint8_t)((art << 4) | PLATZ(x, y));
}

uint8_t eb_gelaende_kachel_blass(const eb_karte *karte, uint8_t x, uint8_t y)
{
    const uint8_t *g = &karte->gelaende[((uint16_t)y << 8) | x];

    if (x == 0 || x >= EB_KARTE_BREITE - 2 || y == 0 || y == EB_KARTE_HOEHE - 1
        || ((vier(g - 1) | vier(g + 255) | vier(g - 257)) & drei_felder & gleich[EB_FLUSS]) != 0) {
        return EB_KEINE_KACHEL;
    }
    return (uint8_t)((EB_EBENE << 4) | PLATZ(x, y));
}

const uint16_t (*eb_gelaende_fertig(uint8_t kachel))[EB_EBENEN]
{
    return (const uint16_t (*)[EB_EBENEN])fertig[kachel];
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

/* --- Mittlere und weite Stufe --- */

/* Ist das Gelände in der Zelle und ein Feld ringsum gleich? */
static uint8_t einheitlich(const uint8_t *g, uint8_t weit, uint32_t soll)
{
    uint8_t i;

    g -= 257;
    for (i = weit ? 6 : 4; i > 0; i--, g += 256) {
        if ((vier(g) & 0x07070707UL) != soll || (weit && (vier(g + 2) & 0x07070707UL) != soll)) {
            return 0;
        }
    }
    return 1;
}

/* Je Zeile von Feldern, eine darüber und darunter dazu: in jedem Byte die Felder einer
   Art, Wald steht im untersten */
static void arten_lesen(const eb_karte *karte, uint8_t links, uint8_t oben, uint8_t je_zelle,
                        uint32_t zeilen[6])
{
    static const uint32_t bit[8] = {0, 1, 0x100, 0x10000UL, 0, 0, 0, 0};
    const uint8_t *g = &karte->gelaende[((uint16_t)oben << 8) | links];
    const int16_t davor = (int16_t)(links > 0 ? -1 : 0);
    const int16_t danach = (int16_t)(links + je_zelle < EB_KARTE_BREITE ? je_zelle : je_zelle - 1);
    uint8_t i, k;

    for (i = 0; i < je_zelle + 2; i++) {
        const uint8_t *q = g + ((int16_t)(i == 0 ? (oben > 0 ? -1 : 0)
                                          : oben + i <= EB_KARTE_HOEHE ? i - 1 : i - 2) * 256);
        uint32_t w = bit[q[davor] & 7];

        for (k = 0; k < je_zelle; k++) {
            w = w << 1 | bit[q[k] & 7];
        }
        zeilen[i] = w << 1 | bit[q[danach] & 7];
    }
}

/* Ufer und Wasser eines Flussfelds der mittleren Stufe, 8 x 8 Punkte. Auch hier
   bleiben die letzten Formen liegen */
static const uint8_t (*fluss_mittel(uint8_t arme, uint8_t breit))[8]
{
    static struct {
        uint16_t form; /* + 1, 0 = leer */
        uint8_t band[2][8];
    } formen[FLUSSFORMEN];
    const uint16_t form = (uint16_t)(((uint16_t)breit << 8 | arme) + 1);
    const uint8_t nr = FLUSSPLATZ(arme, breit);
    uint8_t (*band)[8] = formen[nr].band;
    uint8_t linien[EB_MAX_LINIEN];
    uint8_t anzahl, i, k;

    if (formen[nr].form != form) {
        formen[nr].form = form;
        memset(band, 0, sizeof(formen[nr].band));
        anzahl = eb_zelle_linien(arme, 0, linien);
        for (i = 0; i < anzahl; i++) {
            for (k = 0; k < 8; k++) {
                band[0][k] |= eb_ag_mittel[EB_LINIE_UFER][linien[i]][k];
                band[1][k] |= eb_ag_mittel[EB_LINIE_WASSER][linien[i]][k];
            }
        }
        for (i = 0; i < 4; i++) { /* breite Stellen, NO, SO, SW, NW */
            for (k = 0; ((breit >> i) & 1) != 0 && k < 4; k++) {
                band[1][k + (i == 1 || i == 2 ? 4 : 0)] |= i < 2 ? 0x0F : 0xF0;
            }
        }
    }
    return (const uint8_t (*)[8])band;
}

/* Alle Flussfelder einer Zelle in einem Durchgang */
static void fluesse_klein(const eb_karte *karte, uint8_t stufe, uint8_t links, uint8_t oben,
                          uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t weit = (uint8_t)(stufe == EB_STUFE_WEIT);
    const uint8_t je_zelle = (uint8_t)(weit ? 4 : 2);
    const uint8_t *g = &karte->gelaende[((uint16_t)oben << 8) | links];
    uint8_t fx, fy, k;

    for (fy = 0; fy < je_zelle; fy++, g += 256) {
        uint16_t ufer[8], wasser[8];
        uint8_t da = 0;

        for (fx = 0; fx < je_zelle; fx++) {
            uint8_t arme, breit;

            if ((g[fx] & 7) != EB_FLUSS) {
                continue;
            }
            if (!da) {
                memset(ufer, 0, sizeof(ufer));
                memset(wasser, 0, sizeof(wasser));
                da = 1;
            }
            arme = flussarme(karte, (uint8_t)(links + fx), (uint8_t)(oben + fy), &breit);
            if (weit) {
                static const uint16_t viertel[4] = {0x3300, 0x0033, 0x00CC, 0xCC00};
                const uint8_t s = (uint8_t)(12 - 4 * fx);
                uint16_t muster = fluss_weit[arme];

                for (k = 0; breit != 0 && k < 4; k++) {
                    muster |= ((breit >> k) & 1) != 0 ? viertel[k] : 0;
                }
                wasser[0] |= (uint16_t)((muster >> 12) << s);
                wasser[1] |= (uint16_t)(((muster >> 8) & 15) << s);
                wasser[2] |= (uint16_t)(((muster >> 4) & 15) << s);
                wasser[3] |= (uint16_t)((muster & 15) << s);
            } else {
                const uint8_t (*band)[8] = fluss_mittel(arme, breit);

                for (k = 0; k < 8; k++) {
                    ufer[k] |= (uint16_t)(band[0][k] << (8 - 8 * fx));
                    wasser[k] |= (uint16_t)(band[1][k] << (8 - 8 * fx));
                }
            }
        }
        for (k = 0; da && k < 1 << stufe; k++) {
            doppelwort *z = (doppelwort *)(void *)ziel[(fy << stufe) + k];
            const uint32_t w = doppelt(wasser[k]);
            const uint32_t u = doppelt(ufer[k]) & ~w;
            const uint32_t frei = ~(w | u);

            if (frei != 0xFFFFFFFFUL) {
#define ZWEI(e) \
                z[(e) / 2] = (z[(e) / 2] & frei) | EBENEN(u, EB_AG_F_UFER_KLEIN, e) \
                           | EBENEN(w, EB_AG_F_WASSER_KLEIN, e)
                ZWEI(0);
                ZWEI(2);
                ZWEI(4);
                ZWEI(6);
#undef ZWEI
            }
        }
    }
}

/* Welche Punkte der Zelle gehören zu Wald, Hügeln und Bergen? */
static void masken_sammeln(const uint32_t zeilen[6], uint8_t weit, uint16_t masken[3][EB_ZELLE])
{
    const uint8_t je_zelle = (uint8_t)(weit ? 4 : 2);
    uint8_t fx, fy, a, k;

    for (a = 0; a < 3; a++) {
        uint16_t *m = masken[a];

        for (fy = 0; fy < je_zelle; fy++, m += weit ? 4 : 8) {
            uint32_t o = (zeilen[fy] >> (8 * a)) & 63;
            uint32_t hier = (zeilen[fy + 1] >> (8 * a)) & 63;
            uint32_t u = (zeilen[fy + 2] >> (8 * a)) & 63;

            if ((o | hier | u) == 0) {
                continue;
            }
            if (weit) {
                uint32_t oben = 0, unten = 0;

                for (fx = 0; fx < 4; fx++, o >>= 1, hier >>= 1, u >>= 1) {
                    const uint32_t w = rand_weit[(o & 7) << 6 | (hier & 7) << 3 | (u & 7)];

                    /* von rechts nach links, je Zeile vier Punkte */
                    oben |= ((w & 0xF000U) << 4 | (w & 0x0F00U) >> 8) << (4 * fx);
                    unten |= ((w & 0x00F0U) << 12 | (w & 0x000FU)) << (4 * fx);
                }
                m[0] = (uint16_t)(oben >> 16);
                m[1] = (uint16_t)oben;
                m[2] = (uint16_t)(unten >> 16);
                m[3] = (uint16_t)unten;
            } else {
                const uint8_t *l = rand_mittel[((o >> 1) & 7) << 6 | ((hier >> 1) & 7) << 3
                                               | ((u >> 1) & 7)];
                const uint8_t *r = rand_mittel[(o & 7) << 6 | (hier & 7) << 3 | (u & 7)];

                for (k = 0; k < 8; k++) {
                    m[k] = (uint16_t)(l[k] << 8 | r[k]);
                }
            }
        }
    }
}

/* Legt die Muster der Arten zusammen. Wald steht vor Hügeln, Hügel vor Bergen, Wiese
   ist der Rest */
static void klein_mischen(const uint16_t klein[4][4][EB_ZELLE][EB_EBENEN], uint8_t zelle,
                          const uint16_t masken[3][EB_ZELLE], uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    doppelwort *z = (doppelwort *)(void *)ziel;
    const doppelwort *wiese = (const doppelwort *)(const void *)klein[EB_EBENE][zelle];
    uint8_t k, a;

    for (k = 0; k < EB_ZELLE; k++, z += 4, wiese += 4) {
        uint32_t rest = doppelt((uint16_t)~(masken[0][k] | masken[1][k] | masken[2][k]));

        if (rest == 0xFFFFFFFFUL) {
            z[0] = wiese[0];
            z[1] = wiese[1];
            z[2] = wiese[2];
            z[3] = wiese[3];
            continue;
        }
        if (rest == 0) {
            z[0] = z[1] = z[2] = z[3] = 0;
        } else {
            z[0] = wiese[0] & rest;
            z[1] = wiese[1] & rest;
            z[2] = wiese[2] & rest;
            z[3] = wiese[3] & rest;
        }
        for (a = 0; rest != 0xFFFFFFFFUL && a < 3; a++) {
            const uint32_t m = doppelt(masken[a][k]) & ~rest;
            const doppelwort *q;

            if (m == 0) {
                continue;
            }
            q = (const doppelwort *)(const void *)klein[a + 1][zelle][k];
            z[0] |= q[0] & m;
            z[1] |= q[1] & m;
            z[2] |= q[2] & m;
            z[3] |= q[3] & m;
            rest |= m;
        }
    }
}

/* Jede Art hat Muster, die ganze Zellen füllen. Jedes Feld zeigt davon seinen Teil,
   an den Grenzen verläuft es wie in der nahen Stufe */
static void zelle_klein(const eb_karte *karte, uint8_t stufe, uint8_t links, uint8_t oben,
                        uint8_t blass, uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t weit = (uint8_t)(stufe == EB_STUFE_WEIT);
    const uint8_t je_zelle = (uint8_t)(weit ? 4 : 2);
    const uint8_t zelle = (uint8_t)(((oben >> (4 - stufe)) & 1) << 1 | ((links >> (4 - stufe)) & 1));
    const uint16_t (*klein)[4][EB_ZELLE][EB_EBENEN] = eb_ag_klein[stufe - EB_STUFE_WEIT];
    const uint8_t *g = &karte->gelaende[((uint16_t)oben << 8) | links];
    const uint8_t alles = g[0] & 7;
    uint16_t masken[3][EB_ZELLE]; /* Wald, Hügel, Berg */
    uint32_t zeilen[6];

    if (!blass && alles <= EB_BERG && links > 0 && oben > 0 && links < EB_KARTE_BREITE - 8
        && oben + je_zelle < EB_KARTE_HOEHE && einheitlich(g, weit, gleich[alles])) {
        kopieren(ziel[0], klein[alles][zelle][0]);
        return;
    }
    if (blass) {
        kopieren(ziel[0], klein[EB_EBENE][zelle][0]);
    } else {
        memset(masken, 0, sizeof(masken));
        arten_lesen(karte, links, oben, je_zelle, zeilen);
        masken_sammeln(zeilen, weit, masken);
        klein_mischen(klein, zelle, (const uint16_t (*)[EB_ZELLE])masken, ziel);
    }
    fluesse_klein(karte, stufe, links, oben, ziel);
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
