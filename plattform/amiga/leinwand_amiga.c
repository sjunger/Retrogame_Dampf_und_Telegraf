/* Amiga OCS und AGA: Ring, Deckbild und Bildschirme. Kopiert wird mit dem Blitter, der
   Mauszeiger ist ein Sprite. Alles liegt im Chip-RAM. */
#include "leinwand.h"

#include <exec/memory.h>
#include <hardware/dmabits.h>
#include <proto/exec.h>
#include <stddef.h>
#include <string.h>

#include "anzeige.h"
#include "eb_kacheln.h"
#include "gelaende.h"
#include "eb_schrift.h"
#include "eb_zeichnen.h"
#include "eb_zeiger.h"
#include "eingabe.h"
#include "leinwand_amiga.h"
#include "system.h"

#define EBENE EB_BILD_EBENE
#define ZEILE EB_BILD_ZEILE
#define SPALTEN (EB_BILD_BREITE / EB_ZELLE)
#define RAND EB_BILD_RAND /* unsichtbare Byte vor jeder Zeile */
/* Eine Stelle in einem Bildspeicher. Mit 8 Bitplanes ist er größer als 64 KB, der
   68000 rechnet aber mit 16 Bit viel schneller */
#if EB_EBENEN > 5
typedef uint32_t lage;
#else
typedef uint16_t lage;
#endif
#define SCHIRM_GROESSE ((lage)((uint32_t)ZEILE * EB_BILD_HOEHE))
#define ZEILENANFANG(y) ((lage)((lage)(uint16_t)(y) * (uint16_t)ZEILE))

/* Der Ring fasst 21 x 16 Zellen, genau so viel, wie zu sehen sein kann. Eine
   Zelle weiter rechts sind 2 Byte mehr, das Ende einer Zeile geht nahtlos in die
   nächste über. Hinter dem Ende steht der Anfang noch einmal, damit eine Zeile
   über das Ende hinaus gelesen werden kann. */
#define RING_ZEILEN 256
#define RING_GROESSE ((lage)((uint32_t)ZEILE * RING_ZEILEN))
#define RING_ANHANG EBENE

#define COPPER_WORTE (58 + 4 * EB_EBENEN) /* mit 5 Bitplanes 78, mit 8 sind es 90 */
#define SPRITE_WORTE (2 + 2 * EB_ZEIGER_SEITE + 2)
#define BILD_OBEN 44 /* erste sichtbare Rasterzeile */
#if EB_EBENEN == 8 /* 64 Bit auf einmal holen: Sonst nimmt das Bild dem Prozessor alles weg */
#define BPLCON0_AN 0x0210
#define FMODE 3
#define DDFSTOP 0x00B8
#else
#define BPLCON0_AN ((uint16_t)((EB_EBENEN << 12) | 0x0200))
#define FMODE 0
#define DDFSTOP 0x00D0
#endif
#define ACHT __attribute__((aligned(8)))
#define REG(name) ((uint16_t)offsetof(struct Custom, name))

/* Arten zu kopieren. A, B und C sind Quellen, D ist das Ziel */
#define A_NACH_D 0x09F0
#define MASKE_B_SONST_C 0x07CA /* A kommt nicht aus dem Speicher */
#define A_B_SONST_C 0x0FCA

typedef struct {
    uint8_t ring[RING_GROESSE + RING_ANHANG];
    uint8_t deckbild[SCHIRM_GROESSE + 2] ACHT; /* hinter dem Ring, siehe eb_leinwand_puffer */
    uint8_t schirm[2][SCHIRM_GROESSE + 8] ACHT;
    uint16_t maske[EB_FAHRZEUGBILDER + 1][EB_ZELLE][EB_EBENEN];
    uint16_t punkte[EB_FAHRZEUGBILDER + 1][EB_ZELLE][EB_EBENEN];
    uint16_t zelle[2][EB_ZELLE][EB_EBENEN] ACHT;
    uint16_t copper[2][COPPER_WORTE];
    uint16_t sprite[2][SPRITE_WORTE]; /* Pfeil, Ziehen */
    uint16_t leeres_sprite[2];
} chip_speicher;
static chip_speicher *chip;
#if EB_EBENEN == 8
/* Lässt sich nicht übersetzen, wenn die Zahl für das Startprogramm zu klein ist */
typedef char eb_chip_ram_reicht[sizeof(chip_speicher) <= EB_AGA_CHIP_RAM ? 1 : -1];
#endif

/* Zwei Abschnitte des Programms, die das Betriebssystem beim Laden ins Chip-RAM
   legen soll. Das Makefile schiebt weitere Daten hinein, die Kennzeichnung kommt
   aber nur aus dem Quelltext. */
uint16_t eb_chip_leer[2] __attribute__((section(".bsschip")));
uint16_t eb_chip_daten[2] __attribute__((section(".datachip"))) = {1, 1};

static uint16_t *copper_sprite[2]; /* Stelle der Adresse in der Liste */
static volatile uint8_t zieht;

void eb_leinwand_blitter_warten(void)
{
    /* Erste Abfrage verwerfen: Fehler in frühen Agnus-Chips */
    (void)HARDWARE.dmaconr;
    while ((HARDWARE.dmaconr & DMAF_BLTDONE) != 0) {
    }
}
#define blitter_warten eb_leinwand_blitter_warten

/* --- Speicher und Anzeige --- */

static uint16_t *setze(uint16_t *c, uint16_t reg, uint16_t wert)
{
    *c++ = reg;
    *c++ = wert;
    return c;
}

static uint16_t *adresse(uint16_t *c, uint16_t reg, const void *wohin)
{
    c = setze(c, reg, (uint16_t)((uint32_t)wohin >> 16));
    return setze(c, (uint16_t)(reg + 2), (uint16_t)(uint32_t)wohin);
}

/* Der Copper stellt die Anzeige vor jedem Bild ein */
static void copper_bauen(uint8_t nr)
{
    uint16_t *c = chip->copper[nr];
    uint8_t i;

    /* Die ersten Register gibt es nur auf neueren Chips, dort müssen sie auf die
       einfachen Werte gestellt werden */
    c = setze(c, REG(fmode), FMODE);
    c = setze(c, REG(bplcon3), EB_BPLCON3);
    c = setze(c, REG(bplcon4), EB_BPLCON4);
    c = setze(c, REG(diwstrt), 0x2C81);
    c = setze(c, REG(diwstop), 0x2CC1);
    c = setze(c, REG(ddfstrt), 0x0038);
    c = setze(c, REG(ddfstop), DDFSTOP);
    c = setze(c, REG(bpl1mod), ZEILE - EB_BILD_BREITE / 8);
    c = setze(c, REG(bpl2mod), ZEILE - EB_BILD_BREITE / 8);
    c = setze(c, REG(bplcon1), 0);
    c = setze(c, REG(bplcon2), 0x0024);
    for (i = 0; i < 8; i++) {
        if (i == EB_ZEIGER_SPRITE) {
            copper_sprite[nr] = c;
        }
        c = adresse(c, (uint16_t)(REG(sprpt) + 4 * i),
                    i == EB_ZEIGER_SPRITE ? chip->sprite[0] : chip->leeres_sprite);
    }
    for (i = 0; i < EB_EBENEN; i++) {
        c = adresse(c, (uint16_t)(REG(bplpt) + 4 * i), chip->schirm[nr] + RAND + i * EBENE);
    }
    c = setze(c, REG(bplcon0), BPLCON0_AN);
    (void)setze(c, 0xFFFF, 0xFFFE);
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

uint8_t eb_leinwand_start(void)
{
    chip = AllocMem(sizeof(chip_speicher), MEMF_CHIP | MEMF_CLEAR);
    if (chip == NULL) {
        return 0;
    }
    sprite_umwandeln(chip->sprite[0], &eb_zeiger_pfeil);
    sprite_umwandeln(chip->sprite[1], &eb_zeiger_ziehen);
    copper_bauen(0);
    copper_bauen(1);
    return 1;
}

void eb_leinwand_freigeben(void)
{
    if (chip != NULL) {
        FreeMem(chip, sizeof(chip_speicher));
        chip = NULL;
    }
}

uint32_t eb_leinwand_speicher(void)
{
    return (uint32_t)sizeof(chip_speicher);
}

void eb_leinwand_an(void)
{
    uint8_t i;

    HARDWARE.dmacon = DMAF_SETCLR | DMAF_MASTER | DMAF_BLITTER | DMAF_BLITHOG;
    eb_anzeige_palette();
#if EB_EBENEN < 8
    for (i = 0; i < 1 << EB_EBENEN; i++) {
        HARDWARE.color[i] = eb_ag_palette[i];
    }
#else
    /* 8 Bänke mit je 32 Farben, zuerst die oberen, dann die unteren vier Bit */
    for (i = 0; i < EB_AG_FARBEN; i++) {
        const uint8_t *f = eb_ag_palette[i];
        const uint16_t bank = (uint16_t)(((uint16_t)(i >> 5) << 13) | EB_BPLCON3);

        HARDWARE.bplcon3 = bank;
        HARDWARE.color[i & 31] = (uint16_t)((f[0] >> 4 << 8) | (f[1] >> 4 << 4) | (f[2] >> 4));
        HARDWARE.bplcon3 = (uint16_t)(bank | 0x0200);
        HARDWARE.color[i & 31] = (uint16_t)(((f[0] & 15) << 8) | ((f[1] & 15) << 4) | (f[2] & 15));
    }
    HARDWARE.bplcon3 = EB_BPLCON3;
#endif
    HARDWARE.cop1lc = (ULONG)chip->copper[0];
}

uint8_t *eb_leinwand_schirm(uint8_t nr)
{
    return chip->schirm[nr];
}

uint8_t *eb_leinwand_deckbild(void)
{
    return chip->deckbild;
}

uint8_t *eb_leinwand_puffer(uint16_t *groesse)
{
    *groesse = 65024; /* ganze Sektoren */
    if (chip == NULL) {
        return 0;
    }
    blitter_warten();
    return chip->ring;
}

static uint8_t gezeigt_bei;
static uint8_t wartet; /* noch nicht zu sehen */

void eb_leinwand_zeigen(uint8_t nr)
{
    (void)adresse(copper_sprite[nr], (uint16_t)(REG(sprpt) + 4 * EB_ZEIGER_SPRITE),
                  chip->sprite[zieht]);
    blitter_warten();
    HARDWARE.cop1lc = (ULONG)chip->copper[nr];
    gezeigt_bei = eb_eingabe_bild(); /* erst danach: lieber ein Bild zu lange warten */
    wartet = 1;
}

void eb_leinwand_bereit(void)
{
    if (wartet) {
        while (eb_eingabe_bild() == gezeigt_bei) {
        }
        wartet = 0;
        HARDWARE.dmacon = DMAF_SETCLR | DMAF_COPPER | DMAF_RASTER | DMAF_SPRITE;
    }
}

uint8_t eb_leinwand_punkt(const uint8_t *schirm, int16_t x, int16_t y)
{
    const uint8_t *p = schirm + ZEILENANFANG(y) + RAND + (x >> 3);
    uint8_t farbe = 0;
    uint8_t e;

    for (e = 0; e < EB_EBENEN; e++) {
        farbe |= (uint8_t)(((*p >> (7 - (x & 7))) & 1) << e);
        p += EBENE;
    }
    return farbe;
}

void eb_leinwand_rand_leeren(uint8_t *schirm)
{
    uint16_t i;

    blitter_warten();
    for (i = 0; i < EB_BILD_HOEHE * EB_EBENEN; i++) {
        memset(schirm, 0, RAND);
        schirm += EBENE;
    }
}

/* --- Prüfung der Anzeige --- */

/* Ein Sprite aus einem einzigen Punkt. Der Grafikchip meldet, ob er auf einem Punkt
   des Bildes liegt, bei dem alle Bitplanes gesetzt sind */
static uint16_t pruefsprite[6] __attribute__((section(".bsschip")));

static uint8_t trifft(int16_t x, int16_t y)
{
    const uint16_t sx = (uint16_t)(x + 128);
    const uint16_t sy = (uint16_t)(y + BILD_OBEN);
    uint8_t i;
    uint16_t gemeldet = 0;

    pruefsprite[0] = (uint16_t)((sy << 8) | ((sx >> 1) & 255));
    pruefsprite[1] = (uint16_t)(((sy + 1) << 8) | ((sy >> 8) << 2) | (((sy + 1) >> 8) << 1) | (sx & 1));
    pruefsprite[2] = 0x8000;
    for (i = 0; i < 4; i++) {
        const uint32_t jetzt = eb_system_zaehler();

        while (eb_system_zaehler() == jetzt) {
        }
        gemeldet = HARDWARE.clxdat; /* gilt seit dem vorigen Lesen */
    }
#if EB_ZEIGER_SPRITE == 2
    return (uint8_t)((gemeldet & 0x0044) == 0x0044);
#else
    return (uint8_t)((gemeldet & 0x0022) == 0x0022);
#endif
}

uint8_t eb_leinwand_anzeige_pruefen(void)
{
    static const int16_t orte[5][2] = {{0, 0}, {319, 0}, {0, 255}, {319, 255}, {163, 130}};
    uint8_t fehler = 0;
    uint8_t i, e;

    blitter_warten();
    memset(chip->schirm[0], 0, SCHIRM_GROESSE);
    for (i = 0; i < 5; i++) {
        uint8_t *p = chip->schirm[0] + ZEILENANFANG(orte[i][1]) + RAND + (orte[i][0] >> 3);

        for (e = 0; e < EB_EBENEN; e++, p += EBENE) {
            *p = (uint8_t)(0x80 >> (orte[i][0] & 7));
        }
    }
    eb_leinwand_zeigen(0);
    eb_leinwand_bereit();
    (void)adresse(copper_sprite[0], (uint16_t)(REG(sprpt) + 4 * EB_ZEIGER_SPRITE), pruefsprite);
    HARDWARE.clxcon = (uint16_t)(EB_EBENEN >= 6 ? 0x0FFF : 0x07DF);
#if EB_EBENEN == 8
    HARDWARE.clxcon2 = 0x00C3; /* Bitplanes 7 und 8 */
#endif
    for (i = 0; i < 5; i++) {
        const int16_t x = orte[i][0], y = orte[i][1];

        if (!trifft(x, y) || trifft((int16_t)(x < 160 ? x + 1 : x - 1), y)
            || trifft(x, (int16_t)(y < 128 ? y + 1 : y - 1))) {
            fehler |= (uint8_t)(1 << i);
        }
    }
    return fehler;
}

/* --- Mauszeiger --- */

void eb_leinwand_bildanfang(void)
{
    const eb_zeiger *zeiger = zieht ? &eb_zeiger_ziehen : &eb_zeiger_pfeil;
    const uint16_t sx = (uint16_t)(eb_eingabe_x - zeiger->punkt_x + 128);
    const uint16_t sy = (uint16_t)(eb_eingabe_y - zeiger->punkt_y + BILD_OBEN);
    const uint16_t ende = (uint16_t)(sy + EB_ZEIGER_SEITE);
    uint16_t *s = chip->sprite[zieht];

    s[0] = (uint16_t)((sy << 8) | ((sx >> 1) & 255));
    s[1] = (uint16_t)((ende << 8) | ((sy >> 8) << 2) | ((ende >> 8) << 1) | (sx & 1));
}

eb_rechteck eb_leinwand_zeiger(uint8_t *schirm, const eb_ansicht *a)
{
    static const eb_rechteck leer = {0, 0, 0, 0};

    (void)schirm;
    zieht = a->zieht;
    eb_eingabe_abgleichen(a->maus_x, a->maus_y);
    return leer;
}

/* --- Kopieren --- */

/* Mehr Zeilen schafft der Blitter nicht auf einmal */
#define ZEILEN_HOECHSTENS 1000

static lage ring_lage(int16_t zelle_x, int16_t zeile)
{
    const uint32_t a = (uint32_t)((uint16_t)zeile % RING_ZEILEN) * (uint16_t)ZEILE
                     + (uint16_t)(2 * zelle_x);

    return (lage)(a >= RING_GROESSE ? a - RING_GROESSE : a);
}

/* Der Blitter kopiert vielleicht noch die eine Zelle, während die nächste schon
   gezeichnet wird: Deshalb gibt es zwei. */
static uint8_t welche_zelle;

uint16_t (*eb_leinwand_zelle(void))[EB_EBENEN]
{
    welche_zelle ^= 1;
    return chip->zelle[welche_zelle];
}

static inline void streifen_setzen(const uint16_t *quelle, uint8_t *ziel, uint16_t zeilen)
{
    blitter_warten();
    HARDWARE.bltcon0 = A_NACH_D;
    HARDWARE.bltcon1 = 0;
    HARDWARE.bltafwm = 0xFFFF;
    HARDWARE.bltalwm = 0xFFFF;
    HARDWARE.bltamod = 0;
    HARDWARE.bltdmod = EBENE - 2;
    HARDWARE.bltapt = (APTR)quelle;
    HARDWARE.bltdpt = (APTR)ziel;
    HARDWARE.bltsize = (uint16_t)((zeilen << 6) | 1);
}

/* quelle muss im Chip-RAM liegen */
static void block_setzen(int16_t x, int16_t y, const uint16_t *quelle)
{
    const lage a = ring_lage(x, (int16_t)(y * EB_ZELLE));
    uint16_t zeilen = EB_ZELLE * EB_EBENEN;

    if (a >= RING_GROESSE - (EB_ZELLE * EB_EBENEN - 1) * EBENE) {
        /* Die letzten Zeilen gehören an den Anfang des Rings */
        zeilen = (uint16_t)((lage)(RING_GROESSE - a + EBENE - 1) / EBENE);
        streifen_setzen(quelle + zeilen, chip->ring + (lage)(a + (lage)zeilen * EBENE - RING_GROESSE),
                        (uint16_t)(EB_ZELLE * EB_EBENEN - zeilen));
        /* und deren erste steht hinter dem Ende noch einmal */
        zeilen++;
    } else if (a < RING_ANHANG) {
        streifen_setzen(quelle, chip->ring + (lage)(RING_GROESSE + a), 1);
    }
    streifen_setzen(quelle, chip->ring + a, zeilen);
}

void eb_leinwand_zelle_setzen(int16_t x, int16_t y)
{
    block_setzen(x, y, chip->zelle[welche_zelle][0]);
}

void eb_leinwand_kachel_setzen(int16_t x, int16_t y, uint8_t kachel)
{
    /* gelaende.o liegt samt seinen Kacheln im Chip-RAM, siehe Makefile */
    block_setzen(x, y, eb_gelaende_fertig(kachel)[0]);
}

void eb_leinwand_karte(uint8_t *schirm, int16_t karte_x, int16_t karte_y, int16_t von, int16_t bis,
                       int16_t oben, int16_t unten)
{
    const uint8_t fein = (uint8_t)(karte_x & 15);
    uint8_t *ziel = schirm + ZEILENANFANG(oben) + RAND + 2 * von;
    lage a = ring_lage((int16_t)((karte_x >> 4) + von), (int16_t)(karte_y + oben - EB_LEISTE_HOEHE));
    uint16_t zeilen = (uint16_t)((unten - oben) * EB_EBENEN);
    uint16_t worte = (uint16_t)(bis - von);
    uint8_t mit_maske = 0;

    blitter_warten();
    HARDWARE.bltafwm = 0xFFFF;
    HARDWARE.bltalwm = 0xFFFF;
    if (fein == 0) {
        HARDWARE.bltcon0 = A_NACH_D;
        HARDWARE.bltcon1 = 0;
    } else {
        /* Der Blitter schiebt nur nach rechts: ein Wort weiter links anfangen */
        const uint16_t versatz = (uint16_t)((uint16_t)(16 - fein) << 12);

        ziel -= 2;
        worte++;
        if (von == 0) {
            HARDWARE.bltcon0 = (uint16_t)(versatz | A_NACH_D); /* trifft nur den Rand */
            HARDWARE.bltcon1 = 0;
        } else {
            mit_maske = 1;
            HARDWARE.bltcon0 = MASKE_B_SONST_C;
            HARDWARE.bltcon1 = versatz;
            HARDWARE.bltafwm = 0; /* dieses Wort bleibt, wie es ist */
            HARDWARE.bltadat = 0xFFFF;
        }
    }
    {
        const uint16_t rest = (uint16_t)(EBENE - 2 * worte);

        HARDWARE.bltamod = rest;
        HARDWARE.bltbmod = rest;
        HARDWARE.bltcmod = rest;
        HARDWARE.bltdmod = rest;
    }
    while (zeilen > 0) {
        /* So viele Zeilen beginnen noch vor dem Ende des Rings */
        uint16_t teil = (uint16_t)((lage)(RING_GROESSE - a + EBENE - 1) / EBENE);

        teil = teil > zeilen ? zeilen : teil;
        teil = teil > ZEILEN_HOECHSTENS ? ZEILEN_HOECHSTENS : teil;
        blitter_warten();
        if (mit_maske) {
            HARDWARE.bltbpt = (APTR)(chip->ring + a);
            HARDWARE.bltcpt = (APTR)ziel;
        } else {
            HARDWARE.bltapt = (APTR)(chip->ring + a);
        }
        HARDWARE.bltdpt = (APTR)ziel;
        HARDWARE.bltsize = (uint16_t)((teil << 6) | worte);
        zeilen = (uint16_t)(zeilen - teil);
        if (zeilen > 0) {
            const uint32_t weiter = (uint32_t)a + (uint32_t)teil * EBENE;

            a = (lage)(weiter >= RING_GROESSE ? weiter - RING_GROESSE : weiter);
            ziel += (lage)((lage)teil * EBENE);
        }
    }
}

const char *eb_leinwand_titelbild(void)
{
    return "TITEL.BLD";
}

#if EB_EBENEN == 8
/* Gepackt, siehe packen_bytes in werkzeuge/altgrafik.c. Die Datei steht im Ring, das
   Ziel dahinter */
void eb_leinwand_bild(uint8_t *ziel, const uint8_t *daten)
{
    uint16_t i;

    blitter_warten();
    for (i = 0; i < EB_BILD_HOEHE * EB_EBENEN; i++, ziel += EBENE) {
        uint8_t *z = ziel + RAND;
        uint8_t rest = EB_BILD_BREITE / 8;

        memset(ziel, 0, RAND);
        while (rest > 0) {
            const uint8_t was = *daten++;
            uint8_t n = (uint8_t)(was < 128 ? was + 1 : 257 - was);

            n = n > rest ? rest : n; /* eine kaputte Datei darf nichts anderes treffen */
            if (was < 128) {
                memcpy(z, daten, n);
                daten += n;
            } else {
                memset(z, *daten++, n);
            }
            z += n;
            rest = (uint8_t)(rest - n);
        }
    }
}
#else
void eb_leinwand_bild(uint8_t *ziel, const uint8_t *daten)
{
    uint16_t i;

    blitter_warten();
    for (i = 0; i < EB_BILD_HOEHE * EB_EBENEN; i++) { /* die Datei hat keinen Rand */
        memset(ziel, 0, RAND);
        memcpy(ziel + RAND, daten, EB_BILD_BREITE / 8);
        ziel += EBENE;
        daten += EB_BILD_BREITE / 8;
    }
}
#endif

/* Spalten von bis bis (dabei) aus dem Deckbild, am Rand nur die Punkte der Masken */
static void decke_kopieren(uint8_t *schirm, int16_t von, int16_t bis, eb_rechteck r, uint16_t vorn,
                           uint16_t hinten)
{
    const uint16_t worte = (uint16_t)(bis - von + 1);
    const uint8_t mit_maske = (uint8_t)((vorn & hinten) != 0xFFFF);
    lage a = (lage)(ZEILENANFANG(r.oben) + RAND + 2 * von);
    uint16_t zeilen = (uint16_t)((r.unten - r.oben) * EB_EBENEN);

    blitter_warten();
    HARDWARE.bltcon0 = mit_maske ? MASKE_B_SONST_C : A_NACH_D;
    HARDWARE.bltcon1 = 0;
    HARDWARE.bltafwm = vorn;
    HARDWARE.bltalwm = hinten;
    HARDWARE.bltadat = 0xFFFF;
    HARDWARE.bltamod = (uint16_t)(EBENE - 2 * worte);
    HARDWARE.bltbmod = (uint16_t)(EBENE - 2 * worte);
    HARDWARE.bltcmod = (uint16_t)(EBENE - 2 * worte);
    HARDWARE.bltdmod = (uint16_t)(EBENE - 2 * worte);
    while (zeilen > 0) {
        const uint16_t teil = zeilen > ZEILEN_HOECHSTENS ? ZEILEN_HOECHSTENS : zeilen;

        blitter_warten();
        if (mit_maske) {
            HARDWARE.bltbpt = (APTR)(chip->deckbild + a);
            HARDWARE.bltcpt = (APTR)(schirm + a);
        } else {
            HARDWARE.bltapt = (APTR)(chip->deckbild + a);
        }
        HARDWARE.bltdpt = (APTR)(schirm + a);
        HARDWARE.bltsize = (uint16_t)((teil << 6) | worte);
        a = (lage)(a + (lage)teil * EBENE);
        zeilen = (uint16_t)(zeilen - teil);
    }
}

void eb_leinwand_decke(uint8_t *schirm, eb_rechteck r)
{
    int16_t von = (int16_t)(r.links >> 4);
    int16_t bis = (int16_t)((r.rechts - 1) >> 4);
    uint16_t vorn = (uint16_t)(0xFFFFU >> (r.links & 15));
    uint16_t hinten = (uint16_t)(0xFFFFU << (15 - ((r.rechts - 1) & 15)));

    if (bis - von >= 4) {
        /* Ohne Masken geht es doppelt so schnell */
        if (vorn != 0xFFFF) {
            decke_kopieren(schirm, von, von, r, vorn, 0xFFFF);
            von++;
            vorn = 0xFFFF;
        }
        if (hinten != 0xFFFF) {
            decke_kopieren(schirm, bis, bis, r, hinten, 0xFFFF);
            bis--;
            hinten = 0xFFFF;
        }
    }
    decke_kopieren(schirm, von, bis, r, vorn, hinten);
}

void eb_leinwand_fahrzeugbild(uint8_t nr, const eb_fahrzeugbild *b)
{
    uint8_t z, e;

    blitter_warten();
    for (z = 0; z < EB_ZELLE; z++) {
        for (e = 0; e < EB_EBENEN; e++) {
            chip->maske[nr][z][e] = b->maske[z];
            chip->punkte[nr][z][e] = b->punkte[z][e];
        }
    }
}

void eb_leinwand_fahrzeug(uint8_t *schirm, const eb_fahrzeug *f, int16_t oben, uint8_t erste,
                          uint8_t zeilen)
{
    const uint16_t versatz = (uint16_t)((uint16_t)f->x << 12);
    /* Was rechts übersteht, landet im unsichtbaren Rand der nächsten Zeile */
    uint8_t *ziel = schirm + ZEILENANFANG(oben) + RAND + 2 * (f->x >> 4);

    blitter_warten();
    HARDWARE.bltcon0 = (uint16_t)(versatz | A_B_SONST_C);
    HARDWARE.bltcon1 = versatz;
    HARDWARE.bltafwm = 0xFFFF;
    HARDWARE.bltalwm = 0; /* das zweite Wort nimmt nur auf, was herausgeschoben wird */
    HARDWARE.bltamod = (uint16_t)-2;
    HARDWARE.bltbmod = (uint16_t)-2;
    HARDWARE.bltcmod = EBENE - 4;
    HARDWARE.bltdmod = EBENE - 4;
    HARDWARE.bltapt = (APTR)chip->maske[f->bild][erste];
    HARDWARE.bltbpt = (APTR)chip->punkte[f->bild][erste];
    HARDWARE.bltcpt = (APTR)ziel;
    HARDWARE.bltdpt = (APTR)ziel;
    HARDWARE.bltsize = (uint16_t)(((uint16_t)(zeilen * EB_EBENEN) << 6) | 2);
}

/* --- Zeichenfunktionen für Leisten und Fenster, mit dem Prozessor --- */

static uint8_t *ziel_bild;
static eb_rechteck umriss;

void eb_leinwand_ziel(uint8_t *bild)
{
    blitter_warten(); /* ab jetzt zeichnet der Prozessor */
    ziel_bild = bild;
    umriss.links = EB_BILD_BREITE;
    umriss.oben = EB_BILD_HOEHE;
    umriss.rechts = 0;
    umriss.unten = 0;
}

eb_rechteck eb_leinwand_umriss(void)
{
    return umriss;
}

static void umriss_erweitern(int16_t links, int16_t oben, int16_t rechts, int16_t unten)
{
    umriss.links = links < umriss.links ? links : umriss.links;
    umriss.oben = oben < umriss.oben ? oben : umriss.oben;
    umriss.rechts = rechts > umriss.rechts ? rechts : umriss.rechts;
    umriss.unten = unten > umriss.unten ? unten : umriss.unten;
}

/* Setzt in einer Spalte von 32 Punkten Breite die Punkte der Maske */
static void spalte_fuellen(uint8_t *ziel, uint32_t maske, uint16_t zeilen, uint8_t farbe)
{
    uint8_t e;

    for (e = 0; e < EB_EBENEN; e++, ziel += EBENE, farbe = (uint8_t)(farbe >> 1)) {
        const uint8_t an = (uint8_t)(farbe & 1);
        uint32_t *z = (uint32_t *)(void *)ziel;
        uint16_t i;

        if (maske == 0xFFFFFFFFUL) {
            const uint32_t wert = an ? 0xFFFFFFFFUL : 0;

            for (i = zeilen; i > 0; i--) {
                *z = wert;
                z = (uint32_t *)(void *)((uint8_t *)z + ZEILE);
            }
        } else if (an) {
            for (i = zeilen; i > 0; i--) {
                *z |= maske;
                z = (uint32_t *)(void *)((uint8_t *)z + ZEILE);
            }
        } else {
            for (i = zeilen; i > 0; i--) {
                *z &= ~maske;
                z = (uint32_t *)(void *)((uint8_t *)z + ZEILE);
            }
        }
    }
}

void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    int16_t rechts = (int16_t)(x + breite - 1);
    uint16_t von, bis;
    uint32_t maske;
    uint8_t *ziel;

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
    von = (uint16_t)x >> 5;
    bis = (uint16_t)rechts >> 5;
    maske = 0xFFFFFFFFUL >> (x & 31);
    ziel = ziel_bild + ZEILENANFANG(y) + RAND + 4 * von;
    for (; von <= bis; von++) {
        if (von == bis) {
            maske &= 0xFFFFFFFFUL << (31 - (rechts & 31));
        }
        spalte_fuellen(ziel, maske, (uint16_t)hoehe, farbe);
        maske = 0xFFFFFFFFUL;
        ziel += 4;
    }
}

#if EB_EBENEN == 8
void eb_leinwand_muster(int16_t x, int16_t y, int16_t breite, int16_t zeilen,
                        const uint32_t (*muster)[EB_BILD_BREITE / 32][EB_EBENEN])
{
    const int16_t letzter = (int16_t)(x + breite - 1);
    const uint16_t bis = (uint16_t)letzter >> 5;
    uint8_t *zeile = ziel_bild + ZEILENANFANG(y) + RAND;

    umriss_erweitern(x, y, (int16_t)(x + breite), (int16_t)(y + zeilen));
    for (; zeilen > 0; zeilen--, muster++, zeile += ZEILE) {
        uint32_t maske = 0xFFFFFFFFUL >> (x & 31);
        uint16_t i;

        for (i = (uint16_t)x >> 5; i <= bis; i++) {
            const uint32_t *q = (*muster)[i];
            uint8_t *z = zeile + 4 * i;
            uint8_t e;

            if (i == bis) {
                maske &= 0xFFFFFFFFUL << (31 - (letzter & 31));
            }
            if (maske == 0xFFFFFFFFUL) {
                uint32_t *w = (uint32_t *)(void *)z;

                /* Ausgeschrieben, das ist hier viel schneller */
                w[0] = q[0];
                w[EBENE / 4] = q[1];
                w[2 * EBENE / 4] = q[2];
                w[3 * EBENE / 4] = q[3];
                w[4 * EBENE / 4] = q[4];
                w[5 * EBENE / 4] = q[5];
                w[6 * EBENE / 4] = q[6];
                w[7 * EBENE / 4] = q[7];
            } else {
                for (e = EB_EBENEN; e > 0; e--, z += EBENE) {
                    uint32_t *w = (uint32_t *)(void *)z;

                    *w = (*w & ~maske) | (*q++ & maske);
                }
            }
            maske = 0xFFFFFFFFUL;
        }
    }
}
#endif

#define GRUPPEN (EB_BILD_BREITE / 32)

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    /* Zuerst alle Zeichen in ein einfarbiges Muster, dann in die Bitplanes. Das
       Muster ist zwischen den Aufrufen leer. */
    static uint32_t muster[EB_SCHRIFT_HOEHE][GRUPPEN + 1];
    const int16_t links = x;
    const uint16_t von = (uint16_t)x >> 5;
    uint8_t *zeile;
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
    bis = (uint16_t)((uint16_t)(x + 7) >> 5);
    umriss_erweitern(links, y, x,
                     (int16_t)(y + EB_SCHRIFT_HOEHE));
    zeile = ziel_bild + ZEILENANFANG(y) + RAND + 4 * von;
    for (r = 0; r < EB_SCHRIFT_HOEHE; r++) {
        uint32_t *ziel = (uint32_t *)(void *)zeile;
        uint32_t *m = &muster[r][von];

        for (i = von; i <= bis && i <= GRUPPEN; i++, m++, ziel++) {
            const uint32_t w = *m;

            if (w != 0) {
                *m = 0;
                if (i < GRUPPEN) {
                    uint8_t *z = (uint8_t *)ziel;
                    uint8_t f = farbe;
                    uint8_t e;

                    for (e = 0; e < EB_EBENEN; e++) {
                        if ((f & 1) != 0) {
                            *(uint32_t *)(void *)z |= w;
                        } else {
                            *(uint32_t *)(void *)z &= ~w;
                        }
                        f = (uint8_t)(f >> 1);
                        z += EBENE;
                    }
                }
            }
        }
        zeile += ZEILE;
    }
}

void eb_leinwand_worte(int16_t y, int16_t von, int16_t bis, uint16_t (*worte)[1 + EB_EBENEN])
{
    uint8_t *zeile = ziel_bild + ZEILENANFANG(y) + RAND + 2 * von;
    int16_t i;

    for (i = von; i <= bis; i++, worte++, zeile += 2) {
        const uint16_t *w = *worte;
        const uint16_t frei = (uint16_t)~*w++;
        uint8_t *z = zeile;
        uint8_t e;

        if (frei != 0xFFFF) {
            for (e = EB_EBENEN; e > 0; e--, z += EBENE) {
                *(uint16_t *)(void *)z = (uint16_t)((*(uint16_t *)(void *)z & frei) | *w++);
            }
        }
    }
}
