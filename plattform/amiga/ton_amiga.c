/* Ton auf dem Amiga: vier Kanäle, die von selbst 8-Bit-Werte aus dem Chip-RAM
   abspielen. Die Bausteine rechnet werkzeuge/alttoene.c beim Bauen aus ton/ um.
   Stimme A liegt auf beiden Seiten, B rechts, C links und, solange B schweigt, auch
   rechts. */
#include "ton_amiga.h"

#include "eb_alttoene.h"
#include "klang.h"

#define VOLL 256

/* Verlauf der gehaltenen Töne: danach bleibt je Bild so viel von 256 */
static const uint8_t klingt_aus[EB_BAUSTEINE - EB_BS_GEHALTEN] = {164, 164, 190, 214};

typedef struct {
    uint8_t art, laut, kanaele, halten, gleiten;
    uint8_t rest;   /* Bilder, bis sie von selbst schweigt */
    uint16_t pegel; /* bis VOLL */
    uint16_t periode;
} stimme;

static stimme stimmen[EB_STIMMEN];
/* Ein Kanal wechselt in drei Bildern: anhalten, neu beginnen, das Ende festlegen */
static uint8_t neu, haelt, beginnt;

void eb_stimme_an(uint8_t nummer, uint8_t art, uint16_t hertz, uint8_t laut, uint8_t dauer)
{
    static const uint8_t kanaele[EB_STIMMEN] = {3, 4, 8};
    const eb_at_baustein *b = &eb_at_bausteine[art];
    stimme *s = &stimmen[nummer];
    uint8_t i;

    s->art = art;
    s->laut = laut;
    s->pegel = VOLL;
    s->halten = dauer;
    s->gleiten = (uint8_t)(art == EB_BS_PFEIFE ? 3 : 0);
    s->rest = (uint8_t)(art >= EB_BS_GEHALTEN ? dauer + 30 : b->bilder + 2);
    s->periode = hertz != 0 ? (uint16_t)(b->hoehe / hertz) : b->periode;
    s->periode = s->periode < 124 ? 124 : s->periode; /* schneller geht es nicht */
    s->kanaele = kanaele[nummer];
    if (nummer == 2 && stimmen[1].rest == 0) {
        s->kanaele = 12;
    }
    for (i = 0; i < EB_STIMMEN; i++) {
        if (i != nummer) {
            stimmen[i].kanaele = (uint8_t)(stimmen[i].kanaele & ~s->kanaele);
        }
    }
    neu = (uint8_t)(neu | s->kanaele);
}

static void klang_setzen(const stimme *s, uint8_t kanal, uint16_t laut)
{
    uint16_t periode = s->periode;

    periode = (uint16_t)(periode + (periode * s->gleiten >> 5));
    eb_paula_periode(kanal, periode);
    eb_paula_laut(kanal, (uint8_t)laut);
}

void eb_stimmen_bild(uint8_t stufe)
{
    static const uint16_t stufen[EB_LAUTSTAERKEN + 1] = {0, 24, 56, 104, 170, VOLL};
    const uint16_t gesamt = stufen[stufe <= EB_LAUTSTAERKEN ? stufe : EB_LAUTSTAERKEN];
    uint8_t i, k;

    haelt = (uint8_t)(haelt & ~neu);
    beginnt = (uint8_t)(beginnt & ~neu);
    for (i = 0; i < EB_STIMMEN; i++) {
        stimme *s = &stimmen[i];
        const eb_at_baustein *b = &eb_at_bausteine[s->art];
        uint16_t laut;

        if (s->rest == 0) {
            continue;
        }
        laut = (uint16_t)((uint16_t)(s->laut * (s->pegel >> 1) >> 7) * gesamt >> 8);
        for (k = 0; k < EB_KANAELE; k++) {
            const uint8_t bit = (uint8_t)(1u << k);

            if ((s->kanaele & bit) == 0 || (neu & bit) != 0) {
                continue;
            }
            if ((beginnt & bit) != 0 && s->art < EB_BS_GEHALTEN) {
                eb_paula_daten(k, eb_at_stille, 1); /* danach nichts mehr */
            }
            if ((haelt & bit) != 0) {
                eb_paula_daten(k, &eb_at_werte[b->ab], b->worte);
            }
            klang_setzen(s, k, laut);
        }
        if ((neu & s->kanaele) != 0) {
            continue; /* der Verlauf beginnt erst mit dem Ton */
        }
        s->rest--;
        s->gleiten = (uint8_t)(s->gleiten > 0 ? s->gleiten - 1 : 0);
        if (s->halten > 0) {
            s->halten--;
        } else if (s->art >= EB_BS_GEHALTEN) {
            s->pegel = (uint16_t)((uint32_t)s->pegel * klingt_aus[s->art - EB_BS_GEHALTEN] >> 8);
        }
        if (s->rest == 0) {
            eb_paula_aus(s->kanaele);
        }
    }
    if (haelt != 0) {
        eb_paula_an(haelt);
    }
    beginnt = haelt;
    haelt = neu;
    if (neu != 0) {
        eb_paula_aus(neu);
        neu = 0;
    }
}

void eb_stimmen_still(void)
{
    uint8_t i;

    for (i = 0; i < EB_STIMMEN; i++) {
        stimmen[i].rest = 0;
    }
    for (i = 0; i < EB_KANAELE; i++) {
        eb_paula_laut(i, 0);
    }
    eb_paula_aus(15);
    neu = 0;
    haelt = 0;
    beginnt = 0;
}
