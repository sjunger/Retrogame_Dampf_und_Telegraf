/* Atari ST: Ring, Deckbild und Bildschirme. Kopiert wird alles vom Prozessor. Am
   Schwarzweiß-Monitor (eb_einfarbig) übernimmt leinwand_sw.c. */
#include "leinwand.h"

#include <mint/osbind.h>
#include <string.h>

#include "eb_zeiger.h"
#include "gelaende.h"
#include "leinwand_sw.h"
#include "system.h"

#define RING_BYTES 176 /* je Zeile: 22 Zellen, sichtbar sind 20 */
#define RING_ZEILEN 192
#define RING_GROESSE ((uint16_t)33792)
#define SICHTBAR_X (EB_BILD_BREITE / EB_ZELLE)
#define KARTE_ZEILEN (EB_BILD_HOEHE - 2 * EB_LEISTE_HOEHE)
#define SCHIRM_BYTES EB_BILD_ZEILE
#define BILD_LANG (EB_BILD_HOEHE * SCHIRM_BYTES / 4)

typedef uint32_t __attribute__((may_alias)) doppelwort;

/* Hintereinander, damit sie sich zusammen ausleihen lassen */
static struct {
    uint32_t ring[RING_GROESSE / 4];
    uint32_t deckbild[BILD_LANG];
} karte;
#define ring ((uint8_t *)karte.ring)
#define deckbild karte.deckbild
static uint32_t bildspeicher[2 * BILD_LANG + 64]; /* 256 Byte Reserve zum Ausrichten */
static uint8_t *schirme[2];
static uint32_t inhalt[EB_ZELLE][EB_EBENEN / 2]; /* eine Zelle */

static uint32_t kacheln_sw[EB_KACHELN_FERTIG][2 * EB_ZELLE]; /* aus gelaende.h, als Muster */

uint8_t eb_leinwand_start(void)
{
    uint8_t i;

    eb_einfarbig = Getrez() == 2;
    if (eb_einfarbig) {
        eb_sw_start();
        for (i = 0; i < EB_KACHELN_FERTIG; i++) {
            eb_sw_wandeln(eb_gelaende_fertig(i), kacheln_sw[i]);
        }
    }
    schirme[0] = (uint8_t *)(((uint32_t)bildspeicher + 255) & ~(uint32_t)255);
    schirme[1] = schirme[0] + 4 * BILD_LANG;
    return 1;
}

uint32_t eb_leinwand_speicher(void)
{
    return (uint32_t)(sizeof(karte) + sizeof(bildspeicher));
}

uint8_t *eb_leinwand_schirm(uint8_t nr)
{
    return schirme[nr];
}

uint8_t *eb_leinwand_deckbild(void)
{
    return (uint8_t *)deckbild;
}

uint8_t *eb_leinwand_puffer(uint16_t *groesse)
{
    *groesse = 65024; /* ganze Sektoren */
    return (uint8_t *)&karte;
}

static uint32_t gezeigt_bei;
static uint8_t wartet; /* noch nicht zu sehen */

void eb_leinwand_zeigen(uint8_t nr)
{
    eb_system_bildschirm(schirme[nr]);
    gezeigt_bei = eb_system_bild(); /* erst danach: lieber ein Bild zu lange warten */
    wartet = 1;
}

void eb_leinwand_bereit(void)
{
    while (wartet && eb_system_bild() == gezeigt_bei) {
    }
    wartet = 0;
}

uint8_t eb_leinwand_punkt(const uint8_t *schirm, int16_t x, int16_t y)
{
    const uint16_t *w = (const uint16_t *)(const void *)(schirm + (uint16_t)y * (uint16_t)SCHIRM_BYTES)
                      + 4 * (x >> 4);
    const uint8_t stelle = (uint8_t)(15 - (x & 15));

    if (eb_einfarbig) {
        return eb_sw_punkt(schirm, x, y);
    }

    return (uint8_t)(((w[0] >> stelle) & 1) | (((w[1] >> stelle) & 1) << 1)
                     | (((w[2] >> stelle) & 1) << 2) | (((w[3] >> stelle) & 1) << 3));
}

void eb_leinwand_rand_leeren(uint8_t *schirm)
{
    (void)schirm; /* hier ist alles zu sehen */
}

/* --- Karte --- */

uint16_t (*eb_leinwand_zelle(void))[EB_EBENEN]
{
    return (uint16_t (*)[EB_EBENEN])(void *)inhalt;
}

/* Lage im Ring. Eine Zelle weiter rechts sind 8 Byte mehr, das Ende einer Zeile
   geht nahtlos in die nächste über. */
static uint16_t lage(int16_t zelle_x, int16_t zeile)
{
    uint32_t a = (uint32_t)((uint16_t)zeile % RING_ZEILEN) * RING_BYTES + (uint16_t)(zelle_x * 8);

    return (uint16_t)(a >= RING_GROESSE ? a - RING_GROESSE : a);
}

static void block_setzen(int16_t x, int16_t y, const doppelwort *q)
{
    doppelwort *z;
    uint16_t a = lage(x, (int16_t)(y * EB_ZELLE));
    uint8_t i;

    if (a <= RING_GROESSE - EB_ZELLE * RING_BYTES) {
        z = (doppelwort *)(void *)(ring + a);
#pragma GCC unroll 16
        for (i = 0; i < EB_ZELLE; i++) {
            z[i * (RING_BYTES / 4)] = *q++;
            z[i * (RING_BYTES / 4) + 1] = *q++;
        }
        return;
    }
    for (i = 0; i < EB_ZELLE; i++) {
        z = (doppelwort *)(void *)(ring + a);

        z[0] = *q++;
        z[1] = *q++;
        a = (uint16_t)(a + RING_BYTES);
        if (a >= RING_GROESSE) {
            a = (uint16_t)(a - RING_GROESSE);
        }
    }
}

void eb_leinwand_zelle_setzen(int16_t x, int16_t y)
{
    if (eb_einfarbig) {
        uint32_t muster[2 * EB_ZELLE];

        eb_sw_wandeln((const uint16_t (*)[EB_EBENEN])(const void *)inhalt, muster);
        eb_sw_block_setzen(ring, x, y, muster);
        return;
    }
    block_setzen(x, y, (const doppelwort *)inhalt[0]);
}

void eb_leinwand_kachel_setzen(int16_t x, int16_t y, uint8_t kachel)
{
    if (eb_einfarbig) {
        eb_sw_block_setzen(ring, x, y, kacheln_sw[kachel]);
        return;
    }
    block_setzen(x, y, (const doppelwort *)(const void *)eb_gelaende_fertig(kachel));
}

/* Kopiert Zeilen von 160 Byte aus dem Ring (176 Byte je Zeile) */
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
                     "movem.l (%0)+,%%d1-%%d7/%%a2-%%a4\n\t"
                     "movem.l %%d1-%%d7/%%a2-%%a4,80(%1)\n\t"
                     "movem.l (%0)+,%%d1-%%d7/%%a2-%%a4\n\t"
                     "movem.l %%d1-%%d7/%%a2-%%a4,120(%1)\n\t"
                     "lea 16(%0),%0\n\t"
                     "lea 160(%1),%1\n\t"
                     "dbra %2,1b\n\t"
                     "movem.l (%%sp)+,%%d2-%%d7/%%a2-%%a4"
                     : "+a"(a0), "+a"(a1), "+d"(d0)
                     :
                     : "d1", "cc", "memory");
}

static void ausschnitt_kopieren(uint8_t *ziel, int16_t zelle_x, int16_t karte_y)
{
    uint16_t a = lage(zelle_x, karte_y);
    uint16_t rest = KARTE_ZEILEN;

    while (rest > 0) {
        /* So viele Zeilen passen vollständig vor das Ende des Rings */
        uint16_t zeilen = a <= RING_GROESSE - SCHIRM_BYTES
                              ? (uint16_t)((RING_GROESSE - SCHIRM_BYTES - a) / RING_BYTES + 1) : 0;

        if (zeilen > rest) {
            zeilen = rest;
        }
        if (zeilen > 0) {
            zeilen_kopieren(ziel, ring + a, zeilen);
            a = (uint16_t)(a + zeilen * (uint16_t)RING_BYTES);
        } else {
            const uint16_t vorn = (uint16_t)(RING_GROESSE - a);

            zeilen = 1;
            memcpy(ziel, ring + a, vorn);
            memcpy(ziel + vorn, ring, (size_t)(SCHIRM_BYTES - vorn));
            a = (uint16_t)(a + RING_BYTES);
        }
        ziel += zeilen * (uint16_t)SCHIRM_BYTES;
        rest = (uint16_t)(rest - zeilen);
        if (a >= RING_GROESSE) {
            a = (uint16_t)(a - RING_GROESSE);
        }
    }
}

/* Eine Spalte von 16 Punkten aus dem Ring. oben und zeilen müssen auf der Karte
   liegen */
static void spalte_holen(uint8_t *schirm, int16_t zelle_x, int16_t karte_y, int16_t gruppe,
                         int16_t oben, int16_t zeilen)
{
    doppelwort *z = (doppelwort *)(void *)(schirm + (uint16_t)oben * (uint16_t)SCHIRM_BYTES)
                  + 2 * gruppe;
    uint16_t a = lage((int16_t)(zelle_x + gruppe), (int16_t)(karte_y + oben - EB_LEISTE_HOEHE));

    for (; zeilen > 0; zeilen--) {
        const doppelwort *q = (const doppelwort *)(const void *)(ring + a);

        z[0] = q[0];
        z[1] = q[1];
        z += SCHIRM_BYTES / 4;
        a = (uint16_t)(a + RING_BYTES);
        if (a >= RING_GROESSE) {
            a = (uint16_t)(a - RING_GROESSE);
        }
    }
}

void eb_leinwand_karte(uint8_t *schirm, int16_t karte_x, int16_t karte_y, int16_t von, int16_t bis,
                       int16_t oben, int16_t unten)
{
    karte_x = (int16_t)(karte_x >> 4);
    if (eb_einfarbig) {
        eb_sw_karte(schirm, ring, karte_x, karte_y, von, bis, oben, unten);
        return;
    }
    if (von == 0 && bis == SICHTBAR_X && unten - oben == KARTE_ZEILEN) {
        ausschnitt_kopieren(schirm + EB_LEISTE_HOEHE * SCHIRM_BYTES, karte_x, karte_y);
        return;
    }
    for (; von < bis; von++) {
        spalte_holen(schirm, karte_x, karte_y, von, oben, (int16_t)(unten - oben));
    }
}

/* --- Deckbild --- */

const char *eb_leinwand_titelbild(void)
{
    return eb_einfarbig ? "TITEL_SW.BLD" : "TITEL.BLD";
}

void eb_leinwand_bild(uint8_t *ziel, const uint8_t *daten)
{
    /* Beides liegt in demselben geliehenen Speicher, überschneidet sich aber nicht */
    memcpy(ziel, daten, (size_t)EB_BILD_HOEHE * SCHIRM_BYTES);
}

/* Kopiert ein Rechteck aus dem Deckbild an dieselbe Stelle */
void eb_leinwand_decke(uint8_t *schirm, eb_rechteck r)
{
    const int16_t links = r.links;
    const int16_t oben = r.oben;
    const int16_t rechts = r.rechts;
    const int16_t unten = r.unten;
    const int16_t von = (int16_t)(links >> 4);
    const int16_t bis = (int16_t)((rechts - 1) >> 4);
    const uint16_t vorn = (uint16_t)(0xFFFFU >> (links & 15));
    const uint16_t hinten = (uint16_t)(0xFFFFU << (15 - ((rechts - 1) & 15)));
    const uint16_t anfang = (uint16_t)((uint16_t)oben * (uint16_t)SCHIRM_BYTES + 8 * von);
    int16_t spalte, zeile;

    if (eb_einfarbig) {
        eb_sw_decke(schirm, (const uint8_t *)deckbild, r);
        return;
    }
    for (spalte = von; spalte <= bis; spalte++) {
        const uint16_t maske = (uint16_t)((spalte == von ? vorn : 0xFFFFU)
                                          & (spalte == bis ? hinten : 0xFFFFU));
        const uint16_t weiter = (uint16_t)(anfang + 8 * (spalte - von));
        const doppelwort *q = (const doppelwort *)(const void *)((const uint8_t *)deckbild + weiter);
        doppelwort *z = (doppelwort *)(void *)(schirm + weiter);

        if (maske == 0xFFFFU) {
            for (zeile = (int16_t)(unten - oben); zeile > 0; zeile--) {
                z[0] = q[0];
                z[1] = q[1];
                z += SCHIRM_BYTES / 4;
                q += SCHIRM_BYTES / 4;
            }
        } else {
            const uint32_t m = ((uint32_t)maske << 16) | maske;

            for (zeile = (int16_t)(unten - oben); zeile > 0; zeile--) {
                z[0] = (z[0] & ~m) | (q[0] & m);
                z[1] = (z[1] & ~m) | (q[1] & m);
                z += SCHIRM_BYTES / 4;
                q += SCHIRM_BYTES / 4;
            }
        }
    }
}

/* --- Züge --- */

static eb_fahrzeugbild fahrzeugbilder[EB_FAHRZEUGBILDER + 1];

void eb_leinwand_fahrzeugbild(uint8_t nr, const eb_fahrzeugbild *b)
{
    fahrzeugbilder[nr] = *b;
    if (eb_einfarbig) { /* braucht genauso viel Platz */
        eb_sw_wandeln(b->punkte, (uint32_t *)(void *)fahrzeugbilder[nr].punkte);
    }
}

void eb_leinwand_fahrzeug(uint8_t *schirm, const eb_fahrzeug *f, int16_t oben, uint8_t erste,
                          uint8_t zeilen)
{
    const eb_fahrzeugbild *b = &fahrzeugbilder[f->bild];
    const int16_t gruppe = (int16_t)((f->x + 16) >> 4) - 1;
    const uint8_t versatz = (uint8_t)(f->x & 15);
    const uint8_t links = (uint8_t)(gruppe >= 0);
    const uint8_t rechts = (uint8_t)(gruppe < SICHTBAR_X - 1);
    uint16_t *z = (uint16_t *)(void *)(schirm + (uint16_t)oben * (uint16_t)SCHIRM_BYTES) + 4 * gruppe;
    const uint16_t *maske = &b->maske[erste];
    const uint16_t *p = b->punkte[erste];

    if (eb_einfarbig) {
        eb_sw_fahrzeug(schirm, b, f->x, oben, erste, zeilen);
        return;
    }
    for (; zeilen > 0; zeilen--) {
        const uint32_t m = ~(((uint32_t)*maske++ << 16) >> versatz);
        const uint16_t ml = (uint16_t)(m >> 16);
        const uint16_t mr = (uint16_t)m;
        uint8_t e;

        for (e = 0; e < EB_EBENEN; e++) {
            const uint32_t w = ((uint32_t)*p++ << 16) >> versatz;

            if (links) {
                z[e] = (uint16_t)((z[e] & ml) | (uint16_t)(w >> 16));
            }
            if (rechts) {
                z[e + 4] = (uint16_t)((z[e + 4] & mr) | (uint16_t)w);
            }
        }
        z += SCHIRM_BYTES / 2;
    }
}

/* --- Mauszeiger --- */

eb_rechteck eb_leinwand_zeiger(uint8_t *schirm, const eb_ansicht *a)
{
    const eb_zeiger *zeiger = a->zieht ? &eb_zeiger_ziehen : &eb_zeiger_pfeil;
    const int16_t links = (int16_t)(a->maus_x - zeiger->punkt_x);
    const int16_t oben = (int16_t)(a->maus_y - zeiger->punkt_y);
    const uint8_t versatz = (uint8_t)(links & 15);
    eb_rechteck r;
    uint8_t i, teil;

    if (eb_einfarbig) {
        eb_sw_zeiger(schirm, zeiger->innen, zeiger->rand, links, oben);
    }
    for (i = 0; i < EB_ZEIGER_SEITE && !eb_einfarbig; i++) {
        const int16_t y = (int16_t)(oben + i);
        uint32_t hell = ((uint32_t)zeiger->innen[i] << 16) >> versatz;
        uint32_t deckt = ((uint32_t)(zeiger->innen[i] | zeiger->rand[i]) << 16) >> versatz;
        int16_t gruppe = (int16_t)(links >> 4);

        if (y < 0 || y >= EB_BILD_HOEHE) {
            continue;
        }
        for (teil = 0; teil < 2; teil++, gruppe++) {
            if (gruppe >= 0 && gruppe < SICHTBAR_X) {
                doppelwort *z = (doppelwort *)(void *)(schirm + (uint16_t)y * (uint16_t)SCHIRM_BYTES)
                              + 2 * gruppe;
                /* Rand ist Farbe 0, innen Farbe 15: für alle Bitplanes gleich */
                const uint32_t h = (hell & 0xFFFF0000UL) | (hell >> 16);
                const uint32_t d = ~((deckt & 0xFFFF0000UL) | (deckt >> 16));

                z[0] = (z[0] & d) | h;
                z[1] = (z[1] & d) | h;
            }
            hell <<= 16;
            deckt <<= 16;
        }
    }
    r.links = links;
    r.oben = oben;
    r.rechts = (int16_t)(links + EB_ZEIGER_SEITE);
    r.unten = (int16_t)(oben + EB_ZEIGER_SEITE);
    return r;
}
