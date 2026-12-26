/* Zeichenfunktionen für Leisten und Fenster auf dem Atari ST */
#include "eb_schrift.h"
#include "eb_zeichnen.h"
#include "leinwand.h"
#include "leinwand_sw.h"

/* Je 16 Punkte stehen vier Worte hintereinander, eins je Bitplane. Zwei
   Bitplanes werden hier immer zusammen als ein 32-Bit-Wert bearbeitet. */
#define GRUPPEN 20                /* 16-Punkte-Gruppen je Zeile */
#define ZEILE_LANG (GRUPPEN * 2)  /* 32-Bit-Werte je Zeile */

static uint32_t *ziel_punkte; /* hier zeichnen eb_zeichne_flaeche und eb_zeichne_text */
static eb_rechteck umriss;

/* --- Zeichenfunktionen --- */

/* Die vier Bitplanes einer Farbe, je zwei in einem 32-Bit-Wert */
static uint32_t farbe_vorn(uint8_t farbe)
{
    return ((farbe & 1) != 0 ? 0xFFFF0000UL : 0) | ((farbe & 2) != 0 ? 0xFFFFUL : 0);
}

static uint32_t farbe_hinten(uint8_t farbe)
{
    return farbe_vorn((uint8_t)(farbe >> 2));
}

/* Setzt in einer Spalte von 16 Punkten Breite die Punkte der Maske */
static void spalte_fuellen(uint32_t *ziel, uint16_t maske, uint16_t zeilen, uint32_t vorn,
                           uint32_t hinten)
{
    const uint32_t m = ((uint32_t)maske << 16) | maske;

    if (maske == 0xFFFF) {
        for (; zeilen > 0; zeilen--) {
            ziel[0] = vorn;
            ziel[1] = hinten;
            ziel += ZEILE_LANG;
        }
        return;
    }
    vorn &= m;
    hinten &= m;
    for (; zeilen > 0; zeilen--) {
        ziel[0] = (ziel[0] & ~m) | vorn;
        ziel[1] = (ziel[1] & ~m) | hinten;
        ziel += ZEILE_LANG;
    }
}

/* Merkt sich, welcher Teil des Bildes bemalt ist */
static void umriss_erweitern(int16_t links, int16_t oben, int16_t rechts, int16_t unten)
{
    umriss.links = links < umriss.links ? links : umriss.links;
    umriss.oben = oben < umriss.oben ? oben : umriss.oben;
    umriss.rechts = rechts > umriss.rechts ? rechts : umriss.rechts;
    umriss.unten = unten > umriss.unten ? unten : umriss.unten;
}

void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    const uint32_t vorn = farbe_vorn(eb_farbe_16(farbe));
    const uint32_t hinten = farbe_hinten(eb_farbe_16(farbe));
    int16_t rechts = (int16_t)(x + breite - 1);
    uint16_t von, bis, maske;
    uint32_t *ziel;

    if (x < 0) {
        x = 0;
    }
    if (rechts >= EB_BILD_BREITE) {
        rechts = EB_BILD_BREITE - 1;
    }
    if (y < 0) {
        hoehe = (int16_t)(hoehe + y);
        y = 0;
    }
    if (hoehe > EB_BILD_HOEHE - y) {
        hoehe = (int16_t)(EB_BILD_HOEHE - y);
    }
    if (rechts < x || hoehe <= 0) {
        return;
    }
    umriss_erweitern(x, y, (int16_t)(rechts + 1), (int16_t)(y + hoehe));
    von = (uint16_t)x >> 4;
    bis = (uint16_t)rechts >> 4;
    maske = (uint16_t)(0xFFFFU >> (x & 15));
    ziel = ziel_punkte + (uint16_t)y * (uint16_t)ZEILE_LANG + 2 * von;
    for (; von <= bis; von++) {
        if (von == bis) {
            maske &= (uint16_t)(0xFFFFU << (15 - (rechts & 15)));
        }
        if (eb_einfarbig) {
            eb_sw_spalte((uint8_t *)ziel_punkte, von, (uint16_t)y, maske, (uint16_t)hoehe,
                         eb_farbe_16(farbe));
            maske = 0xFFFF;
            continue;
        }
        spalte_fuellen(ziel, maske, (uint16_t)hoehe, vorn, hinten);
        maske = 0xFFFF;
        ziel += 2;
    }
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    /* Zuerst alle Zeichen in ein einfarbiges Muster, dann in die Bitplanes. Das
       Muster ist zwischen den Aufrufen leer. */
    static uint16_t muster[EB_SCHRIFT_HOEHE][GRUPPEN + 1];
    const uint32_t vorn = farbe_vorn(eb_farbe_16(farbe));
    const uint32_t hinten = farbe_hinten(eb_farbe_16(farbe));
    const int16_t links = x;
    const uint16_t von = (uint16_t)x >> 4;
    uint32_t *zeile;
    uint16_t bis, i, r;

    if (x < 0 || y < 0 || y + EB_SCHRIFT_HOEHE > EB_BILD_HOEHE) {
        return;
    }
    for (; *text != 0; text++) {
        const uint8_t nr = (uint8_t)(*text - EB_SCHRIFT_ERSTES);
        const uint8_t *zeichen;
        uint8_t *ziel;
        uint8_t versatz;

        if (*text < EB_SCHRIFT_ERSTES || nr >= EB_SCHRIFT_ANZAHL) {
            continue;
        }
        if (x + eb_schrift_breite[nr] > EB_BILD_BREITE) {
            break;
        }
        zeichen = eb_schrift_muster[nr];
        ziel = (uint8_t *)muster + (x >> 3);
        versatz = (uint8_t)(8 - (x & 7));
        for (r = EB_SCHRIFT_HOEHE; r > 0; r--) {
            const uint8_t punkte = *zeichen++;

            if (punkte != 0) {
                const uint16_t w = (uint16_t)((uint16_t)punkte << versatz);

                ziel[0] |= (uint8_t)(w >> 8);
                ziel[1] |= (uint8_t)w;
            }
            ziel += sizeof(muster[0]);
        }
        x = (int16_t)(x + eb_schrift_breite[nr]);
    }
    /* Ein Zeichen kann breiter gezeichnet sein, als es Platz braucht */
    bis = (uint16_t)((uint16_t)(x + 7) >> 4);
    umriss_erweitern(links, y, x,
                     (int16_t)(y + EB_SCHRIFT_HOEHE));
    zeile = ziel_punkte + (uint16_t)y * (uint16_t)ZEILE_LANG + 2 * von;
    for (r = 0; r < EB_SCHRIFT_HOEHE; r++) {
        uint32_t *ziel = zeile;
        uint16_t *m = &muster[r][von];

        if (eb_einfarbig) {
            eb_sw_schrift((uint8_t *)ziel_punkte, (uint16_t)(y + (int16_t)r), von, m,
                          (uint16_t)((bis < GRUPPEN ? bis + 1 : GRUPPEN) - von), eb_farbe_16(farbe));
        }
        for (i = von; i <= bis && i <= GRUPPEN; i++) {
            if (*m != 0) {
                const uint32_t w = ((uint32_t)*m << 16) | *m;

                if (i < GRUPPEN && !eb_einfarbig) {
                    ziel[0] = (ziel[0] & ~w) | (vorn & w);
                    ziel[1] = (ziel[1] & ~w) | (hinten & w);
                }
                *m = 0;
            }
            m++;
            ziel += 2;
        }
        zeile += ZEILE_LANG;
    }
}

/* --- Schnittstelle --- */

void eb_leinwand_ziel(uint8_t *bild)
{
    ziel_punkte = (uint32_t *)(void *)bild;
    umriss.links = EB_BILD_BREITE;
    umriss.oben = EB_BILD_HOEHE;
    umriss.rechts = 0;
    umriss.unten = 0;
}

eb_rechteck eb_leinwand_umriss(void)
{
    return umriss;
}

void eb_leinwand_worte(int16_t y, int16_t von, int16_t bis, uint16_t (*worte)[1 + EB_EBENEN])
{
    uint16_t *z = (uint16_t *)(void *)(ziel_punkte + (uint16_t)y * (uint16_t)ZEILE_LANG + 2 * von);
    int16_t i;

    if (eb_einfarbig) {
        eb_sw_worte((uint8_t *)ziel_punkte, y, von, bis, worte);
        return;
    }
    for (i = von; i <= bis; i++, worte++) {
        const uint16_t *w = *worte;
        const uint16_t frei = (uint16_t)~*w++;
        uint8_t e;

        for (e = EB_EBENEN; e > 0; e--, z++) {
            *z = (uint16_t)((*z & frei) | *w++);
        }
    }
}
