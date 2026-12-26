/* Ton auf dem Atari ST: Der Soundchip YM2149 hat drei Rechteckstimmen und einen
   Rauschgenerator für alle. Aufnahmen abzuspielen kostete zu viel Rechenzeit, deshalb
   entstehen alle Klänge aus Tonhöhe, Rauschen und Lautstärke, 50-mal je Sekunde neu.
   Eine Stufe der Lautstärke sind 3 Dezibel. */
#include "ton_st.h"

#include "klang.h"

#define TON 1
#define RAUSCHEN 2 /* so lange, wie rauschbilder sagt */
#define ZUFALL 4   /* Höhe und Stärke des Rauschens schwanken */
#define GLEITEN 8  /* Die Pfeife steigt am Anfang */
#define SCHIENE 16 /* Teile einer Lautstärkestufe */

typedef struct {
    uint8_t art;
    uint8_t pegel;        /* bis 15 */
    uint8_t abfall;       /* je Bild, in 1/16 Stufen */
    uint8_t rauschhoehe;  /* 1 hell bis 31 dumpf */
    uint8_t rauschbilder; /* 255 = bis zum Ende */
    uint16_t hertz;
} baustein;

/* In der Reihenfolge der Nummern in klang.h */
static const baustein bausteine[EB_BAUSTEINE] = {
    {TON | RAUSCHEN, 14, 90, 5, 1, 1250},     /* Klick */
    {TON | RAUSCHEN, 15, 14, 4, 1, 2390},     /* Hammer */
    {TON | RAUSCHEN, 15, 34, 12, 1, 330},     /* Holz */
    {TON | RAUSCHEN, 14, 3, 3, 1, 1046},      /* Glocke */
    {TON, 14, 13, 0, 0, 2830},                /* Münze */
    {TON | RAUSCHEN, 15, 80, 4, 1, 1450},     /* Relais an */
    {TON | RAUSCHEN, 14, 80, 7, 1, 1100},     /* Relais ab */
    {RAUSCHEN | ZUFALL, 15, 6, 22, 255, 0},   /* Schutt */
    {RAUSCHEN | ZUFALL, 13, 5, 3, 255, 0},    /* Papier */
    {RAUSCHEN, 15, 30, 20, 255, 0},           /* Dampf */
    {TON, 14, 21, 0, 0, 175},                 /* Brumm */
    {TON | GLEITEN, 15, 21, 0, 0, 698},       /* Pfeife */
    {TON, 14, 12, 0, 0, 440},                 /* Orgel */
    {TON, 14, 9, 0, 0, 131}};                 /* Bass */

typedef struct {
    const baustein *b; /* 0 = still */
    int16_t pegel;     /* in 1/16 Stufen */
    uint16_t periode;
    uint8_t halten, rauschen, gleiten;
} stimme;

static stimme stimmen[EB_STIMMEN];
static uint8_t zuletzt[EB_YM_REGISTER];
static uint8_t gueltig;
static uint8_t ruhe; /* 1 = der Chip ist schon still */
static uint16_t zufall = 1838;

void eb_stimme_an(uint8_t nummer, uint8_t art, uint16_t hertz, uint8_t laut, uint8_t dauer)
{
    stimme *s = &stimmen[nummer];
    const baustein *b = &bausteine[art];
    uint16_t l = (uint16_t)(laut << 4); /* fein genug, dass es auch bei 1 noch wächst */
    uint16_t periode;

    s->pegel = (int16_t)(b->pegel * SCHIENE + SCHIENE / 2);
    for (; l < 54 << 4 && l > 0; l = (uint16_t)((uint32_t)l * 181 >> 7)) {
        s->pegel = (int16_t)(s->pegel - SCHIENE);
    }
    hertz = hertz != 0 ? hertz : b->hertz;
    periode = hertz != 0 ? (uint16_t)((125000UL + hertz / 2) / hertz) : 0;
    s->periode = periode > 4095 ? 4095 : periode;
    s->halten = art >= EB_BS_GEHALTEN ? dauer : 0;
    s->rauschen = b->rauschbilder;
    s->gleiten = (uint8_t)((b->art & GLEITEN) != 0 ? 3 : 0);
    s->b = b;
}

static void setzen(uint8_t reg, uint8_t wert)
{
    if (!gueltig || zuletzt[reg] != wert) {
        zuletzt[reg] = wert;
        eb_ym_schreiben(reg, wert);
    }
}

void eb_stimmen_bild(uint8_t stufe)
{
    static const uint8_t leiser[EB_LAUTSTAERKEN + 1] = {15, 7, 4, 3, 1, 0};
    uint8_t mischer = 0x3F; /* 1 = aus: Bit 0 bis 2 Ton, 3 bis 5 Rauschen */
    uint8_t i;

    if (ruhe && stimmen[0].b == 0 && stimmen[1].b == 0 && stimmen[2].b == 0) {
        return;
    }
    ruhe = 1;
    for (i = 0; i < EB_STIMMEN; i++) {
        stimme *s = &stimmen[i];
        const baustein *b = s->b;
        int16_t pegel = 0;

        if (b != 0 && s->pegel < SCHIENE) {
            s->b = 0;
            b = 0;
        }
        if (b != 0) {
            uint16_t periode = s->periode;

            ruhe = 0;
            pegel = (int16_t)(s->pegel >> 4);
            if ((b->art & TON) != 0) {
                periode = (uint16_t)(periode + (periode * s->gleiten >> 5));
                setzen((uint8_t)(2 * i), (uint8_t)periode);
                setzen((uint8_t)(2 * i + 1), (uint8_t)(periode >> 8));
                mischer = (uint8_t)(mischer & ~(1u << i));
            }
            if (s->rauschen > 0) {
                uint8_t hoehe = b->rauschhoehe;

                if ((b->art & ZUFALL) != 0) {
                    zufall = (uint16_t)(zufall * 25173u + 13849u);
                    hoehe = (uint8_t)(hoehe + (zufall >> 13));
                    pegel = (int16_t)(pegel - (zufall >> 8 & 5));
                }
                setzen(6, hoehe);
                mischer = (uint8_t)(mischer & ~(8u << i));
                s->rauschen = (uint8_t)(s->rauschen == 255 ? 255 : s->rauschen - 1);
            }
            if (s->gleiten > 0) {
                s->gleiten--;
            }
            if (s->halten > 0) {
                s->halten--;
            } else {
                s->pegel = (int16_t)(s->pegel - b->abfall);
            }
            pegel = (int16_t)(pegel - leiser[stufe <= EB_LAUTSTAERKEN ? stufe : EB_LAUTSTAERKEN]);
        }
        setzen((uint8_t)(8 + i), (uint8_t)(pegel < 0 ? 0 : pegel));
    }
    setzen(7, mischer);
    gueltig = 1;
}

void eb_stimmen_still(void)
{
    uint8_t i;

    for (i = 0; i < EB_STIMMEN; i++) {
        stimmen[i].b = 0;
        eb_ym_schreiben((uint8_t)(8 + i), 0);
    }
    gueltig = 0;
    ruhe = 0;
}
