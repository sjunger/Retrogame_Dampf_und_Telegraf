#include "eb_boerse.h"

#include "eb_bank.h"
#include "eb_geld.h"

#define KURS_MINDESTENS 10 /* Taler, auch wenn die Firma nichts mehr wert ist */

int32_t eb_boerse_mal(int32_t betrag, uint8_t anzahl)
{
    if (anzahl > 0 && betrag > EB_BETRAG_MAX / (int32_t)anzahl) {
        return EB_BETRAG_MAX;
    }
    return betrag * (int32_t)anzahl;
}

uint8_t eb_boerse_frei(const eb_welt *welt, uint8_t firma)
{
    uint8_t frei = EB_AKTIEN;
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        frei = (uint8_t)(frei - welt->firmen[firma].aktien[i]);
    }
    return frei;
}

/* Preis einer Aktie, wenn schon so viele vergeben sind. Der Kurs ist höchstens
   40 Millionen, siehe eb_boerse_kurs. */
static int32_t stueckpreis(int32_t kurs, uint8_t vergeben)
{
    return kurs + (int32_t)((uint32_t)kurs * vergeben / 100);
}

int32_t eb_boerse_preis(const eb_welt *welt, uint8_t firma)
{
    return stueckpreis(welt->firmen[firma].kurs, (uint8_t)(EB_AKTIEN - eb_boerse_frei(welt, firma)));
}

int32_t eb_boerse_besitz(const eb_welt *welt, uint8_t firma)
{
    int32_t summe = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        /* Eigene Aktien zählen nicht, sonst machte sich die Firma selbst wertvoll */
        if (i != firma && welt->firmen[i].aktien[firma] > 0) {
            summe = eb_geld_addieren(
                summe, eb_boerse_mal(welt->firmen[i].kurs, welt->firmen[i].aktien[firma]));
        }
    }
    return summe;
}

void eb_boerse_kurs(eb_welt *welt, uint8_t nummer)
{
    eb_firma *firma = &welt->firmen[nummer];
    eb_firmenwert wert;

    eb_bank_wert(welt, nummer, &wert);
    /* Mindestens die Hälfte gehört nicht der Firma selbst */
    firma->kurs = wert.summe / (int32_t)(EB_AKTIEN - firma->aktien[nummer]);
    if (firma->kurs < KURS_MINDESTENS) {
        firma->kurs = KURS_MINDESTENS;
    }
}

void eb_boerse_tick(eb_welt *welt)
{
    /* Ticks 2, 5, 8 und 11 im Monat, jeweils nach der Abrechnung der Firma */
    const uint8_t stelle =
        (uint8_t)((uint8_t)(welt->datum.tag - 1) * EB_TICKS_PRO_TAG + welt->datum.viertel);
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (stelle == (uint8_t)(i * 3 + 2) && welt->firmen[i].aktiv) {
            eb_boerse_kurs(welt, i);
        }
    }
}

/* Ein Teil des Betriebsgewinns geht an die Aktionäre. Auf eigene Aktien zahlt
   die Firma nichts, und sie macht dafür keine Schulden. */
static void dividende(eb_welt *welt, uint8_t nummer)
{
    eb_firma *firma = &welt->firmen[nummer];
    const int32_t gewinn = eb_bank_gewinn(firma);
    int32_t je_aktie, summe;
    uint8_t i;

    if (gewinn <= 0) {
        return;
    }
    je_aktie = gewinn / 100 * (int32_t)welt->daten->dividende / EB_AKTIEN;
    summe = je_aktie * (int32_t)(EB_AKTIEN - firma->aktien[nummer]);
    if (summe == 0 || firma->kasse < summe) {
        return;
    }
    eb_geld_buchen(firma, EB_POSTEN_DIVIDENDEN, -summe);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (i != nummer && firma->aktien[i] > 0) {
            eb_geld_buchen(&welt->firmen[i], EB_POSTEN_DIVIDENDEN,
                           je_aktie * (int32_t)firma->aktien[i]);
        }
    }
}

void eb_boerse_neujahr(eb_welt *welt)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        for (k = 0; k < EB_MAX_FIRMEN; k++) {
            welt->firmen[i].gekauft[k] = 0;
        }
        if (welt->firmen[i].aktiv) {
            dividende(welt, i);
        }
    }
}

void eb_boerse_aufloesen(eb_welt *welt, uint8_t firma)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        welt->firmen[firma].aktien[i] = 0;
        welt->firmen[firma].gekauft[i] = 0;
        welt->firmen[i].aktien[firma] = 0;
        welt->firmen[i].gekauft[firma] = 0;
    }
    welt->firmen[firma].kurs = 0;
}

/* --- Handel --- */

uint8_t eb_boerse_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const uint8_t kauf = (uint8_t)(b->art == EB_BEFEHL_AKTIEN_KAUFEN);
    const eb_firma *ziel;
    int32_t summe = 0;
    int32_t spesen;
    uint8_t vergeben, hat, i;

    if (b->nummer >= EB_MAX_FIRMEN || !welt->firmen[b->nummer].aktiv) {
        return EB_FALSCHE_FIRMA;
    }
    if (b->anzahl == 0 || b->anzahl > EB_AKTIEN) {
        return EB_FALSCHER_WERT;
    }
    ziel = &welt->firmen[b->nummer];
    hat = ziel->aktien[b->firma];
    vergeben = (uint8_t)(EB_AKTIEN - eb_boerse_frei(welt, b->nummer));
    if (kauf) {
        if (b->nummer == b->firma && hat + b->anzahl > EB_AKTIEN / 2) {
            return EB_EIGENE_GENUG;
        }
        if (vergeben + b->anzahl > EB_AKTIEN) {
            return EB_KEINE_AKTIEN;
        }
        if (ziel->gekauft[b->firma] + b->anzahl > welt->daten->aktien_jahr) {
            return EB_JAHRESGRENZE;
        }
    } else if (hat < b->anzahl) {
        return EB_KEINE_AKTIEN;
    }
    /* Jede gekaufte Aktie macht die nächste teurer, jede verkaufte billiger */
    for (i = 0; i < b->anzahl; i++) {
        summe = eb_geld_addieren(
            summe, stueckpreis(ziel->kurs,
                               (uint8_t)(kauf ? vergeben + i : vergeben - 1 - i)));
    }
    spesen = summe / 100 * (int32_t)welt->daten->spesen;
    *kosten = kauf ? eb_geld_addieren(summe, spesen) : spesen - summe;
    return EB_OK;
}

void eb_boerse_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    eb_firma *ziel = &welt->firmen[b->nummer];

    if (b->art == EB_BEFEHL_AKTIEN_KAUFEN) {
        ziel->aktien[b->firma] = (uint8_t)(ziel->aktien[b->firma] + b->anzahl);
        ziel->gekauft[b->firma] = (uint8_t)(ziel->gekauft[b->firma] + b->anzahl);
    } else {
        ziel->aktien[b->firma] = (uint8_t)(ziel->aktien[b->firma] - b->anzahl);
    }
}
