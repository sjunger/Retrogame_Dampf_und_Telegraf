#include "eb_karte.h"

#include "eb_crc32.h"

#define STADT_ABSTAND 12
#define STADT_VERSUCHE 4000

/* Grenzen für die summierte Höhe (0 bis 236) und den Waldwert (0 bis 188) */
#define HOEHE_HUEGEL 138
#define HOEHE_BERG 164
#define WALD_AB 108

/* Bits der Besitzebene */

uint16_t eb_karte_feld(uint8_t x, uint8_t y)
{
    return (uint16_t)(((uint16_t)y << 8) | x);
}

uint16_t eb_karte_nachbar(uint16_t feld, uint8_t richtung)
{
    uint8_t x = (uint8_t)(feld & 255);
    uint8_t y = (uint8_t)(feld >> 8);

    /* Norden sind 7, 0, 1, Osten 1, 2, 3, Süden 3, 4, 5, Westen 5, 6, 7 */
    if (richtung == 7 || richtung <= 1) {
        if (y == 0) {
            return EB_KEIN_FELD;
        }
        y--;
    } else if (richtung >= 3 && richtung <= 5) {
        if (y == EB_KARTE_HOEHE - 1) {
            return EB_KEIN_FELD;
        }
        y++;
    }
    if (richtung >= 1 && richtung <= 3) {
        if (x == EB_KARTE_BREITE - 1) {
            return EB_KEIN_FELD;
        }
        x++;
    } else if (richtung >= 5) {
        if (x == 0) {
            return EB_KEIN_FELD;
        }
        x--;
    }
    return eb_karte_feld(x, y);
}

uint8_t eb_karte_leitung(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)((karte->leitung[feld >> 3] >> (feld & 7)) & 1);
}

void eb_karte_leitung_setzen(eb_karte *karte, uint16_t feld, uint8_t vorhanden)
{
    const uint8_t bit = (uint8_t)(1U << (feld & 7));
    uint8_t *byte = &karte->leitung[feld >> 3];

    *byte = (uint8_t)(vorhanden ? *byte | bit : *byte & ~bit);
}

uint8_t eb_karte_besitzer(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)(karte->besitz[feld] & EB_BIT_BESITZER);
}

void eb_karte_besitzer_setzen(eb_karte *karte, uint16_t feld, uint8_t besitzer)
{
    karte->besitz[feld] = (uint8_t)((karte->besitz[feld] & ~EB_BIT_BESITZER) | besitzer);
}

void eb_karte_bahnhof_setzen(eb_karte *karte, uint16_t feld, uint8_t vorhanden)
{
    karte->besitz[feld] =
        (uint8_t)((karte->besitz[feld] & ~EB_BIT_BAHNHOF) | (vorhanden ? EB_BIT_BAHNHOF : 0));
}

void eb_karte_ausweichstelle_setzen(eb_karte *karte, uint16_t feld, uint8_t vorhanden)
{
    karte->gelaende[feld] =
        (uint8_t)((karte->gelaende[feld] & ~EB_BIT_AUSWEICHSTELLE) | (vorhanden ? EB_BIT_AUSWEICHSTELLE : 0));
}

uint8_t eb_karte_art(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)(karte->gelaende[feld] & 7);
}

uint8_t eb_karte_hoehe(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)(karte->gelaende[feld] >> 4);
}

static void ebene_leeren(uint8_t *ebene)
{
    uint16_t i;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        ebene[i] = 0;
    }
}

/* Addiert weiche Zufallshügel: Zufallswerte (0 bis staerke - 1) auf einem
   Gitter mit 2^stufe Feldern Abstand, dazwischen linear gemittelt.
   stufe: 2 bis 5 */
static void huegel_addieren(uint8_t *ebene, eb_zufall *z, uint8_t stufe, uint16_t staerke)
{
    const uint16_t schritt = (uint16_t)((uint16_t)1 << stufe);
    const uint16_t spalten = (uint16_t)(EB_KARTE_BREITE >> stufe);
    const uint16_t zeilen = (uint16_t)(EB_KARTE_HOEHE >> stufe);
    uint8_t oben[(EB_KARTE_BREITE >> 2) + 1];
    uint8_t unten[(EB_KARTE_BREITE >> 2) + 1];
    uint16_t gx, gy, ix, iy;

    for (gx = 0; gx <= spalten; gx++) {
        unten[gx] = (uint8_t)eb_zufall_bis(z, staerke);
    }
    for (gy = 0; gy < zeilen; gy++) {
        for (gx = 0; gx <= spalten; gx++) {
            oben[gx] = unten[gx];
            unten[gx] = (uint8_t)eb_zufall_bis(z, staerke);
        }
        for (iy = 0; iy < schritt; iy++) {
            const uint16_t rest_y = (uint16_t)(schritt - iy);

            for (gx = 0; gx < spalten; gx++) {
                /* Höchstens 127 * 32 = 4064, passt in 16 Bit */
                const uint16_t links = (uint16_t)(oben[gx] * rest_y + unten[gx] * iy);
                const uint16_t rechts = (uint16_t)(oben[gx + 1] * rest_y + unten[gx + 1] * iy);

                for (ix = 0; ix < schritt; ix++) {
                    const uint32_t summe = (uint32_t)links * (uint16_t)(schritt - ix)
                                         + (uint32_t)rechts * ix;
                    const uint16_t feld = eb_karte_feld((uint8_t)((gx << stufe) + ix),
                                                        (uint8_t)((gy << stufe) + iy));

                    ebene[feld] = (uint8_t)(ebene[feld] + (summe >> (2 * stufe)));
                }
            }
        }
    }
}

static void fluss_setzen(eb_karte *karte, uint8_t x, uint8_t y)
{
    karte->gelaende[eb_karte_feld(x, y)] = EB_FLUSS;
}

/* Hauptfluss vom unteren zum oberen Rand, zwei Felder breit */
static void hauptfluss(eb_karte *karte, eb_zufall *z)
{
    uint8_t x = (uint8_t)(64 + eb_zufall_bis(z, 64));
    uint16_t i;

    for (i = 0; i < EB_KARTE_HOEHE; i++) {
        const uint8_t y = (uint8_t)(EB_KARTE_HOEHE - 1 - i);
        const uint16_t wurf = eb_zufall_bis(z, 6);

        fluss_setzen(karte, x, y);
        fluss_setzen(karte, (uint8_t)(x + 1), y);
        if (wurf == 0 && x > 16) {
            x--;
        } else if (wurf == 1 && x < 160) {
            x++;
        }
    }
}

/* Nebenfluss vom rechten Rand nach links bis zum Hauptfluss */
static void nebenfluss(eb_karte *karte, eb_zufall *z, uint8_t y)
{
    uint8_t x = EB_KARTE_BREITE - 1;

    while (x > 0 && eb_karte_art(karte, eb_karte_feld(x, y)) != EB_FLUSS) {
        const uint16_t wurf = eb_zufall_bis(z, 6);

        fluss_setzen(karte, x, y);
        /* Bei einem Schritt nach oben oder unten bleibt der Lauf zusammenhängend */
        if (wurf == 0 && y > 4) {
            y--;
        } else if (wurf == 1 && y < EB_KARTE_HOEHE - 5) {
            y++;
        }
        if (eb_karte_art(karte, eb_karte_feld(x, y)) != EB_FLUSS) {
            fluss_setzen(karte, x, y);
        }
        x--;
    }
}

static uint8_t abstand(uint8_t a, uint8_t b)
{
    return (uint8_t)(a > b ? a - b : b - a);
}

static uint16_t staedte_setzen(eb_karte *karte, eb_zufall *z, eb_ort *staedte)
{
    uint16_t anzahl = 0;
    uint16_t versuch;

    for (versuch = 0; versuch < STADT_VERSUCHE && anzahl < EB_MAX_STAEDTE; versuch++) {
        const uint8_t x = (uint8_t)(4 + eb_zufall_bis(z, EB_KARTE_BREITE - 8));
        const uint8_t y = (uint8_t)(4 + eb_zufall_bis(z, EB_KARTE_HOEHE - 8));
        const uint16_t feld = eb_karte_feld(x, y);
        const uint8_t art = eb_karte_art(karte, feld);
        uint8_t frei = (uint8_t)(art != EB_BERG && art != EB_FLUSS);
        uint16_t i;

        for (i = 0; i < anzahl && frei; i++) {
            if (abstand(x, staedte[i].x) < STADT_ABSTAND
                && abstand(y, staedte[i].y) < STADT_ABSTAND) {
                frei = 0;
            }
        }
        if (frei) {
            karte->gelaende[feld] = (uint8_t)((karte->gelaende[feld] & 0xF0) | EB_STADT);
            staedte[anzahl].x = x;
            staedte[anzahl].y = y;
            anzahl++;
        }
    }
    return anzahl;
}

uint32_t eb_startkarte_kennung(const eb_startkarte *vorlage)
{
    uint32_t crc = EB_CRC32_START;
    uint16_t i;

    for (i = 0; i < vorlage->groesse; i++) {
        crc = eb_crc32_u8(crc, vorlage->gelaende[i]);
    }
    crc = eb_crc32_u16(crc, vorlage->anzahl_staedte);
    for (i = 0; i < vorlage->anzahl_staedte; i++) {
        crc = eb_crc32_u8(crc, vorlage->staedte[i].ort.x);
        crc = eb_crc32_u8(crc, vorlage->staedte[i].ort.y);
        crc = eb_crc32_u16(crc, vorlage->staedte[i].betriebe);
        crc = eb_crc32_i32(crc, vorlage->staedte[i].einwohner);
    }
    return eb_crc32_ende(crc);
}

uint8_t eb_karte_laden(eb_karte *karte, const eb_startkarte *vorlage)
{
    uint16_t feld = 0;
    uint16_t i;

    ebene_leeren(karte->gleise);
    ebene_leeren(karte->besitz);
    for (i = 0; i < EB_LEITUNG_BYTES; i++) {
        karte->leitung[i] = 0;
    }
    for (i = 0; i < vorlage->groesse; i++) {
        const uint8_t wert = vorlage->gelaende[i];
        uint16_t anzahl = 1;

        if ((wert & EB_BIT_WIEDERHOLUNG) != 0) {
            i++;
            if (i == vorlage->groesse) {
                return 0;
            }
            anzahl = (uint16_t)(anzahl + vorlage->gelaende[i]);
        }
        if (anzahl > EB_KARTE_FELDER - feld) {
            return 0;
        }
        for (; anzahl > 0; anzahl--) {
            karte->gelaende[feld++] = (uint8_t)(wert & (0xFF ^ EB_BIT_WIEDERHOLUNG));
        }
    }
    return (uint8_t)(feld == EB_KARTE_FELDER && vorlage->anzahl_staedte <= EB_MAX_STAEDTE);
}

uint16_t eb_karte_erzeugen(eb_karte *karte, eb_zufall *z, eb_ort *staedte)
{
    /* Die Gleisebene dient hier vorübergehend als Zwischenspeicher für den Wald */
    uint8_t *const wald = karte->gleise;
    uint16_t i;

    ebene_leeren(karte->gelaende);
    ebene_leeren(wald);
    ebene_leeren(karte->besitz);
    for (i = 0; i < EB_LEITUNG_BYTES; i++) {
        karte->leitung[i] = 0;
    }

    huegel_addieren(karte->gelaende, z, 5, 128);
    huegel_addieren(karte->gelaende, z, 4, 64);
    huegel_addieren(karte->gelaende, z, 3, 32);
    huegel_addieren(karte->gelaende, z, 2, 16);
    huegel_addieren(wald, z, 4, 128);
    huegel_addieren(wald, z, 2, 64);

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        const uint8_t hoehe = karte->gelaende[i];
        uint8_t art = EB_EBENE;

        if (hoehe >= HOEHE_BERG) {
            art = EB_BERG;
        } else if (hoehe >= HOEHE_HUEGEL) {
            art = EB_HUEGEL;
        } else if (wald[i] >= WALD_AB) {
            art = EB_WALD;
        }
        karte->gelaende[i] = (uint8_t)((hoehe & 0xF0) | art);
    }
    ebene_leeren(wald);

    hauptfluss(karte, z);
    nebenfluss(karte, z, (uint8_t)(40 + eb_zufall_bis(z, 30)));
    nebenfluss(karte, z, (uint8_t)(110 + eb_zufall_bis(z, 40)));

    return staedte_setzen(karte, z, staedte);
}
