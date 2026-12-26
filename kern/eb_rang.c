#include "eb_rang.h"

#include "eb_szenario.h"

static void merken(eb_welt *welt, uint8_t firma)
{
    const uint16_t jahr = (uint16_t)(welt->datum.jahr - welt->daten->startjahr);
    int32_t wert = welt->firmen[firma].wert_neujahr / 1000;

    if (jahr >= EB_MAX_VERLAUF) {
        return;
    }
    if (wert > 32000) {
        wert = 32000;
    } else if (wert < -32000) {
        wert = -32000;
    }
    welt->verlauf[firma][jahr] = (int16_t)wert;
}

void eb_rang_anlegen(eb_welt *welt)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        welt->firmen[i].platz = 0;
        for (k = 0; k < EB_MAX_VERLAUF; k++) {
            welt->verlauf[i][k] = 0;
        }
    }
}

void eb_rang_gruenden(eb_welt *welt, uint8_t firma)
{
    merken(welt, firma);
}

void eb_rang_neujahr(eb_welt *welt)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        merken(welt, i);
        if (welt->datum.jahr == eb_szenario_zieljahr(welt)) {
            welt->firmen[i].platz = eb_rang_platz(welt, i);
        }
    }
}

uint8_t eb_rang_platz(const eb_welt *welt, uint8_t firma)
{
    uint8_t platz = 1;
    uint8_t i;

    if (!welt->firmen[firma].aktiv) {
        return 0;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (welt->firmen[i].aktiv
            && welt->firmen[i].wert_neujahr > welt->firmen[firma].wert_neujahr) {
            platz++;
        }
    }
    return platz;
}

uint8_t eb_rang_anzahl(const eb_welt *welt)
{
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        anzahl = (uint8_t)(anzahl + (welt->firmen[i].aktiv != 0));
    }
    return anzahl;
}

uint8_t eb_rang_jahre(const eb_welt *welt)
{
    const uint16_t jahre = (uint16_t)(welt->datum.jahr - welt->daten->startjahr + 1);

    return jahre < EB_MAX_VERLAUF ? (uint8_t)jahre : (uint8_t)EB_MAX_VERLAUF;
}
