#include "testbild.h"

#include <exec/memory.h>
#include <hardware/dmabits.h>
#include <proto/exec.h>
#include <stddef.h>

#include "anzeige.h"
#include "eb_anzeige.h"
#include "eb_kacheln.h"
#include "eb_schrift.h"
#include "eb_zeichnen.h"
#include "eb_zeiger.h"
#include "system.h"

/* Sichtbarer Kartenausschnitt */
#define KARTE_LINIEN (EB_BILD_HOEHE - 2 * EB_LEISTE_HOEHE)
#define SICHTBAR_X 21 /* Kacheln, die die Hardware je Zeile liest */
#define SICHTBAR_Y 16

#define PUFFER_BYTES EB_RING_BYTES
#define PUFFER_KACHELN_Y EB_RING_KACHELN_Y
#define PUFFER_LINIEN (PUFFER_KACHELN_Y * EB_KACHEL)
#define LINIE (PUFFER_BYTES * EB_EBENEN)
#define PUFFER_GROESSE EB_RING_GROESSE
#define ANHANG EB_RING_ANHANG

#define LEISTE_BYTES 40L
#define LEISTE_LINIE (LEISTE_BYTES * EB_EBENEN)
#define LEISTE_GROESSE (LEISTE_LINIE * EB_LEISTE_HOEHE)

#define KACHEL_GROESSE (2L * EB_KACHEL * EB_EBENEN)
#define COPPER_WORTE 256
#define SPRITE_WORTE (2 + 2 * EB_ZEIGER_SEITE + 2)

#define BILD_OBEN 44 /* erste sichtbare Rasterzeile */
#define BPLCON0_AN ((uint16_t)(((EB_EBENEN & 7) << 12) | ((EB_EBENEN & 8) << 1) | 0x0200))
#define BPLCON0_AUS ((uint16_t)0x0200)

#define REG(name) ((uint16_t)offsetof(struct Custom, name))

typedef struct {
    uint8_t puffer[EB_RING_SPEICHER];
    uint8_t leiste[2][LEISTE_GROESSE]; /* oben, unten */
    uint16_t kacheln[EB_KACHEL_ANZAHL][KACHEL_GROESSE / 2];
    uint16_t copper[2][COPPER_WORTE];
    uint16_t sprite[2][SPRITE_WORTE]; /* Pfeil, Ziehen */
    uint16_t leeres_sprite[2];
} chip_speicher;

static chip_speicher *chip;
static uint8_t copper_nr;

/* Kacheln, die im Puffer stehen: ab gezeichnet_x, gezeichnet_y */
static int16_t gezeichnet_x, gezeichnet_y;
static uint8_t puffer_gueltig;

static uint8_t leisten_gueltig;
static uint8_t altes_feld_x, altes_feld_y, altes_feld_da;

static uint16_t sprite_pos, sprite_ctl;

static void blitter_warten(void)
{
    /* Erste Abfrage verwerfen: Fehler in frühen Agnus-Chips */
    (void)HARDWARE.dmaconr;
    while ((HARDWARE.dmaconr & DMAF_BLTDONE) != 0) {
    }
}

static void blit(const uint16_t *quelle, uint8_t *ziel, uint16_t zeilen)
{
    blitter_warten();
    HARDWARE.bltapt = (APTR)quelle;
    HARDWARE.bltdpt = (APTR)ziel;
    HARDWARE.bltsize = (uint16_t)((zeilen << 6) | 1);
}

static void kachel_setzen(const eb_karte *karte, int16_t kx, int16_t ky)
{
    const uint16_t zeilen = EB_KACHEL * EB_EBENEN;
    const uint16_t *quelle;
    uint8_t *puffer = chip->puffer + 2;
    uint32_t a, ende;

    if (kx < 0 || kx >= EB_KARTE_BREITE || ky < 0 || ky >= EB_KARTE_HOEHE) {
        return;
    }
    quelle = chip->kacheln[eb_kachel_nummer(karte, (uint8_t)kx, (uint8_t)ky)];
    a = (uint32_t)((uint16_t)ky % PUFFER_KACHELN_Y) * (uint16_t)(LINIE * EB_KACHEL)
      + (uint16_t)(2 * kx);
    ende = a + (uint32_t)PUFFER_BYTES * zeilen;

    blit(quelle, puffer + a, zeilen);
    if (ende > PUFFER_GROESSE) {
        /* Letzte Zeilen gehören an den Anfang des Rings */
        const uint16_t davor = (uint16_t)((PUFFER_GROESSE - a + PUFFER_BYTES - 1) / PUFFER_BYTES);

        if (davor < zeilen) {
            blit(quelle + davor, puffer + a + davor * PUFFER_BYTES - PUFFER_GROESSE,
                 (uint16_t)(zeilen - davor));
        }
    }
    if (a < ANHANG) {
        /* Erste Zeilen stehen hinter dem Ende noch einmal */
        uint16_t doppelt = (uint16_t)((ANHANG - a + PUFFER_BYTES - 1) / PUFFER_BYTES);

        if (doppelt > zeilen) {
            doppelt = zeilen;
        }
        blit(quelle, puffer + a + PUFFER_GROESSE, doppelt);
    }
}

static void kacheln_nachziehen(const eb_karte *karte, int16_t x, int16_t y)
{
    int16_t kx, ky;

    if (puffer_gueltig && x == gezeichnet_x && y == gezeichnet_y) {
        return;
    }
    blitter_warten();
    HARDWARE.bltcon0 = 0x09F0; /* A nach D kopieren */
    HARDWARE.bltcon1 = 0;
    HARDWARE.bltafwm = 0xFFFF;
    HARDWARE.bltalwm = 0xFFFF;
    HARDWARE.bltamod = 0;
    HARDWARE.bltdmod = PUFFER_BYTES - 2;

    for (ky = y; ky < y + SICHTBAR_Y; ky++) {
        const uint8_t zeile_da = (uint8_t)(puffer_gueltig && ky >= gezeichnet_y
                                           && ky < gezeichnet_y + SICHTBAR_Y);

        for (kx = x; kx < x + SICHTBAR_X; kx++) {
            if (zeile_da && kx >= gezeichnet_x && kx < gezeichnet_x + SICHTBAR_X) {
                /* Der ganze Rest bis zum alten Rand ist schon da */
                kx = (int16_t)(gezeichnet_x + SICHTBAR_X - 1);
                continue;
            }
            kachel_setzen(karte, kx, ky);
        }
    }
    gezeichnet_x = x;
    gezeichnet_y = y;
    puffer_gueltig = 1;
}

/* --- Copper: stellt die Anzeige während des Bildaufbaus um --- */

static uint16_t *c;
static uint16_t letzte_zeile;

static void setze(uint16_t reg, uint16_t wert)
{
    *c++ = reg;
    *c++ = wert;
}

static void warte(uint16_t zeile, uint16_t spalte)
{
    if (zeile > 255 && letzte_zeile < 255) {
        *c++ = 0xFFDF; /* Ende von Zeile 255, danach zählt der Copper neu */
        *c++ = 0xFFFE;
    }
    letzte_zeile = zeile;
    *c++ = (uint16_t)(((zeile & 255) << 8) | spalte | 1);
    *c++ = 0xFFFE;
}

static void adressen(const uint8_t *anfang, uint16_t abstand, uint8_t von, uint8_t bis)
{
    uint32_t adresse = (uint32_t)anfang + (uint32_t)abstand * von;
    uint8_t i;

    for (i = von; i < bis; i++) {
        const uint16_t reg = (uint16_t)(REG(bplpt) + 4 * i);

        setze(reg, (uint16_t)(adresse >> 16));
        setze((uint16_t)(reg + 2), (uint16_t)adresse);
        adresse += abstand;
    }
}

static void bereich(uint16_t ddfstrt, uint16_t modulo, uint16_t feinversatz)
{
    setze(REG(ddfstrt), ddfstrt);
    setze(REG(ddfstop), 0x00D0);
    setze(REG(bpl1mod), modulo);
    setze(REG(bpl2mod), modulo);
    setze(REG(bplcon1), feinversatz);
}

static void copper_bauen(int16_t wort_x, uint16_t fein, uint16_t karte_y,
                         uint8_t zieht)
{
    const uint8_t *puffer = chip->puffer + 2;
    const uint16_t erste = BILD_OBEN + EB_LEISTE_HOEHE;
    int32_t a = (int32_t)(karte_y % PUFFER_LINIEN) * (int16_t)LINIE + 2 * wort_x;
    uint16_t umbruch;
    uint8_t i;

    c = chip->copper[copper_nr];
    letzte_zeile = 0;

    /* Obere Leiste. Die ersten Register gibt es nur auf neueren Chips, dort
       müssen sie auf die einfachen Werte gestellt werden. */
    setze(REG(fmode), 0);
    setze(REG(bplcon3), EB_BPLCON3);
    setze(REG(bplcon4), EB_BPLCON4);
    setze(REG(diwstrt), 0x2C81);
    setze(REG(diwstop), 0x2CC1);
    setze(REG(bplcon2), 0x0024);
    for (i = 0; i < 8; i++) {
        const uint32_t s = (uint32_t)(i == EB_ZEIGER_SPRITE ? chip->sprite[zieht] : chip->leeres_sprite);
        const uint16_t reg = (uint16_t)(REG(sprpt) + 4 * i);

        setze(reg, (uint16_t)(s >> 16));
        setze((uint16_t)(reg + 2), (uint16_t)s);
    }
    adressen(chip->leiste[0], LEISTE_BYTES, 0, EB_EBENEN);
    bereich(0x0038, (uint16_t)(LEISTE_LINIE - LEISTE_BYTES), 0);
    setze(REG(bplcon0), BPLCON0_AN);

    /* Trennlinie: Bitplanes aus, in Ruhe auf die Karte umstellen */
    warte((uint16_t)(erste - 1), 0x06);
    setze(REG(bplcon0), BPLCON0_AUS);
    if (a >= PUFFER_GROESSE) {
        a -= PUFFER_GROESSE;
    }
    adressen(puffer + a, PUFFER_BYTES, 0, EB_EBENEN);
    bereich(0x0030, (uint16_t)(LINIE - 2 * SICHTBAR_X), fein);
    warte(erste, 0x06);
    setze(REG(bplcon0), BPLCON0_AN);

    /* Ende des Rings: Adressen in zwei Hälften zurücksetzen, je Zeile eine */
    umbruch = (uint16_t)((uint32_t)(PUFFER_GROESSE - a + LINIE - 1) / (uint16_t)LINIE);
    if (umbruch < KARTE_LINIEN) {
        const uint8_t *ziel = puffer + (a + (int32_t)umbruch * (int16_t)LINIE - PUFFER_GROESSE);

        warte((uint16_t)(erste + umbruch - 1), 0xD8);
        adressen(ziel, PUFFER_BYTES, 0, EB_EBENEN / 2);
        if (umbruch + 1 < KARTE_LINIEN) {
            warte((uint16_t)(erste + umbruch), 0xD8);
            adressen(ziel + LINIE, PUFFER_BYTES, EB_EBENEN / 2, EB_EBENEN);
        }
    }

    /* Untere Leiste, ihre erste Zeile ist wieder die Trennlinie */
    warte(erste + KARTE_LINIEN, 0x06);
    setze(REG(bplcon0), BPLCON0_AUS);
    adressen(chip->leiste[1] + LEISTE_LINIE, LEISTE_BYTES, 0, EB_EBENEN);
    bereich(0x0038, (uint16_t)(LEISTE_LINIE - LEISTE_BYTES), 0);
    warte(erste + KARTE_LINIEN + 1, 0x06);
    setze(REG(bplcon0), BPLCON0_AN);
    *c++ = 0xFFFF;
    *c++ = 0xFFFE;
}

/* --- Zeichenfunktionen für die Leisten --- */

/* Speicherzeile einer Leiste oder NULL, wenn y zur Karte gehört */
static uint8_t *leiste_zeile(int16_t y)
{
    if (y >= 0 && y < EB_LEISTE_HOEHE) {
        return chip->leiste[0] + (uint16_t)y * (uint16_t)LEISTE_LINIE;
    }
    y = (int16_t)(y - (EB_BILD_HOEHE - EB_LEISTE_HOEHE));
    if (y >= 0 && y < EB_LEISTE_HOEHE) {
        return chip->leiste[1] + (uint16_t)y * (uint16_t)LEISTE_LINIE;
    }
    return NULL;
}

/* Schreibt ein Muster (32 Punkte je Wort) in alle Bitplanes einer Zeile */
static void muster_setzen(uint8_t *zeile, const uint32_t *muster, uint16_t von, uint16_t bis,
                          uint8_t farbe)
{
    uint8_t ebene;

    for (ebene = 0; ebene < EB_EBENEN; ebene++) {
        uint32_t *ziel = (uint32_t *)(void *)zeile + von;
        const uint32_t *m = muster + von;
        uint16_t i;

        if ((farbe & 1) != 0) {
            for (i = von; i <= bis; i++) {
                *ziel++ |= *m++;
            }
        } else {
            for (i = von; i <= bis; i++) {
                *ziel++ &= ~*m++;
            }
        }
        farbe = (uint8_t)(farbe >> 1);
        zeile += LEISTE_BYTES;
    }
}

void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    uint32_t muster[LEISTE_BYTES / 4];
    int16_t rechts = (int16_t)(x + breite - 1);
    uint16_t von, bis, i;

    if (x < 0) {
        x = 0;
    }
    if (rechts >= EB_BILD_BREITE) {
        rechts = EB_BILD_BREITE - 1;
    }
    if (rechts < x) {
        return;
    }
    if (x == 0 && rechts == EB_BILD_BREITE - 1) {
        /* Ganze Zeilen direkt füllen, das ist der häufigste Fall */
        for (; hoehe > 0; hoehe--, y++) {
            uint32_t *ziel = (uint32_t *)(void *)leiste_zeile(y);
            uint8_t ebene;

            if (ziel != NULL) {
                for (ebene = 0; ebene < EB_EBENEN; ebene++) {
                    const uint32_t wert = (farbe & (1 << ebene)) != 0 ? (uint32_t)0xFFFFFFFF : 0;

                    for (i = 0; i < LEISTE_BYTES / 4; i++) {
                        *ziel++ = wert;
                    }
                }
            }
        }
        return;
    }
    von = (uint16_t)x >> 5;
    bis = (uint16_t)rechts >> 5;
    for (i = von; i <= bis; i++) {
        muster[i] = (uint32_t)0xFFFFFFFF;
    }
    muster[von] &= (uint32_t)0xFFFFFFFF >> (x & 31);
    muster[bis] &= (uint32_t)0xFFFFFFFF << (31 - (rechts & 31));
    for (; hoehe > 0; hoehe--, y++) {
        uint8_t *zeile = leiste_zeile(y);

        if (zeile != NULL) {
            muster_setzen(zeile, muster, von, bis, farbe);
        }
    }
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    /* Zuerst alle Zeichen in ein einfarbiges Muster, dann in die Bitplanes */
    uint32_t muster[EB_SCHRIFT_HOEHE][LEISTE_BYTES / 4 + 1];
    const uint16_t von = (uint16_t)x >> 5;
    uint16_t bis;
    uint16_t i, r;

    if (x < 0) {
        return;
    }
    for (r = 0; r < EB_SCHRIFT_HOEHE; r++) {
        for (i = 0; i <= LEISTE_BYTES / 4; i++) {
            muster[r][i] = 0;
        }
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
        for (r = 0; r < EB_SCHRIFT_HOEHE; r++) {
            const uint16_t zeile = (uint16_t)((uint16_t)*zeichen++ << versatz);

            ziel[0] |= (uint8_t)(zeile >> 8);
            ziel[1] |= (uint8_t)zeile;
            ziel += sizeof(muster[0]);
        }
        x = (int16_t)(x + eb_schrift_breite[nr]);
    }
    bis = (uint16_t)(x > 0 ? x - 1 : 0) >> 5;
    for (r = 0; r < EB_SCHRIFT_HOEHE; r++) {
        uint8_t *zeile = leiste_zeile((int16_t)(y + r));

        if (zeile != NULL && bis >= von) {
            muster_setzen(zeile, muster[r], von, bis, farbe);
        }
    }
}

/* --- Schnittstelle --- */

uint32_t eb_bild_speicher(void)
{
    return (uint32_t)sizeof(chip_speicher);
}

static void kacheln_umwandeln(void)
{
    static uint8_t punkte[EB_KACHEL * EB_KACHEL];
    uint8_t nr;

    for (nr = 0; nr < EB_KACHEL_ANZAHL; nr++) {
        uint16_t *ziel = chip->kacheln[nr];
        uint8_t x, y, ebene;

        eb_kachel_erzeugen(nr, punkte);
        for (y = 0; y < EB_KACHEL; y++) {
            for (x = 0; x < EB_KACHEL; x++) {
                const uint8_t farbe = eb_anzeige_farbe(punkte[y * EB_KACHEL + x], nr, x, y);

                for (ebene = 0; ebene < EB_EBENEN; ebene++) {
                    if ((farbe & (1 << ebene)) != 0) {
                        ziel[ebene] |= (uint16_t)(0x8000 >> x);
                    }
                }
            }
            ziel += EB_EBENEN;
        }
    }
}

static void sprite_umwandeln(uint16_t *ziel, const eb_zeiger *zeiger)
{
    uint8_t i;

    ziel += 2; /* Position kommt später */
    for (i = 0; i < EB_ZEIGER_SEITE; i++) {
        *ziel++ = zeiger->rand[i];
        *ziel++ = zeiger->innen[i];
    }
}

uint8_t eb_bild_anfordern(void)
{
    chip = AllocMem(sizeof(chip_speicher), MEMF_CHIP | MEMF_CLEAR);
    if (chip == NULL) {
        return 0;
    }
    kacheln_umwandeln();
    sprite_umwandeln(chip->sprite[0], &eb_zeiger_pfeil);
    sprite_umwandeln(chip->sprite[1], &eb_zeiger_ziehen);
    puffer_gueltig = 0;
    leisten_gueltig = 0;
    return 1;
}

void eb_bild_freigeben(void)
{
    FreeMem(chip, sizeof(chip_speicher));
}

void eb_bild_start(void)
{
    HARDWARE.dmacon = DMAF_SETCLR | DMAF_MASTER | DMAF_BLITTER | DMAF_BLITHOG;
    eb_anzeige_palette();
}

void eb_bild_leisten_neu(void)
{
    leisten_gueltig = 0;
}

static void leisten_zeichnen(const eb_ansicht *a, const eb_texte *texte, const eb_karte *karte)
{
    uint8_t x = 0;
    uint8_t y = 0;
    const uint8_t da = eb_ansicht_feld(a, &x, &y);

    if (!leisten_gueltig) {
        eb_anzeige_oben(a, texte);
    }
    if (!leisten_gueltig || da != altes_feld_da || x != altes_feld_x || y != altes_feld_y) {
        eb_anzeige_unten(a, texte, karte);
    }
    leisten_gueltig = 1;
    altes_feld_da = da;
    altes_feld_x = x;
    altes_feld_y = y;
}

void eb_bild_zeichnen(const eb_ansicht *a, const eb_texte *texte, const eb_karte *karte)
{
    /* Die Hardware liest eine Kachel mehr und schiebt das Bild um 0 bis 15
       Punkte nach rechts. */
    const int16_t wort_x = (int16_t)((a->karte_x + 15) / 16 - 1);
    const uint16_t fein = (uint16_t)(wort_x * 16 + 16 - a->karte_x);
    const eb_zeiger *zeiger = a->zieht ? &eb_zeiger_ziehen : &eb_zeiger_pfeil;
    const uint16_t sx = (uint16_t)(a->maus_x - zeiger->punkt_x + 128);
    const uint16_t sy = (uint16_t)(a->maus_y - zeiger->punkt_y + BILD_OBEN);
    const uint16_t ende = (uint16_t)(sy + EB_ZEIGER_SEITE);

    kacheln_nachziehen(karte, wort_x, (int16_t)(a->karte_y / EB_KACHEL));
    leisten_zeichnen(a, texte, karte);
    copper_bauen(wort_x, (uint16_t)(fein | (fein << 4)), (uint16_t)a->karte_y, a->zieht);

    sprite_pos = (uint16_t)((sy << 8) | ((sx >> 1) & 255));
    sprite_ctl = (uint16_t)((ende << 8) | ((sy >> 8) << 2) | ((ende >> 8) << 1) | (sx & 1));

    blitter_warten();
    HARDWARE.cop1lc = (ULONG)chip->copper[copper_nr];
    copper_nr ^= 1;
}

void eb_bild_zeiger(void)
{
    uint8_t i;

    for (i = 0; i < 2; i++) {
        chip->sprite[i][0] = sprite_pos;
        chip->sprite[i][1] = sprite_ctl;
    }
    HARDWARE.dmacon = DMAF_SETCLR | DMAF_COPPER | DMAF_RASTER | DMAF_SPRITE;
}

/* Bisher nur die einfache Fassung */
uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert)
{
    (void)art;
    (void)x;
    (void)y;
    (void)breite;
    (void)hoehe;
    (void)wert;
    return 0;
}
