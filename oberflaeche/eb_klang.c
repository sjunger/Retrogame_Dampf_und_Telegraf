#include "eb_klang.h"

#include "eb_karte.h"

#define IM_BILD_RAND 1 /* Felder: Züge knapp daneben zählen noch */

void eb_klang(eb_spiel *s, uint8_t klang)
{
    s->klaenge = (uint16_t)(s->klaenge | ((uint16_t)1 << klang));
}

void eb_klang_start(eb_spiel *s)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        s->zug_fuhr[i] = (uint8_t)(s->welt->zuege[i].zustand == EB_ZUG_FAEHRT);
        s->zug_einnahmen[i] = s->welt->zuege[i].einnahmen;
    }
}

/* Entfernung von der Bildmitte, 0 bis 255 = Rand. Ergebnis 0 = nicht im Bild.
   In der weiten Stufe ist die Karte ein Plan, von Zügen hört man dort nichts. */
static uint8_t im_bild(const eb_spiel *s, uint16_t feld, uint8_t *abseits)
{
    const eb_ansicht *a = &s->ansicht;
    const int16_t halb_x = (int16_t)(a->breite / 2);
    const int16_t halb_y = (int16_t)((a->hoehe - 2 * EB_LEISTE_HOEHE) / 2);
    const int16_t rand = (int16_t)(IM_BILD_RAND << a->stufe);
    int16_t x = (int16_t)(((int16_t)(feld & 255) << a->stufe) - a->karte_x - halb_x);
    int16_t y = (int16_t)(((int16_t)(feld >> 8) << a->stufe) - a->karte_y - halb_y);
    int32_t weit;

    x = (int16_t)(x < 0 ? -x : x);
    y = (int16_t)(y < 0 ? -y : y);
    if (a->stufe == EB_STUFE_WEIT || x > halb_x + rand || y > halb_y + rand) {
        return 0;
    }
    weit = (int32_t)255 * x / halb_x;
    if ((int32_t)255 * y / halb_y > weit) {
        weit = (int32_t)255 * y / halb_y;
    }
    *abseits = (uint8_t)(weit > 255 ? 255 : weit);
    return 1;
}

void eb_klang_tick(eb_spiel *s)
{
    const uint8_t eigene = (uint8_t)(s->firma + 1);
    const eb_zug *zug;
    uint8_t i, abseits;

    if (!s->mit_ton) {
        return; /* spart Zeit auf dem Atari ST */
    }
    zug = s->welt->zuege;
    for (i = 0; i < EB_MAX_ZUEGE; i++, zug++) {
        uint8_t faehrt, faehrt_ab, verdient;

        if (zug->besitzer != eigene) {
            continue;
        }
        faehrt = (uint8_t)(zug->zustand == EB_ZUG_FAEHRT);
        faehrt_ab = (uint8_t)(faehrt && !s->zug_fuhr[i]);
        verdient = (uint8_t)(zug->einnahmen > s->zug_einnahmen[i]);
        s->zug_fuhr[i] = faehrt;
        s->zug_einnahmen[i] = zug->einnahmen;
        if ((!faehrt_ab && !verdient) || !im_bild(s, zug->feld, &abseits)) {
            continue;
        }
        if (verdient) {
            eb_klang(s, EB_KLANG_ERLOES);
        }
        if (faehrt_ab && eb_karte_bahnhof(&s->welt->karte, zug->feld)) {
            eb_klang(s, EB_KLANG_PFIFF);
        }
    }
}

uint8_t eb_klang_fahrt(const eb_spiel *s)
{
    uint8_t staerke = 0;
    uint8_t i, abseits;

    if (!eb_spiel_laeuft(s)) {
        return 0;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &s->welt->zuege[i];

        if (zug->besitzer == s->firma + 1 && zug->zustand == EB_ZUG_FAEHRT
            && im_bild(s, zug->feld, &abseits)) {
            /* Am Rand noch ein Viertel, eine Stufe weiter weg die Hälfte */
            uint8_t hier = (uint8_t)(255 - (uint16_t)abseits * 3 / 4);

            if (s->ansicht.stufe < EB_STUFE_NAH) {
                hier = (uint8_t)(hier / 2);
            }
            staerke = hier > staerke ? hier : staerke;
        }
    }
    return staerke;
}

uint16_t eb_klang_abholen(eb_spiel *s)
{
    const uint16_t klaenge = s->klaenge;

    s->klaenge = 0;
    return klaenge;
}

void eb_klang_stumm(eb_spiel *s)
{
    if (s->lautstaerke != 0) {
        s->lautstaerke_vorher = s->lautstaerke;
        s->lautstaerke = 0;
    } else {
        s->lautstaerke = (uint8_t)(s->lautstaerke_vorher != 0 ? s->lautstaerke_vorher : 1);
    }
}
