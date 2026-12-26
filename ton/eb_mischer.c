#include "eb_mischer.h"

#define STIMMEN 10
#define VOLL 256
#define BLENDE (EB_TON_RATE / 2) /* so lange klingt die Melodie aus */

typedef struct {
    const int16_t *werte; /* 0 = frei */
    uint32_t laenge;
    uint32_t stelle;
    int32_t laut;   /* bis VOLL */
    uint32_t blende; /* so viele Werte bleiben noch, 0 = keine Blende */
    uint8_t ton;
} stimme;

/* Lautstärke der Geräusche zueinander und der kürzeste Abstand in
   Millisekunden. Viele Züge sollen nicht ununterbrochen pfeifen. */
static const uint16_t pegel[EB_TOENE] = {70, 150, 140, 170, 110, 150, 130, 60, 90, 130, 120, 110, 110};
static const uint16_t abstand[EB_TOENE] = {0, 0, 0, 0, 200, 1500, 100, 2500, 5000, 500, 1000, 0, 0};

static const uint16_t stufen[EB_LAUTSTAERKEN + 1] = {0, 24, 56, 104, 170, VOLL};

static stimme stimmen[STIMMEN];
static uint32_t gesperrt[EB_TOENE]; /* so viele Werte darf er noch nicht wieder */
static int32_t gesamt, gesamt_ziel; /* 16 je Stufe von VOLL, damit nichts knackt */
static int32_t fahrt, fahrt_ziel;   /* bis 255 */
static uint32_t schlag_in;          /* Werte bis zum nächsten Auspuffschlag */
static uint8_t schlag;
static uint8_t fahrt_tempo;

static void anfangen(uint8_t ton, int32_t laut)
{
    uint8_t beste = 0;
    uint8_t i;

    /* Ein freier Platz, sonst der, der am weitesten ist. Nicht die Melodie */
    for (i = 0; i < STIMMEN; i++) {
        if (stimmen[i].werte == 0) {
            beste = i;
            break;
        }
        if (stimmen[beste].ton == EB_KLANG_MELODIE
            || (stimmen[i].ton != EB_KLANG_MELODIE && stimmen[i].stelle > stimmen[beste].stelle)) {
            beste = i;
        }
    }
    stimmen[beste].werte = eb_toene_werte(ton);
    stimmen[beste].laenge = eb_toene_laenge(ton);
    stimmen[beste].stelle = 0;
    stimmen[beste].laut = laut;
    stimmen[beste].blende = 0;
    stimmen[beste].ton = ton;
}

void eb_mischer_start(void)
{
    uint8_t i;

    eb_toene_rechnen();
    for (i = 0; i < STIMMEN; i++) {
        stimmen[i].werte = 0;
    }
    for (i = 0; i < EB_TOENE; i++) {
        gesperrt[i] = 0;
    }
    gesamt = 0;
    gesamt_ziel = 0;
    fahrt = 0;
    fahrt_ziel = 0;
    schlag_in = 0;
    schlag = 0;
    fahrt_tempo = 1;
}

void eb_mischer_lautstaerke(uint8_t stufe)
{
    gesamt_ziel = (int32_t)16 * stufen[stufe <= EB_LAUTSTAERKEN ? stufe : EB_LAUTSTAERKEN];
}

void eb_mischer_spielen(uint16_t klaenge)
{
    uint8_t i;

    if ((klaenge & ~(1u << EB_KLANG_KLICK)) != 0) {
        klaenge = (uint16_t)(klaenge & ~(1u << EB_KLANG_KLICK)); /* der andere sagt mehr */
    }
    for (i = 0; i < EB_KLAENGE; i++) {
        if ((klaenge & (1u << i)) == 0 || gesperrt[i] > 0) {
            continue;
        }
        if (i == EB_KLANG_MELODIE) {
            eb_mischer_melodie_aus(); /* nicht zweimal zugleich */
        }
        anfangen(i, pegel[i]);
        gesperrt[i] = (uint32_t)abstand[i] * (EB_TON_RATE / 50) / 20;
    }
}

void eb_mischer_fahrt(uint8_t staerke, uint8_t tempo)
{
    fahrt_ziel = staerke;
    fahrt_tempo = (uint8_t)(tempo >= 1 && tempo <= 3 ? tempo : 1);
}

void eb_mischer_melodie_aus(void)
{
    uint8_t i;

    for (i = 0; i < STIMMEN; i++) {
        if (stimmen[i].werte != 0 && stimmen[i].ton == EB_KLANG_MELODIE && stimmen[i].blende == 0) {
            stimmen[i].blende = BLENDE;
        }
    }
}

/* Vier Schläge je Umdrehung, der erste etwas kräftiger */
static void fahrgeraeusch(void)
{
    static const uint16_t betont[4] = {VOLL, 170, 210, 180};
    static const uint16_t ms[4] = {0, 270, 205, 155};

    if (schlag_in > 0) {
        schlag_in--;
        return;
    }
    if (fahrt == 0 && fahrt_ziel == 0) {
        schlag = 0;
        return;
    }
    fahrt = (fahrt + fahrt_ziel) / 2; /* wird allmählich lauter und leiser */
    if (fahrt > 3) {
        anfangen(EB_TON_DAMPF, (int32_t)pegel[EB_TON_DAMPF] * betont[schlag] / VOLL * fahrt / 255);
    }
    schlag = (uint8_t)((schlag + 1) % 4);
    schlag_in = (uint32_t)ms[fahrt_tempo] * (EB_TON_RATE / 50) / 20;
}

void eb_mischer_holen(int16_t *ziel, uint32_t anzahl)
{
    uint32_t n;
    uint8_t i;

    for (i = 0; i < EB_TOENE; i++) {
        gesperrt[i] = gesperrt[i] > anzahl ? gesperrt[i] - anzahl : 0;
    }
    for (n = 0; n < anzahl; n++) {
        int32_t summe = 0;

        fahrgeraeusch();
        for (i = 0; i < STIMMEN; i++) {
            stimme *s = &stimmen[i];
            int32_t wert;

            if (s->werte == 0) {
                continue;
            }
            wert = s->werte[s->stelle] * s->laut / VOLL;
            s->stelle++;
            if (s->blende > 0) {
                wert = wert * (int32_t)s->blende / BLENDE;
                s->blende--;
                if (s->blende == 0) {
                    s->stelle = s->laenge;
                }
            }
            if (s->stelle >= s->laenge) {
                s->werte = 0;
            }
            summe += wert;
        }
        gesamt += gesamt < gesamt_ziel ? 1 : gesamt > gesamt_ziel ? -1 : 0;
        summe = summe / 16 * gesamt / VOLL;
        /* Was zu laut wird, sanft stauchen statt abschneiden */
        if (summe > 20000) {
            summe = 20000 + (summe - 20000) / 4;
        } else if (summe < -20000) {
            summe = -20000 + (summe + 20000) / 4;
        }
        ziel[n] = (int16_t)(summe > 32767 ? 32767 : summe < -32767 ? -32767 : summe);
    }
}
