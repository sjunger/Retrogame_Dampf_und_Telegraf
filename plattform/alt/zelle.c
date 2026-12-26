#include "zelle.h"

#include <string.h>

#include "eb_netz.h"
#include "eb_kacheln.h"
#include "eb_kreuzung.h"
#include "gelaende.h"

/* Darf auf dieselben Bytes zeigen wie andere Typen */
typedef uint32_t __attribute__((may_alias)) doppelwort;

#if EB_EBENEN == 4
uint8_t eb_einfarbig;
#endif

#if EB_EBENEN == 8
static void farben_vorbereiten(void);
#endif

/* Alle Gleise eines Felds in 4 x 4 Punkten, oben links ist das höchste Bit */
static uint16_t gleis_weit[256];

void eb_zelle_start(void)
{
    static const uint16_t je_richtung[8] = {0x4400, 0x2400, 0x0700, 0x0421,
                                            0x0444, 0x0480, 0x0C00, 0x8400};
    uint16_t g;
    uint8_t r;

    for (g = 1; g < 256; g++) {
        for (r = 0; r < 8; r++) {
            if (((g >> r) & 1) != 0) {
                gleis_weit[g] = (uint16_t)(gleis_weit[g] | je_richtung[r]);
            }
        }
    }
#if EB_EBENEN == 8
    farben_vorbereiten();
#endif
    eb_gelaende_start();
}

/* --- Zusammensetzen --- */

#if EB_EBENEN == 8
/* Mit 8 Bitplanes immer zwei auf einmal: Der 68020 im Amiga 1200 liest und schreibt
   32 Bit so schnell wie 16 */
static uint32_t farbebenen[EB_AG_FARBEN][4];

static void farben_vorbereiten(void)
{
    uint16_t f;
    uint8_t e;

    for (f = 0; f < EB_AG_FARBEN; f++) {
        uint16_t *z = (uint16_t *)(void *)farbebenen[f];

        for (e = 0; e < 8; e++) {
            *(volatile uint16_t *)z++ = (uint16_t)(((f >> e) & 1) != 0 ? 0xFFFF : 0);
        }
    }
}

static inline uint32_t doppelt(uint16_t maske)
{
#ifdef __m68k__
    uint32_t m;

    __asm__("move.w %1,%0\n\tswap %0\n\tmove.w %1,%0" : "=&d"(m) : "d"(maske) : "cc");
    return m;
#else
    return (uint32_t)maske << 16 | maske;
#endif
}

static inline void zeile_faerben(uint16_t *worte, uint16_t maske, const uint32_t *f)
{
    doppelwort *z = (doppelwort *)(void *)worte;
    const uint32_t m = doppelt(maske);

    z[0] ^= (z[0] ^ f[0]) & m;
    z[1] ^= (z[1] ^ f[1]) & m;
    z[2] ^= (z[2] ^ f[2]) & m;
    z[3] ^= (z[3] ^ f[3]) & m;
}

void eb_zelle_faerben(uint16_t *worte, uint16_t maske, uint8_t farbe)
{
    zeile_faerben(worte, maske, farbebenen[farbe]);
}

void eb_zelle_stueck(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint16_t nr, int16_t dx, int16_t dy)
{
    const eb_ag_stueck *s = &eb_ag_stuecke[nr];
    const doppelwort *q = (const doppelwort *)(const void *)&eb_ag_worte[s->ab];
    int16_t von = (int16_t)(dy + s->von);
    int16_t zeilen = s->zeilen;
    doppelwort *z;

    if (von < 0) {
        zeilen = (int16_t)(zeilen + von);
        q -= 5 * von;
        von = 0;
    }
    if (zeilen > EB_ZELLE - von) {
        zeilen = (int16_t)(EB_ZELLE - von);
    }
    if (dx <= -EB_ZELLE || dx >= EB_ZELLE || zeilen <= 0) {
        return;
    }
    z = (doppelwort *)(void *)ziel[von];
    if (dx == 0) { /* fast immer */
        for (; zeilen > 0; zeilen--) {
            const uint32_t m = ~*q++;

            z[0] = (z[0] & m) | *q++;
            z[1] = (z[1] & m) | *q++;
            z[2] = (z[2] & m) | *q++;
            z[3] = (z[3] & m) | *q++;
            z += 4;
        }
        return;
    }
    {
        /* Was beim Schieben in die Nachbarhälfte rutscht, fällt weg */
        const uint8_t weit = (uint8_t)(dx > 0 ? dx : -dx);
        const uint32_t gilt = doppelt((uint16_t)(dx > 0 ? 0xFFFFU >> weit : 0xFFFFU << weit));

#define SCHIEBEN(w) ((dx > 0 ? (w) >> weit : (w) << weit) & gilt)
        for (; zeilen > 0; zeilen--, q += 5, z += 4) {
            const uint32_t m = ~SCHIEBEN(q[0]);

            z[0] = (z[0] & m) | SCHIEBEN(q[1]);
            z[1] = (z[1] & m) | SCHIEBEN(q[2]);
            z[2] = (z[2] & m) | SCHIEBEN(q[3]);
            z[3] = (z[3] & m) | SCHIEBEN(q[4]);
        }
#undef SCHIEBEN
    }
}

void eb_zelle_maske(uint16_t ziel[EB_ZELLE][EB_EBENEN], const uint16_t maske[EB_ZELLE], uint8_t farbe)
{
    const uint32_t *f = farbebenen[farbe];
    uint16_t *z = ziel[0];
    uint8_t i;

    for (i = EB_ZELLE; i > 0; i--, z += EB_EBENEN) {
        const uint16_t m = *maske++;

        if (m != 0) {
            zeile_faerben(z, m, f);
        }
    }
}
#else
void eb_zelle_faerben(uint16_t *worte, uint16_t maske, uint8_t farbe)
{
    uint8_t e;

    for (e = 0; e < EB_EBENEN; e++) {
        worte[e] = (uint16_t)(((farbe >> e) & 1) != 0 ? worte[e] | maske
                                                      : worte[e] & (uint16_t)~maske);
    }
}

#ifdef __m68k__
/* Der häufigste Handgriff beim Zusammensetzen: Zeilen aus Maske und Punkten über
   eine Zelle legen. Ein Drittel schneller als das, was der Compiler daraus macht */
#define EBENE_MISCHEN "move.w %%d0,%%d1\n\tand.w (%0),%%d1\n\tor.w (%1)+,%%d1\n\tmove.w %%d1,(%0)+\n\t"
static void zeilen_mischen(uint16_t *z, const uint16_t *q, uint16_t durchgaenge)
{
    __asm__ volatile("1:\tmove.w (%1)+,%%d0\n\tnot.w %%d0\n\t"
                     EBENE_MISCHEN EBENE_MISCHEN EBENE_MISCHEN EBENE_MISCHEN
#if EB_EBENEN == 5
                     EBENE_MISCHEN
#endif
                     "dbra %2,1b"
                     : "+a"(z), "+a"(q), "+d"(durchgaenge) : : "d0", "d1", "cc", "memory");
}
#endif

void eb_zelle_stueck(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint16_t nr, int16_t dx, int16_t dy)
{
    const eb_ag_stueck *s = &eb_ag_stuecke[nr];
    const uint16_t *q = &eb_ag_worte[s->ab];
    int16_t von = (int16_t)(dy + s->von);
    int16_t zeilen = s->zeilen;
    uint16_t *z;
    uint8_t e;

    if (von < 0) {
        zeilen = (int16_t)(zeilen + von);
        for (; von < 0; von++) {
            q += 1 + EB_EBENEN;
        }
    }
    if (zeilen > EB_ZELLE - von) {
        zeilen = (int16_t)(EB_ZELLE - von);
    }
    if (dx <= -EB_ZELLE || dx >= EB_ZELLE) {
        return;
    }
    z = ziel[von];
    if (zeilen <= 0) {
        return;
    }
#ifdef __m68k__
    if (dx == 0) {
        zeilen_mischen(z, q, (uint16_t)(zeilen - 1));
        return;
    }
#endif
    if (dx == 0) { /* fast immer */
        for (; zeilen > 0; zeilen--) {
            const uint16_t m = (uint16_t)~*q++;

#pragma GCC unroll 5
            for (e = 0; e < EB_EBENEN; e++, z++) {
                *z = (uint16_t)((*z & m) | *q++);
            }
        }
        return;
    }
    for (; zeilen > 0; zeilen--) {
        const uint16_t w = *q++;
        const uint16_t m = (uint16_t)~(dx > 0 ? w >> dx : w << -dx);

        for (e = 0; e < EB_EBENEN; e++, z++, q++) {
            *z = (uint16_t)((*z & m) | (uint16_t)(dx > 0 ? *q >> dx : *q << -dx));
        }
    }
}

void eb_zelle_maske(uint16_t ziel[EB_ZELLE][EB_EBENEN], const uint16_t maske[EB_ZELLE], uint8_t farbe)
{
    uint16_t *z = ziel[0];
    uint8_t i;

    for (i = EB_ZELLE; i > 0; i--, z += EB_EBENEN) {
        const uint16_t m = *maske++;

        if (m != 0) {
            eb_zelle_faerben(z, m, farbe);
        }
    }
}

#endif

uint8_t eb_zelle_linien(uint8_t richtungen, uint8_t gleis, uint8_t *linien)
{
    uint8_t da[8];
    uint8_t anzahl = 0, n = 0, versorgt = 0;
    uint8_t i, k, r;

    for (r = 0; richtungen != 0; r++, richtungen = (uint8_t)(richtungen >> 1)) {
        if ((richtungen & 1) != 0) {
            da[anzahl++] = r;
        }
    }
    if (gleis || anzahl == 2) {
        for (i = 0; i < anzahl; i++) {
            for (k = (uint8_t)(i + 1); k < anzahl; k++) {
                const uint8_t nr = eb_ag_bogen[da[i]][da[k]];

                if (nr < (gleis ? EB_AG_GLEISLINIEN : EB_AG_FLUSSLINIEN)) {
                    linien[n++] = nr;
                    versorgt = (uint8_t)(versorgt | (1 << i) | (1 << k));
                }
            }
        }
    }
    for (i = 0; i < anzahl; i++) {
        if (((versorgt >> i) & 1) == 0) {
            linien[n++] = da[i];
        }
    }
    return n;
}

void eb_zelle_linien_klein(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint8_t fx, uint8_t fy, uint8_t art,
                           const uint8_t *linien, uint8_t anzahl, uint8_t breit, uint8_t farbe)
{
    uint16_t *z = ziel[fy << 3];
    uint8_t i, k;

    for (i = 0; i < 8; i++, z += EB_EBENEN) {
        uint8_t m = 0;
        uint16_t wort;

        for (k = 0; k < anzahl; k++) {
            m = (uint8_t)(m | eb_ag_mittel[art][linien[k]][i]);
        }
        if (m != 0) {
            wort = (uint16_t)(m << 8);
            if (breit) {
                wort = (uint16_t)((wort | (wort >> 1) | (wort << 1)) & 0xFF00U);
            }
            eb_zelle_faerben(z, (uint16_t)(wort >> (fx << 3)), farbe);
        }
    }
}

void eb_zelle_strecke(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint8_t stufe, uint8_t fx, uint8_t fy,
                      uint8_t richtungen, uint8_t breit, uint8_t farbe)
{
    uint8_t linien[EB_MAX_LINIEN];
    uint8_t anzahl, i;

    if (stufe == EB_STUFE_WEIT) {
        uint16_t *z = ziel[fy << 2];
        uint16_t muster = gleis_weit[richtungen];

        for (i = 0; i < 4; i++, z += EB_EBENEN) {
            const uint16_t zeile = breit ? 0xF000U : (uint16_t)(muster & 0xF000U);

            if (zeile != 0) {
                eb_zelle_faerben(z, (uint16_t)(zeile >> (fx << 2)), farbe);
            }
            muster = (uint16_t)(muster << 4);
        }
        return;
    }
    anzahl = eb_zelle_linien(richtungen, 1, linien);
    if (stufe == EB_STUFE_HALB) {
        eb_zelle_linien_klein(ziel, fx, fy, EB_LINIE_SCHIENE, linien, anzahl, breit, farbe);
        return;
    }
    for (i = 0; i < anzahl; i++) {
        eb_zelle_maske(ziel, (breit ? eb_ag_bett : eb_ag_mitte)[linien[i]], farbe);
    }
}

/* --- Gleise --- */

static uint8_t schienenfarbe(uint8_t ich, uint8_t firma)
{
    return firma == ich ? EB_AG_F_SCHIENE : eb_farbe_16(EB_FARBE_FIRMA(firma));
}

typedef struct {
    uint8_t linien[EB_MAX_LINIEN];
    uint8_t anzahl;
    uint8_t farbe;
} strecke;

/* Gleise eines Felds, je Firma. Ergebnis: Anzahl Firmen */
static uint8_t strecken(const eb_welt *welt, uint8_t ich, uint16_t feld, strecke *liste)
{
    const uint8_t besitzer = (uint8_t)(welt->karte.besitz[feld] & EB_BIT_BESITZER);
    uint8_t anzahl = 0;
    uint8_t f;

    if (besitzer != EB_KREUZUNG) {
        liste->anzahl = eb_zelle_linien(welt->karte.gleise[feld], 1, liste->linien);
        liste->farbe = schienenfarbe(ich, besitzer == 0 ? ich : (uint8_t)(besitzer - 1));
        return 1;
    }
    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        const uint8_t gleise = eb_kreuzung_gleise(welt, feld, f);

        if (gleise != 0) {
            liste[anzahl].anzahl = eb_zelle_linien(gleise, 1, liste[anzahl].linien);
            liste[anzahl++].farbe = schienenfarbe(ich, f);
        }
    }
    return anzahl;
}

static void ebene_malen(uint16_t ziel[EB_ZELLE][EB_EBENEN], const strecke *liste, uint8_t anzahl,
                        const uint16_t masken[][EB_ZELLE], uint8_t farbe)
{
    uint8_t i;

    for (; anzahl > 0; anzahl--, liste++) {
        for (i = 0; i < liste->anzahl; i++) {
            eb_zelle_maske(ziel, masken[liste->linien[i]], farbe != 255 ? farbe : liste->farbe);
        }
    }
}

#if EB_EBENEN == 8
static void vereinen(uint16_t ziel[EB_ZELLE], const strecke *liste, uint8_t anzahl,
                     const uint16_t masken[][EB_ZELLE])
{
    uint8_t i, k;

    memset(ziel, 0, EB_ZELLE * sizeof(*ziel));
    for (; anzahl > 0; anzahl--, liste++) {
        for (i = 0; i < liste->anzahl; i++) {
            const uint16_t *m = masken[liste->linien[i]];

            for (k = 0; k < EB_ZELLE; k++) {
                ziel[k] |= m[k];
            }
        }
    }
}

/* Wie am Desktop: Schotter mit dunklen Steinen, über Wasser eine Brücke */
static void bettung(const eb_karte *karte, uint16_t feld, const strecke *liste, uint8_t anzahl,
                    uint8_t breit, uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    uint16_t bett[EB_ZELLE], mitte[EB_ZELLE], wasser[EB_ZELLE];
    const uint8_t bruecke = eb_gelaende_wasser(karte, (uint8_t)(feld & 255), (uint8_t)(feld >> 8), wasser);
    uint8_t i;

    vereinen(bett, liste, anzahl, breit ? eb_ag_bett2 : eb_ag_bett);
    eb_zelle_maske(ziel, bett, EB_AG_F_BETT);
    for (i = 0; i < EB_ZELLE; i++) {
        mitte[i] = (uint16_t)(bett[i] & eb_ag_schotter[i]);
    }
    eb_zelle_maske(ziel, mitte, EB_AG_F_SCHOTTER2);
    if (bruecke) {
        vereinen(mitte, liste, anzahl, eb_ag_mitte);
        for (i = 0; i < EB_ZELLE; i++) {
            bett[i] &= wasser[i];
            mitte[i] &= wasser[i];
        }
        eb_zelle_maske(ziel, bett, EB_AG_F_ZIEGEL2);
        eb_zelle_maske(ziel, mitte, EB_AG_F_BRUECKE);
    }
}

#endif

/* Signal am Ende einer Ausweichstelle */
static void signal_zeichnen(uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    uint8_t i;

    for (i = 0; i < 9; i++) {
        eb_zelle_faerben(ziel[i], i < 3 ? 0x003F : 0x0020, EB_FARBE_SCHWARZ);
    }
    eb_zelle_faerben(ziel[1], 0x001E, EB_FARBE_WEISS);
}

static void gleise_nah(const eb_welt *welt, uint8_t ich, uint16_t feld,
                       uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const eb_karte *karte = &welt->karte;
    const uint8_t halt = eb_karte_bahnhof(karte, feld);
    const uint8_t signal = (uint8_t)(!halt && (karte->gelaende[feld] & EB_BIT_AUSWEICHSTELLE) != 0);
    /* Ohne Weiche stammt es aus einem alten Spielstand, das zweite Gleis ist dort
       nur gemalt */
    const uint8_t breit = (uint8_t)(signal && !eb_netz_ist_knoten(karte->gleise[feld], 0));
#if EB_EBENEN != 8
    const uint8_t bruecke = (uint8_t)(eb_karte_art(karte, feld) == EB_FLUSS);
#endif
    strecke liste[EB_MAX_FIRMEN];
    const uint8_t n = strecken(welt, ich, feld, liste);

    if (halt) {
        ebene_malen(ziel, liste, n, eb_ag_kante, EB_AG_F_KANTE);
        ebene_malen(ziel, liste, n, eb_ag_steig, EB_AG_F_STEIG);
    }
#if EB_EBENEN == 8
    bettung(karte, feld, liste, n, breit, ziel);
#else
    ebene_malen(ziel, liste, n, breit ? eb_ag_bett2 : eb_ag_bett,
                bruecke ? EB_AG_F_BRUECKE : EB_AG_F_BETT);
#endif
    ebene_malen(ziel, liste, n, breit ? eb_ag_schwelle2 : eb_ag_schwelle, EB_AG_F_SCHWELLE);
    ebene_malen(ziel, liste, n, breit ? eb_ag_schiene2 : eb_ag_schiene, 255);
    if (signal) {
        signal_zeichnen(ziel);
    }
}

/* Ein schräges Gleis der Nachbarn führt genau über eine Ecke dieses Felds */
static void ecke_nah(const eb_welt *welt, uint8_t ich, uint16_t feld, uint8_t richtung, uint8_t ecke,
                     uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t besitzer = (uint8_t)(welt->karte.besitz[feld] & EB_BIT_BESITZER);
    uint8_t firma = (uint8_t)(besitzer == 0 ? ich : besitzer - 1);

    if (besitzer == EB_KREUZUNG) {
        for (firma = 0; firma < EB_MAX_FIRMEN - 1
                        && ((eb_kreuzung_gleise(welt, feld, firma) >> richtung) & 1) == 0; firma++) {
        }
    }
    eb_zelle_maske(ziel, eb_ag_ecke[EB_ECKE_BETT][ecke], EB_AG_F_BETT);
    eb_zelle_maske(ziel, eb_ag_ecke[EB_ECKE_SCHWELLE][ecke], EB_AG_F_SCHWELLE);
    eb_zelle_maske(ziel, eb_ag_ecke[EB_ECKE_SCHIENE][ecke], schienenfarbe(ich, firma));
}

static void gleise_mittel(const eb_welt *welt, uint8_t ich, uint16_t feld, uint8_t fx, uint8_t fy,
                          uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    strecke liste[EB_MAX_FIRMEN];
    const uint8_t n = strecken(welt, ich, feld, liste);
    uint8_t i;

    for (i = 0; i < n; i++) {
        eb_zelle_linien_klein(ziel, fx, fy, EB_LINIE_BETT, liste[i].linien, liste[i].anzahl, 0,
                              EB_AG_F_BETT);
    }
    for (i = 0; i < n; i++) {
        eb_zelle_linien_klein(ziel, fx, fy, EB_LINIE_SCHIENE, liste[i].linien, liste[i].anzahl, 0,
                              liste[i].farbe);
    }
}

static void gleise_weit(const eb_welt *welt, uint8_t ich, uint16_t feld, uint8_t fx, uint8_t fy,
                        uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t besitzer = (uint8_t)(welt->karte.besitz[feld] & EB_BIT_BESITZER);
    uint8_t f;

    if (besitzer != EB_KREUZUNG) {
        eb_zelle_strecke(ziel, EB_STUFE_WEIT, fx, fy, welt->karte.gleise[feld], 0,
                         schienenfarbe(ich, besitzer == 0 ? ich : (uint8_t)(besitzer - 1)));
        return;
    }
    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        eb_zelle_strecke(ziel, EB_STUFE_WEIT, fx, fy, eb_kreuzung_gleise(welt, feld, f), 0,
                         schienenfarbe(ich, f));
    }
}

/* Mittel und weit: ein helles Quadrat mit dunklem Rand, weit nur der helle Teil */
static void ausweichstelle(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint8_t stufe, uint8_t fx, uint8_t fy)
{
    const uint8_t mittel = (uint8_t)(stufe == EB_STUFE_HALB);
    const uint8_t halb = (uint8_t)(1 + mittel);
    const uint8_t von = (uint8_t)((1 << stufe >> 1) - halb);
    const uint16_t aussen = (uint16_t)((uint16_t)(0xFFFFU << (16 - 2 * halb))
                                       >> ((fx << stufe) + von));
    uint8_t i;

    for (i = 0; i < 2 * halb; i++) {
        uint16_t *z = ziel[(fy << stufe) + von + i];

        eb_zelle_faerben(z, aussen, mittel ? EB_FARBE_SCHWARZ : EB_FARBE_WEISS);
        if (mittel && i > 0 && i < 3) {
            eb_zelle_faerben(z, (uint16_t)((aussen >> 1) & (aussen << 1)), EB_FARBE_WEISS);
        }
    }
}

void eb_zelle_gleise(const eb_welt *welt, uint8_t ich, uint8_t stufe, int16_t x, int16_t y,
                     uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    const uint8_t je_zelle = (uint8_t)(1 << (4 - stufe)); /* Felder je Richtung */
    const uint8_t oben = (uint8_t)(y << (4 - stufe));
    uint16_t feld = (uint16_t)(((uint16_t)oben << 8) | (uint8_t)(x << (4 - stufe)));
    uint8_t fx, fy;

    if (stufe == EB_STUFE_NAH) {
        const uint8_t *g = &welt->karte.gleise[feld];
        const uint8_t darueber = (uint8_t)(oben > 0 ? g[-256] : 0);
        const uint8_t darunter = (uint8_t)(oben + 1 < EB_KARTE_HOEHE ? g[256] : 0);

        if (*g != 0) {
            gleise_nah(welt, ich, feld, ziel);
        }
        if ((darueber & 0x08) != 0) {
            ecke_nah(welt, ich, (uint16_t)(feld - 256), 3, 0, ziel);
        }
        if ((darunter & 0x02) != 0) {
            ecke_nah(welt, ich, (uint16_t)(feld + 256), 1, 1, ziel);
        }
        if ((darunter & 0x80) != 0) {
            ecke_nah(welt, ich, (uint16_t)(feld + 256), 7, 2, ziel);
        }
        if ((darueber & 0x20) != 0) {
            ecke_nah(welt, ich, (uint16_t)(feld - 256), 5, 3, ziel);
        }
        return;
    }
    for (fy = 0; fy < je_zelle; fy++, feld = (uint16_t)(feld + 256)) {
        const uint8_t *gleise = &welt->karte.gleise[feld];

        if (stufe == EB_STUFE_WEIT ? *(const doppelwort *)(const void *)gleise == 0
                                   : (gleise[0] | gleise[1]) == 0) {
            continue;
        }
        for (fx = 0; fx < je_zelle; fx++) {
            if (gleise[fx] == 0) {
                continue;
            }
            if (stufe == EB_STUFE_HALB) {
                gleise_mittel(welt, ich, (uint16_t)(feld + fx), fx, fy, ziel);
            } else {
                gleise_weit(welt, ich, (uint16_t)(feld + fx), fx, fy, ziel);
            }
            if ((welt->karte.gelaende[feld + fx] & EB_BIT_AUSWEICHSTELLE) != 0
                && (welt->karte.besitz[feld + fx] & EB_BIT_BAHNHOF) == 0) {
                ausweichstelle(ziel, stufe, fx, fy);
            }
        }
    }
}

/* --- Fahrzeuge --- */

/* Nummern der Bilder: je Firma eine Lok in 8 Richtungen, dann je Ladung ein
   Wagen in 4 Achsen, zuletzt der Rahmen */
#define BILD_WAGEN (8 * EB_MAX_FIRMEN)

void eb_zelle_fahrzeugbild(uint8_t stufe, uint8_t nr, eb_fahrzeugbild *b)
{
    const eb_ag_stueck *s;
    const uint16_t *q;
    uint8_t art, farbe, i, e;

    memset(b, 0, sizeof(*b));
    if (nr == EB_BILD_AUSWAHL) {
        for (i = 0; i < EB_ZELLE; i++) {
            b->maske[i] = i == 0 || i == EB_ZELLE - 1 ? 0xFFFFU : 0x8001U;
            eb_zelle_faerben(b->punkte[i], b->maske[i],
                             eb_einfarbig ? EB_FARBE_SCHWARZ : EB_FARBE_DACH);
        }
        b->zeilen = EB_ZELLE;
        return;
    }
    if (nr < BILD_WAGEN) {
        art = (uint8_t)(nr & 7);
        farbe = eb_farbe_16(EB_FARBE_FIRMA((uint8_t)(nr >> 3)));
    } else {
        const uint8_t ladung = (uint8_t)((nr - BILD_WAGEN) >> 2);

        art = (uint8_t)((ladung == 1 ? 12 : 8) + (nr & 3));
        farbe = ladung == 1 || stufe == EB_STUFE_WEIT ? EB_FARBE_PAPIER : eb_ag_ladung[ladung];
        if (eb_einfarbig && stufe == EB_STUFE_WEIT) {
            farbe = EB_FARBE_SCHWARZ; /* sonst weiß auf weißer Wiese */
        }
    }
    s = &eb_ag_stuecke[EB_AG_FAHRZEUG + (stufe - EB_STUFE_WEIT) * 16 + art];
#if EB_EBENEN == 8
    if (stufe == EB_STUFE_NAH && nr >= BILD_WAGEN) {
        const uint8_t ladung = (uint8_t)((nr - BILD_WAGEN) >> 2);

        if (ladung == 2 || ladung == 3 || ladung == EB_AG_LADUNGEN - 1) {
            s = &eb_ag_stuecke[EB_AG_WAGEN_NAH + 4 * (ladung <= 3 ? ladung - 2 : 2) + (nr & 3)];
        }
    }
#endif
    q = &eb_ag_worte[s->ab];
    b->von = s->von;
    b->zeilen = s->zeilen;
    for (i = 0; i < s->zeilen; i++) {
        b->maske[s->von + i] = *q;
        q += EB_AG_MASKE;
        for (e = 0; e < EB_EBENEN; e++) {
            b->punkte[s->von + i][e] = *q++;
        }
        eb_zelle_faerben(b->punkte[s->von + i], *q++, farbe);
    }
}

/* a * b / c mit einem Befehl des 68000. Das Ergebnis muss in 16 Bit passen */
static int16_t anteil(int16_t a, int16_t b, int16_t c)
{
    int32_t wert = (int32_t)a * b;

#ifdef __m68k__
    __asm__("divs.w %1,%0" : "+d"(wert) : "d"(c) : "cc");
    return (int16_t)wert;
#else
    return (int16_t)(wert / c);
#endif
}

/* Wie in eb_spiel.c */
static uint16_t laenge(int16_t dx, int16_t dy)
{
    const uint16_t bx = (uint16_t)(dx < 0 ? -dx : dx);
    const uint16_t by = (uint16_t)(dy < 0 ? -dy : dy);

    return (uint16_t)(bx > by ? bx + (uint16_t)(((uint32_t)by * 106) >> 8)
                              : by + (uint16_t)(((uint32_t)bx * 106) >> 8));
}

#define ERSTE_MITTE 72 /* Lok: so weit hinter der Spitze, danach alle 144 ein Wagen */
#define ABSTAND 144
#define NACHLAUF 256 /* so weit steht er höchstens hinter der Stelle im Kern, siehe eb_spur.abzug */
#define ZUGLAENGE (ERSTE_MITTE + EB_MAX_WAGEN * ABSTAND + NACHLAUF)

/* Richtung nach Vorzeichen von dy und dx, 0 = Norden, im Uhrzeigersinn */
static const uint8_t nach_vorn[3][3] = {{3, 4, 5}, {2, 2, 6}, {1, 0, 7}};

static uint8_t wagenbild(const eb_zug *zug, uint8_t wagen, uint8_t richtung)
{
    const uint8_t ware = zug->wagen[wagen - 1];
    const uint8_t ladung = (uint8_t)(zug->ladung[wagen - 1] > 0 && ware < EB_AG_LADUNGEN - 1
                                         ? ware : EB_AG_LADUNGEN - 1);

    return (uint8_t)(BILD_WAGEN + 4 * ladung + (richtung & 3));
}

uint8_t eb_fahrzeuge(const eb_spiel *s, int16_t karte_x, eb_fahrzeug *liste)
{
    const eb_ansicht *a = &s->ansicht;
    const uint8_t klein = (uint8_t)(8 - a->stufe); /* 1/256 Feld in Punkte */
    /* Sichtbarer Ausschnitt in 1/256 Feld, mit einer Zuglänge Rand */
    const int32_t links = ((int32_t)karte_x << klein) - ZUGLAENGE;
    const int32_t rechts = ((int32_t)(karte_x + a->breite) << klein) + ZUGLAENGE;
    const int32_t oben = ((int32_t)a->karte_y << klein) - ZUGLAENGE;
    const int32_t unten = ((int32_t)(a->karte_y + a->hoehe) << klein) + ZUGLAENGE;
    const uint16_t dauer = (uint16_t)(200 >> (s->tempo != 0 ? s->tempo : 1));
    const uint16_t fehlt = (uint16_t)(s->rest_ms < dauer ? dauer - s->rest_ms : 0);
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_spur *spur = &s->spuren[i];
        const eb_zug *zug = &s->welt->zuege[i];
        const eb_punkt *p = spur->punkte;
        uint8_t erstes = anzahl;
        uint8_t w = 0;
        uint8_t k;
        uint16_t rest;

        if (spur->anzahl == 0 || p->x < links || p->x > rechts || p->y < oben || p->y > unten) {
            continue;
        }
        rest = (uint16_t)(ERSTE_MITTE + spur->abzug + anteil((int16_t)spur->schritt, (int16_t)fehlt, (int16_t)dauer));
        for (k = 1; k < spur->anzahl && w <= zug->anzahl_wagen; k++, p++) {
            const int16_t dx = (int16_t)(p[1].x - p[0].x);
            const int16_t dy = (int16_t)(p[1].y - p[0].y);
            const uint16_t l = laenge(dx, dy);
            /* Der Weg führt von der Spitze nach hinten, die Lok zeigt nach vorn */
            const uint8_t richtung = nach_vorn[dy < 0 ? 0 : dy == 0 ? 1 : 2][dx < 0 ? 0 : dx == 0 ? 1 : 2];

            while (rest < l && w <= zug->anzahl_wagen) {
                const uint16_t mx = (uint16_t)(p[0].x + (uint16_t)anteil(dx, (int16_t)rest, (int16_t)l));
                const uint16_t my = (uint16_t)(p[0].y + (uint16_t)anteil(dy, (int16_t)rest, (int16_t)l));
                const int16_t x = (int16_t)((int16_t)(mx >> klein) - karte_x - 8);
                const int16_t y = (int16_t)((int16_t)(my >> klein) - a->karte_y + EB_LEISTE_HOEHE - 8);

                if (x > -EB_ZELLE && x < a->breite && y > EB_LEISTE_HOEHE - EB_ZELLE
                    && y < a->hoehe - EB_LEISTE_HOEHE && anzahl < EB_FAHRZEUGE_HOECHSTENS) {
                    liste[anzahl].x = x;
                    liste[anzahl].y = y;
                    liste[anzahl].bild = w == 0 ? (uint8_t)(8 * (zug->besitzer - 1) + richtung)
                                                : wagenbild(zug, w, richtung);
                    anzahl++;
                }
                w++;
                rest = (uint16_t)(rest + ABSTAND);
            }
            rest = (uint16_t)(rest - l);
        }
        /* Die Lok liegt oben */
        if (anzahl > erstes + 1) {
            const eb_fahrzeug lok = liste[erstes];

            liste[erstes] = liste[anzahl - 1];
            liste[anzahl - 1] = lok;
        }
    }
    return anzahl;
}
