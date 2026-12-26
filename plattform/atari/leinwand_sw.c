#include "leinwand_sw.h"

#include "eb_zeiger.h"
#include "muster_sw.h"

#define GRUPPEN (EB_BILD_BREITE / 16)
#define ZEILE 80 /* Byte je feiner Zeile, eine Gruppe sind 4 davon */
#define RING_ZEILE 88
#define RING_ZEILEN 192 /* grobe */
#define RING_GROESSE ((uint16_t)33792)
#define KARTE_ZEILEN (EB_BILD_HOEHE - 2 * EB_LEISTE_HOEHE)

typedef uint32_t __attribute__((may_alias)) doppelwort;

/* Rücken 8 Punkte auf 16 auseinander: auf die linken oder die rechten Plätze */
static uint16_t nach_links[256] __attribute__((used)), nach_rechts[256] __attribute__((used));

/* Im Gelände kommen dieselben Zeilen immer wieder vor, deshalb bleiben die
   letzten hier stehen, siehe eb_sw_wandeln */
#define FERTIGE 512
static struct {
    uint32_t vorn, hinten; /* je zwei Bitplanes */
    uint32_t oben, unten;
} fertige[FERTIGE] __attribute__((used));

void eb_sw_start(void)
{
    uint16_t i;
    uint8_t k;

    for (i = 0; i < 256; i++) {
        uint16_t w = 0;

        for (k = 0; k < 8; k++) {
            w = (uint16_t)(w | ((i >> k & 1) << (2 * k)));
        }
        nach_rechts[i] = w;
        nach_links[i] = (uint16_t)(w << 1);
    }
    for (i = 0; i < FERTIGE; i++) { /* passt zu lauter Punkten der Farbe 0: schwarz */
        fertige[i].oben = 0xFFFFFFFFUL;
        fertige[i].unten = 0xFFFFFFFFUL;
    }
}

/* Links stehen die Punkte aus l, rechts daneben die aus r */
static inline uint32_t mischen(uint16_t l, uint16_t r)
{
    const uint16_t vorn = nach_links[l >> 8] | nach_rechts[r >> 8];
    const uint16_t hinten = nach_links[l & 255] | nach_rechts[r & 255];

    return ((uint32_t)vorn << 16) | hinten;
}

static inline uint32_t doppelt(uint16_t maske)
{
    return mischen(maske, maske);
}

static inline doppelwort *stelle(uint8_t *bild, uint16_t y, int16_t gruppe)
{
    return (doppelwort *)(void *)(bild + y * (uint16_t)(2 * ZEILE)) + gruppe;
}

/* Dasselbe wie eb_muster_sw_worte und mischen für 16 Zeilen, von Hand für den
   68000. Beim Verschieben der Karte ist das die teuerste Stelle: Vom Compiler
   übersetzt braucht sie doppelt so lange. MESSUNG.TOS prüft das Ergebnis.

   Eine Zeile ist entweder in der Tabelle fertige zu finden (rund 200 Takte) oder
   wird gerechnet und dort eingetragen (rund 700 Takte). "x und nicht y" steht
   hier als (x oder y) exklusiv-oder y, das spart ein Register. */
__asm__("\t.text\n"
        "\t.even\n"
        "\t.globl eb_sw_wandeln\n"
        "eb_sw_wandeln:\n"
        "\tmovem.l %d2-%d7/%a2-%a6,-(%sp)\n"
        "\tmove.l 48(%sp),%a0\n" /* quelle */
        "\tmove.l 52(%sp),%a1\n" /* ziel */
        "\tlea nach_links,%a2\n"
        "\tlea nach_rechts,%a3\n"
        "\tlea fertige,%a4\n"
        "\tpea 128(%a0)\n" /* Ende der Quelle */
        "1:\n"
        "\tmove.l (%a0)+,%d0\n" /* a und b */
        "\tmove.l (%a0)+,%d1\n" /* c und d */
        "\tmove.l %d1,%d2\n" /* Platz in der Tabelle */
        "\tadd.l %d2,%d2\n"
        "\teor.l %d0,%d2\n"
        "\tmove.w %d2,%d3\n"
        "\tswap %d2\n"
        "\teor.w %d3,%d2\n"
        "\tmove.w %d2,%d3\n"
        "\tlsr.w #4,%d3\n"
        "\teor.w %d3,%d2\n"
        "\tlsl.w #4,%d2\n"
        "\tand.w #0x1FF0,%d2\n"
        "\tlea (%a4,%d2.w),%a5\n"
        "\tcmp.l (%a5)+,%d0\n"
        "\tbne.s 3f\n"
        "\tcmp.l (%a5)+,%d1\n"
        "\tbne.s 3f\n"
        "\tmove.l (%a5)+,(%a1)+\n"
        "\tmove.l (%a5)+,(%a1)+\n"
        "2:\n"
        "\tcmp.l (%sp),%a0\n"
        "\tbne.s 1b\n"
        "\taddq.l #4,%sp\n"
        "\tmovem.l (%sp)+,%d2-%d7/%a2-%a6\n"
        "\trts\n"
        "3:\n"
        "\tlea (%a4,%d2.w),%a5\n" /* neu rechnen: a d2, b d0, c d3, d d1 */
        "\tmove.l %d0,(%a5)+\n"
        "\tmove.l %d1,(%a5)+\n"
        "\tmove.l %d0,%d2\n"
        "\tswap %d2\n"
        "\tmove.l %d1,%d3\n"
        "\tswap %d3\n"
        "\tmove.w %d2,%d4\n" /* k */
        "\tor.w %d1,%d4\n"
        "\tnot.w %d4\n"
        "\tmove.w %d0,%d5\n"
        "\tnot.w %d5\n"
        "\tand.w %d2,%d5\n"
        "\tand.w %d1,%d5\n"
        "\tor.w %d5,%d4\n"
        "\tor.w %d3,%d4\n"
        "\teor.w %d3,%d4\n"
        "\tmove.w %d2,%d5\n" /* m[0] */
        "\tand.w %d0,%d5\n"
        "\tor.w %d1,%d5\n"
        "\teor.w %d1,%d5\n"
        "\tor.w %d4,%d5\n"
        "\tmove.w %d2,%d6\n"
        "\tnot.w %d6\n"
        "\tand.w %d3,%d6\n"
        "\tmove.w %d6,%d7\n" /* c und nicht a */
        "\tand.w %d1,%d6\n"
        "\tor.w %d6,%d5\n"
        "\tmove.w %d0,%d6\n" /* m[1] */
        "\teor.w %d1,%d6\n"
        "\tand.w %d6,%d7\n"
        "\tmove.w %d2,%d6\n"
        "\tand.w %d0,%d6\n"
        "\tand.w %d1,%d6\n"
        "\tor.w %d3,%d6\n"
        "\teor.w %d3,%d6\n"
        "\tor.w %d6,%d7\n"
        "\tor.w %d4,%d7\n"
        "\tmove.w %d4,%a6\n"
        "\tmove.w %d5,%d6\n"
        "\tlsr.w #8,%d6\n"
        "\tadd.w %d6,%d6\n"
        "\tmove.w (%a2,%d6.w),%d6\n"
        "\tmove.w %d7,%d4\n"
        "\tlsr.w #8,%d4\n"
        "\tadd.w %d4,%d4\n"
        "\tor.w (%a3,%d4.w),%d6\n"
        "\tmove.w %d6,(%a1)+\n"
        "\tand.w #255,%d5\n"
        "\tadd.w %d5,%d5\n"
        "\tmove.w (%a2,%d5.w),%d5\n"
        "\tand.w #255,%d7\n"
        "\tadd.w %d7,%d7\n"
        "\tor.w (%a3,%d7.w),%d5\n"
        "\tmove.w %d5,(%a1)+\n"
        "\tmove.l -4(%a1),(%a5)+\n"
        "\tmove.w %a6,%d4\n"
        "\tmove.w %d0,%d5\n" /* m[2] */
        "\tor.w %d2,%d5\n"
        "\teor.w %d2,%d5\n"
        "\tand.w %d3,%d5\n"
        "\tmove.w %d0,%d6\n"
        "\tand.w %d1,%d6\n"
        "\tor.w %d3,%d6\n"
        "\teor.w %d3,%d6\n"
        "\tor.w %d6,%d5\n"
        "\tor.w %d4,%d5\n"
        "\tmove.w %d2,%d7\n" /* m[3] */
        "\tor.w %d0,%d7\n"
        "\tmove.w %d3,%d6\n"
        "\tor.w %d1,%d6\n"
        "\teor.w %d1,%d6\n"
        "\tand.w %d7,%d6\n"
        "\tnot.w %d7\n"
        "\tand.w %d1,%d7\n"
        "\tor.w %d3,%d7\n"
        "\teor.w %d3,%d7\n"
        "\tor.w %d6,%d7\n"
        "\tor.w %d4,%d7\n"
        "\tmove.w %d5,%d6\n"
        "\tlsr.w #8,%d6\n"
        "\tadd.w %d6,%d6\n"
        "\tmove.w (%a2,%d6.w),%d6\n"
        "\tmove.w %d7,%d4\n"
        "\tlsr.w #8,%d4\n"
        "\tadd.w %d4,%d4\n"
        "\tor.w (%a3,%d4.w),%d6\n"
        "\tmove.w %d6,(%a1)+\n"
        "\tand.w #255,%d5\n"
        "\tadd.w %d5,%d5\n"
        "\tmove.w (%a2,%d5.w),%d5\n"
        "\tand.w #255,%d7\n"
        "\tadd.w %d7,%d7\n"
        "\tor.w (%a3,%d7.w),%d5\n"
        "\tmove.w %d5,(%a1)+\n"
        "\tmove.l -4(%a1),(%a5)+\n"
        "\tbra.w 2b\n");

uint8_t eb_sw_pruefen(void)
{
    static const uint8_t muster[16] = EB_MUSTER_SW;
    uint16_t zelle[EB_ZELLE][EB_EBENEN];
    uint32_t zufall = 1838, ziel[2 * EB_ZELLE];
    uint8_t runde, y, x, e;

    eb_sw_start();
    for (runde = 0; runde < 100; runde++) {
        for (y = 0; y < EB_ZELLE; y++) {
            for (e = 0; e < EB_EBENEN; e++) {
                zufall = zufall * 1103515245UL + 12345;
                /* Manche Zeilen doppelt, damit auch die Tabelle geprüft wird */
                zelle[y][e] = (y & 3) == 3 ? zelle[y - 2][e] : (uint16_t)(zufall >> 16);
            }
        }
        eb_sw_wandeln((const uint16_t (*)[EB_EBENEN])zelle, ziel);
        for (y = 0; y < EB_ZELLE; y++) {
            for (x = 0; x < 16; x++) {
                const uint8_t s = (uint8_t)(15 - x), d = (uint8_t)(30 - 2 * x);
                uint8_t farbe = 0;
                uint8_t ist;

                for (e = 0; e < EB_EBENEN; e++) {
                    farbe = (uint8_t)(farbe | ((zelle[y][e] >> s & 1) << e));
                }
                ist = (uint8_t)((ziel[2 * y] >> (d + 1) & 1) | (ziel[2 * y] >> d & 1) << 1
                                | (ziel[2 * y + 1] >> (d + 1) & 1) << 2 | (ziel[2 * y + 1] >> d & 1) << 3);
                if (ist != muster[farbe]) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

/* --- Karte --- */

/* Wie in leinwand_st.c, eine Zelle weiter rechts sind aber nur 4 Byte */
static uint16_t lage(int16_t zelle_x, int16_t zeile)
{
    uint32_t a = (uint32_t)((uint16_t)zeile % RING_ZEILEN) * (2 * RING_ZEILE) + (uint16_t)(zelle_x * 4);

    return (uint16_t)(a >= RING_GROESSE ? a - RING_GROESSE : a);
}

static inline uint16_t weiter(uint16_t a)
{
    a = (uint16_t)(a + RING_ZEILE);
    return a >= RING_GROESSE ? (uint16_t)(a - RING_GROESSE) : a;
}

void eb_sw_block_setzen(uint8_t *ring, int16_t x, int16_t y, const uint32_t *q)
{
    uint16_t a = lage(x, (int16_t)(y * EB_ZELLE));
    uint8_t i;

    if (a < RING_GROESSE - 2 * EB_ZELLE * RING_ZEILE) {
        doppelwort *z = (doppelwort *)(void *)(ring + a);

#pragma GCC unroll 32
        for (i = 0; i < 2 * EB_ZELLE; i++) {
            z[i * (RING_ZEILE / 4)] = *q++;
        }
        return;
    }
    for (i = 0; i < 2 * EB_ZELLE; i++) {
        *(doppelwort *)(void *)(ring + a) = *q++;
        a = weiter(a);
    }
}

/* Feine Zeilen von 80 Byte aus dem Ring, dort sind es 88 je Zeile */
static void __attribute__((noinline)) zeilen_kopieren(uint8_t *ziel, const uint8_t *quelle,
                                                      uint16_t zeilen)
{
    register uint8_t *a1 __asm__("a1") = ziel;
    register const uint8_t *a0 __asm__("a0") = quelle;
    register uint16_t d0 __asm__("d0") = (uint16_t)(zeilen - 1);

    __asm__ volatile("movem.l %%d2-%%d7/%%a2-%%a4,-(%%sp)\n"
                     "1:\n\t"
                     "movem.l (%0)+,%%d1-%%d7/%%a2-%%a4\n\t"
                     "movem.l %%d1-%%d7/%%a2-%%a4,(%1)\n\t"
                     "movem.l (%0)+,%%d1-%%d7/%%a2-%%a4\n\t"
                     "movem.l %%d1-%%d7/%%a2-%%a4,40(%1)\n\t"
                     "addq.l #8,%0\n\t"
                     "lea 80(%1),%1\n\t"
                     "dbra %2,1b\n\t"
                     "movem.l (%%sp)+,%%d2-%%d7/%%a2-%%a4"
                     : "+a"(a0), "+a"(a1), "+d"(d0)
                     :
                     : "d1", "cc", "memory");
}

static void ausschnitt_kopieren(uint8_t *ziel, const uint8_t *ring, uint16_t a)
{
    uint16_t rest = 2 * KARTE_ZEILEN;

    while (rest > 0) {
        uint16_t zeilen = 1;

        if (a <= RING_GROESSE - ZEILE) {
            /* So viele Zeilen passen vollständig vor das Ende des Rings */
            zeilen = (uint16_t)((RING_GROESSE - ZEILE - a) / RING_ZEILE + 1);
            zeilen = zeilen > rest ? rest : zeilen;
            zeilen_kopieren(ziel, ring + a, zeilen);
        } else {
            const uint16_t vorn = (uint16_t)(RING_GROESSE - a);
            uint16_t i;

            for (i = 0; i < ZEILE; i = (uint16_t)(i + 4)) {
                *(doppelwort *)(void *)(ziel + i) =
                    *(const doppelwort *)(const void *)(ring + (i < vorn ? a + i : i - vorn));
            }
        }
        ziel += zeilen * (uint16_t)ZEILE;
        rest = (uint16_t)(rest - zeilen);
        {
            const uint32_t n = (uint32_t)a + zeilen * (uint16_t)RING_ZEILE;

            a = (uint16_t)(n >= RING_GROESSE ? n - RING_GROESSE : n);
        }
    }
}

void eb_sw_karte(uint8_t *schirm, const uint8_t *ring, int16_t zelle_x, int16_t karte_y, int16_t von,
                 int16_t bis, int16_t oben, int16_t unten)
{
    if (von == 0 && bis == GRUPPEN && unten - oben == KARTE_ZEILEN) {
        ausschnitt_kopieren(schirm + EB_LEISTE_HOEHE * 2 * ZEILE, ring, lage(zelle_x, karte_y));
        return;
    }
    for (; von < bis; von++) {
        doppelwort *z = stelle(schirm, (uint16_t)oben, von);
        uint16_t a = lage((int16_t)(zelle_x + von), (int16_t)(karte_y + oben - EB_LEISTE_HOEHE));
        int16_t i;

        for (i = (int16_t)(2 * (unten - oben)); i > 0; i--) {
            *z = *(const doppelwort *)(const void *)(ring + a);
            z += ZEILE / 4;
            a = weiter(a);
        }
    }
}

/* --- Deckbild --- */

void eb_sw_decke(uint8_t *schirm, const uint8_t *deckbild, eb_rechteck r)
{
    const int16_t von = (int16_t)(r.links >> 4);
    const int16_t bis = (int16_t)((r.rechts - 1) >> 4);
    const uint32_t vorn = 0xFFFFFFFFUL >> (2 * (r.links & 15));
    const uint32_t hinten = 0xFFFFFFFFUL << (30 - 2 * ((r.rechts - 1) & 15));
    int16_t spalte, i;

    for (spalte = von; spalte <= bis; spalte++) {
        const uint32_t m = (spalte == von ? vorn : 0xFFFFFFFFUL) & (spalte == bis ? hinten : 0xFFFFFFFFUL);
        doppelwort *z = stelle(schirm, (uint16_t)r.oben, spalte);
        const doppelwort *q = (const doppelwort *)(const void *)(deckbild + ((uint8_t *)z - schirm));

        if (m == 0xFFFFFFFFUL) {
            for (i = (int16_t)(2 * (r.unten - r.oben)); i > 0; i--) {
                *z = *q;
                z += ZEILE / 4;
                q += ZEILE / 4;
            }
        } else {
            for (i = (int16_t)(2 * (r.unten - r.oben)); i > 0; i--) {
                *z = (*z & ~m) | (*q & m);
                z += ZEILE / 4;
                q += ZEILE / 4;
            }
        }
    }
}

/* --- Züge und Mauszeiger --- */

/* 32 feine Punkte an beliebiger Stelle: links und rechts der Grenze zweier Gruppen */
static inline void einsetzen(doppelwort *z, uint32_t m, uint32_t w, uint8_t versatz, uint8_t links,
                             uint8_t rechts)
{
    if (links) {
        z[0] = (z[0] & ~(m >> versatz)) | (w >> versatz);
    }
    if (rechts && versatz != 0) {
        const uint8_t zurueck = (uint8_t)(32 - versatz);

        z[1] = (z[1] & ~(m << zurueck)) | (w << zurueck);
    }
}

void eb_sw_fahrzeug(uint8_t *schirm, const eb_fahrzeugbild *b, int16_t x, int16_t oben,
                    uint8_t erste, uint8_t zeilen)
{
    const int16_t gruppe = (int16_t)((x + 16) >> 4) - 1;
    const uint8_t versatz = (uint8_t)(2 * (x & 15));
    const uint8_t links = (uint8_t)(gruppe >= 0);
    const uint8_t rechts = (uint8_t)(gruppe < GRUPPEN - 1);
    doppelwort *z = stelle(schirm, (uint16_t)oben, gruppe);
    const uint16_t *maske = &b->maske[erste];
    const doppelwort *p = (const doppelwort *)(const void *)b->punkte[erste];

    for (; zeilen > 0; zeilen--, p += 2, z += 2 * ZEILE / 4) {
        const uint16_t grob = *maske++;

        if (grob != 0) {
            const uint32_t m = doppelt(grob);

            einsetzen(z, m, p[0] & m, versatz, links, rechts);
            einsetzen(z + ZEILE / 4, m, p[1] & m, versatz, links, rechts);
        }
    }
}

void eb_sw_zeiger(uint8_t *schirm, const uint16_t *innen, const uint16_t *rand, int16_t links,
                  int16_t oben)
{
    const int16_t gruppe = (int16_t)((links + 16) >> 4) - 1;
    const uint8_t versatz = (uint8_t)(2 * (links & 15));
    uint8_t i;

    for (i = 0; i < EB_ZEIGER_SEITE; i++) {
        const int16_t y = (int16_t)(oben + i);

        if (y >= 0 && y < EB_BILD_HOEHE) {
            const uint32_t deckt = doppelt((uint16_t)(innen[i] | rand[i]));
            const uint32_t schwarz = doppelt((uint16_t)(rand[i] & ~innen[i]));
            doppelwort *z = stelle(schirm, (uint16_t)y, gruppe);

            einsetzen(z, deckt, schwarz, versatz, gruppe >= 0, gruppe < GRUPPEN - 1);
            einsetzen(z + ZEILE / 4, deckt, schwarz, versatz, gruppe >= 0, gruppe < GRUPPEN - 1);
        }
    }
}

/* Statt der Farbe das Muster an dieser Stelle, zum Vergleichen reicht das */
uint8_t eb_sw_punkt(const uint8_t *schirm, int16_t x, int16_t y)
{
    const doppelwort *w = (const doppelwort *)(const void *)(schirm + (uint16_t)y * (uint16_t)(2 * ZEILE))
                        + (x >> 4);
    const uint8_t rueckt = (uint8_t)(30 - 2 * (x & 15));

    return (uint8_t)((w[0] >> rueckt & 3) | (w[ZEILE / 4] >> rueckt & 3) << 2);
}

/* --- Zeichnen --- */

void eb_sw_spalte(uint8_t *bild, uint16_t gruppe, uint16_t y, uint16_t maske, uint16_t zeilen,
                  uint8_t farbe)
{
    static const uint8_t muster[16] = EB_MUSTER_SW;
    const uint8_t p = muster[farbe];
    const uint32_t m = maske == 0xFFFFU ? 0xFFFFFFFFUL : doppelt(maske);
    const uint32_t oben = ((p & 1 ? 0xAAAAAAAAUL : 0) | (p & 2 ? 0x55555555UL : 0)) & m;
    const uint32_t unten = ((p & 4 ? 0xAAAAAAAAUL : 0) | (p & 8 ? 0x55555555UL : 0)) & m;
    doppelwort *z = stelle(bild, y, (int16_t)gruppe);

    if (maske == 0xFFFFU) {
        for (; zeilen > 0; zeilen--) {
            z[0] = oben;
            z[ZEILE / 4] = unten;
            z += 2 * ZEILE / 4;
        }
        return;
    }
    for (; zeilen > 0; zeilen--) {
        z[0] = (z[0] & ~m) | oben;
        z[ZEILE / 4] = (z[ZEILE / 4] & ~m) | unten;
        z += 2 * ZEILE / 4;
    }
}

void eb_sw_schrift(uint8_t *bild, uint16_t y, uint16_t gruppe, const uint16_t *zeile, uint16_t anzahl,
                   uint8_t farbe)
{
    static const uint8_t muster[16] = EB_MUSTER_SW;
    const uint8_t p = muster[eb_textfarbe_sw(farbe)];
    const uint32_t oben = (p & 1 ? 0xAAAAAAAAUL : 0) | (p & 2 ? 0x55555555UL : 0);
    const uint32_t unten = (p & 4 ? 0xAAAAAAAAUL : 0) | (p & 8 ? 0x55555555UL : 0);
    doppelwort *z = stelle(bild, y, (int16_t)gruppe);

    for (; anzahl > 0; anzahl--, z++) {
        const uint16_t grob = *zeile++;

        if (grob != 0) {
            const uint32_t m = doppelt(grob);

            z[0] = (z[0] & ~m) | (oben & m);
            z[ZEILE / 4] = (z[ZEILE / 4] & ~m) | (unten & m);
        }
    }
}

void eb_sw_worte(uint8_t *bild, int16_t y, int16_t von, int16_t bis, uint16_t (*worte)[1 + EB_EBENEN])
{
    doppelwort *z = stelle(bild, (uint16_t)y, von);

    for (; von <= bis; von++, worte++, z++) {
        const uint16_t grob = (*worte)[0];

        if (grob != 0) {
            const uint32_t m = doppelt(grob);
            uint16_t e[4];

            eb_muster_sw_worte(&(*worte)[1], e);
            z[0] = (z[0] & ~m) | (mischen(e[0], e[1]) & m);
            z[ZEILE / 4] = (z[ZEILE / 4] & ~m) | (mischen(e[2], e[3]) & m);
        }
    }
}
