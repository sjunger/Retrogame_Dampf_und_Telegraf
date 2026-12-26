#include "eb_geld.h"

#include "eb_bank.h"

#define UNTERHALT_MAX 1000 /* Prozent, für sehr alte Loks */

int32_t eb_geld_addieren(int32_t a, int32_t b)
{
    if (b > 0 && a > EB_BETRAG_MAX - b) {
        return EB_BETRAG_MAX;
    }
    if (b < 0 && a < -EB_BETRAG_MAX - b) {
        return -EB_BETRAG_MAX;
    }
    return a + b;
}

void eb_geld_buchen(eb_firma *firma, uint8_t posten, int32_t betrag)
{
    firma->kasse = eb_geld_addieren(firma->kasse, betrag);
    firma->dieses_jahr[posten] = eb_geld_addieren(firma->dieses_jahr[posten], betrag);
}

uint16_t eb_geld_entfernung(const eb_ort *a, const eb_ort *b)
{
    const uint16_t dx = (uint16_t)(a->x > b->x ? a->x - b->x : b->x - a->x);
    const uint16_t dy = (uint16_t)(a->y > b->y ? a->y - b->y : b->y - a->y);

    return dx > dy ? (uint16_t)((dx * 8 + dy * 3) >> 3) : (uint16_t)((dy * 8 + dx * 3) >> 3);
}

int32_t eb_geld_erloes(const eb_welt *welt, uint8_t ware, uint8_t menge, uint8_t von,
                       uint8_t nach, uint16_t tage, uint16_t preis)
{
    const eb_spieldaten *d = welt->daten;
    const uint32_t verlust = (uint32_t)d->waren[ware].verlust * tage; /* Promille */
    uint32_t prozent;
    uint32_t wert;

    if (verlust >= 1000) {
        return 0;
    }
    prozent = (uint32_t)eb_geld_entfernung(&welt->staedte[von].ort, &welt->staedte[nach].ort) * 100
              / d->entfernung;
    if (prozent > d->entfernung_max) {
        prozent = d->entfernung_max;
    }
    wert = (uint32_t)preis * menge / 100;       /* höchstens 40000 */
    wert = wert * (1000 - verlust) / 1000;
    return (int32_t)(wert * prozent / 100);
}

static uint16_t alter(const eb_welt *welt, const eb_zug *zug)
{
    return (uint16_t)(welt->datum.jahr - zug->kaufjahr);
}

uint32_t eb_geld_zugunterhalt(const eb_welt *welt, const eb_zug *zug)
{
    const eb_spieldaten *d = welt->daten;
    const eb_lokart *lok = &d->lokarten[zug->lokart];
    const uint16_t jahre = alter(welt, zug);
    uint32_t prozent;

    if (jahre <= lok->lebensdauer) {
        prozent = (uint32_t)100 + (uint32_t)d->alterung * jahre / lok->lebensdauer;
    } else {
        prozent = (uint32_t)100 + d->alterung
                  + (uint32_t)d->alterung_danach * (uint16_t)(jahre - lok->lebensdauer);
    }
    if (prozent > UNTERHALT_MAX) {
        prozent = UNTERHALT_MAX;
    }
    return (uint32_t)lok->unterhalt * prozent / 100
           + (uint32_t)zug->anzahl_wagen * d->wagen_unterhalt;
}

int32_t eb_geld_zugwert(const eb_welt *welt, const eb_zug *zug)
{
    const eb_spieldaten *d = welt->daten;
    const eb_lokart *lok = &d->lokarten[zug->lokart];
    const uint16_t jahre = alter(welt, zug);
    uint32_t wert = 0;
    uint8_t i;

    /* Die Lok verliert bis zum Ende ihrer Lebensdauer den ganzen Wert */
    if (jahre < lok->lebensdauer) {
        wert = (uint32_t)lok->preis * (uint16_t)(lok->lebensdauer - jahre) / lok->lebensdauer;
    }
    for (i = 0; i < zug->anzahl_wagen; i++) {
        wert += d->waren[zug->wagen[i]].wagenpreis;
    }
    return (int32_t)(wert * d->zug_verkauf / 100);
}

/* Anteil eines Monats am Jahresbetrag. Zwölf Monate ergeben genau die Summe. */
static int32_t monatsanteil(const eb_welt *welt, uint32_t im_jahr)
{
    const uint32_t anteil = im_jahr / EB_MONATE_PRO_JAHR;
    const uint32_t rest = im_jahr - anteil * EB_MONATE_PRO_JAHR;

    return (int32_t)(anteil + (welt->datum.monat <= rest ? 1U : 0U));
}

static void monat(eb_welt *welt, uint8_t nummer)
{
    const eb_spieldaten *d = welt->daten;
    eb_firma *firma = &welt->firmen[nummer];
    eb_zug *zug = welt->zuege;
    uint16_t bahnhoefe = 0;
    int32_t zuege = 0;
    uint8_t i;

    /* Zinsen auf den Stand vor dem Unterhalt. Schulden durch 100 zuerst,
       damit nichts überläuft. */
    if (firma->kasse < 0) {
        eb_geld_buchen(firma, EB_POSTEN_ZINSEN,
                       -monatsanteil(welt, (uint32_t)(-firma->kasse) / 100 * d->schuldzins));
    }
    eb_geld_buchen(firma, EB_POSTEN_ZINSEN,
                   -monatsanteil(welt, eb_bank_jahreszins(welt, firma)));
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer == nummer + 1) {
            bahnhoefe++;
        }
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++, zug++) {
        if (zug->besitzer == nummer + 1) {
            const int32_t kosten = monatsanteil(welt, eb_geld_zugunterhalt(welt, zug));

            zug->kosten = eb_geld_addieren(zug->kosten, kosten);
            zuege += kosten;
        }
    }
    eb_geld_buchen(firma, EB_POSTEN_STRECKE,
                   -monatsanteil(welt, firma->gleise * d->gleis_unterhalt
                                           + (uint32_t)bahnhoefe * d->bahnhof_unterhalt));
    eb_geld_buchen(firma, EB_POSTEN_ZUEGE, -zuege);
}

void eb_geld_tick(eb_welt *welt)
{
    /* Ticks 1, 4, 7 und 10 im Monat. Städte rechnen auf 0, 3, 6 und so weiter. */
    const uint8_t stelle =
        (uint8_t)((uint8_t)(welt->datum.tag - 1) * EB_TICKS_PRO_TAG + welt->datum.viertel);
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (stelle == (uint8_t)(i * 3 + 1) && welt->firmen[i].aktiv) {
            monat(welt, i);
        }
    }
}

void eb_geld_jahreswechsel(eb_welt *welt)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        eb_firma *firma = &welt->firmen[i];

        if (firma->minusjahre < EB_PLEITE_JAHRE) {
            firma->minusjahre = firma->kasse < 0 ? (uint8_t)(firma->minusjahre + 1) : (uint8_t)0;
        }
        for (k = 0; k < EB_POSTEN; k++) {
            firma->letztes_jahr[k] = firma->dieses_jahr[k];
            firma->dieses_jahr[k] = 0;
        }
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        eb_zug *zug = &welt->zuege[i];

        zug->gewinn_vorjahr = eb_geld_addieren(zug->einnahmen, -zug->kosten);
        zug->einnahmen = 0;
        zug->kosten = 0;
    }
}
