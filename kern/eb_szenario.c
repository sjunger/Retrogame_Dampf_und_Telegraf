#include "eb_szenario.h"

#include "eb_netz.h"
#include "eb_rang.h"

void eb_szenario_anlegen(eb_welt *welt)
{
    uint8_t i;

    welt->szenario = 0;
    for (i = 0; i < EB_MAX_AUFGABEN; i++) {
        welt->aufgaben[i] = EB_AUFGABE_OFFEN;
    }
}

uint8_t eb_szenario_planen(const eb_welt *welt)
{
    if (welt->tick != 0) {
        return EB_FALSCHER_TICK;
    }
    return welt->daten->szenario == 0 || welt->szenario != 0 ? EB_NICHTS_ZU_TUN : EB_OK;
}

void eb_szenario_beginnen(eb_welt *welt, uint8_t firma)
{
    welt->szenario = (uint8_t)(firma + 1);
}

/* --- Ereignisse --- */

void eb_szenario_ereignisse(eb_welt *welt)
{
    const uint8_t nummer = eb_szenario_ereignis(welt);

    if (nummer != EB_KEIN_EREIGNIS) {
        const eb_ereignis *e = &welt->daten->szenario->ereignisse[nummer];

        if (e->stadt < welt->anzahl_staedte) {
            eb_stadt *stadt = &welt->staedte[e->stadt];

            stadt->betriebe = (uint16_t)(stadt->betriebe | (1U << e->betrieb));
        }
    }
}

uint8_t eb_szenario_ereignis(const eb_welt *welt)
{
    uint8_t i;

    if (welt->szenario != 0) {
        for (i = 0; i < welt->daten->szenario->anzahl_ereignisse; i++) {
            if (welt->daten->szenario->ereignisse[i].jahr == welt->datum.jahr) {
                return i;
            }
        }
    }
    return EB_KEIN_EREIGNIS;
}

uint8_t eb_szenario_konjunktur(const eb_welt *welt)
{
    uint8_t i;

    if (welt->szenario != 0) {
        for (i = 0; i < welt->daten->szenario->anzahl_ereignisse; i++) {
            const eb_ereignis *e = &welt->daten->szenario->ereignisse[i];

            if (e->konjunktur != EB_KEINE_VORGABE && e->jahr <= welt->datum.jahr
                && welt->datum.jahr <= e->bis) {
                return e->konjunktur;
            }
        }
    }
    return EB_KEINE_VORGABE;
}

/* --- Aufgaben --- */

/* Führen eigene Gleise von einer Stadt zur anderen? */
static uint8_t verbunden(eb_welt *welt, uint8_t firma, uint8_t a, uint8_t b)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer != firma + 1 || welt->bahnhoefe[i].stadt != a) {
            continue;
        }
        for (k = 0; k < EB_MAX_BAHNHOEFE; k++) {
            if (welt->bahnhoefe[k].besitzer == firma + 1 && welt->bahnhoefe[k].stadt == b
                && eb_netz_richtung(&welt->netz, &welt->karte, welt->bahnhoefe[i].feld, k,
                                    welt->bahnhoefe[k].feld) != EB_KEINE_RICHTUNG) {
                return 1;
            }
        }
    }
    return 0;
}

static uint8_t staedte(const eb_welt *welt, uint8_t firma)
{
    uint8_t da[EB_MAX_STAEDTE];
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        da[i] = 0;
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &welt->bahnhoefe[i];

        if (b->besitzer == firma + 1 && b->stadt < EB_MAX_STAEDTE && !da[b->stadt]) {
            da[b->stadt] = 1;
            anzahl++;
        }
    }
    return anzahl;
}

static uint8_t am_telegraf(const eb_welt *welt, uint8_t firma)
{
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < welt->anzahl_staedte; i++) {
        anzahl = (uint8_t)(anzahl + (welt->am_draht[firma][i] != 0));
    }
    return anzahl;
}

int32_t eb_szenario_stand(eb_welt *welt, uint8_t aufgabe)
{
    const eb_aufgabe *a = &welt->daten->szenario->aufgaben[aufgabe];
    const uint8_t firma = (uint8_t)(welt->szenario - 1);

    switch (a->art) {
    case EB_AUFGABE_VERBINDEN:
        return verbunden(welt, firma, a->von, a->nach);
    case EB_AUFGABE_STAEDTE:
        return staedte(welt, firma);
    case EB_AUFGABE_TELEGRAF:
        return am_telegraf(welt, firma);
    case EB_AUFGABE_WERT:
        return welt->firmen[firma].wert_neujahr;
    default: /* EB_AUFGABE_ERSTER */
        return eb_rang_platz(welt, firma) == 1;
    }
}

static void pruefen(eb_welt *welt, uint8_t neujahr)
{
    const eb_szenario *s = welt->daten->szenario;
    uint8_t i;

    for (i = 0; i < s->anzahl_aufgaben; i++) {
        const eb_aufgabe *a = &s->aufgaben[i];
        const uint8_t ende = (uint8_t)(neujahr && welt->datum.jahr >= s->ende[a->etappe]);

        /* Wer der Erste ist, entscheidet sich erst am letzten Tag */
        if (welt->aufgaben[i] == EB_AUFGABE_OFFEN) {
            if ((ende || a->art != EB_AUFGABE_ERSTER) && eb_szenario_stand(welt, i) >= a->ziel) {
                welt->aufgaben[i] = EB_AUFGABE_ERLEDIGT;
            } else if (ende) {
                welt->aufgaben[i] = EB_AUFGABE_VERPASST;
            }
        }
    }
}

/* Wer pleite ist oder übernommen wurde, erledigt nichts mehr */
static uint8_t spielt(const eb_welt *welt)
{
    return (uint8_t)(welt->szenario != 0 && welt->firmen[welt->szenario - 1].aktiv);
}

void eb_szenario_neujahr(eb_welt *welt)
{
    if (spielt(welt)) {
        pruefen(welt, 1);
    }
}

void eb_szenario_tick(eb_welt *welt)
{
    /* Nicht am Monatsersten, da ist schon genug zu tun */
    if (welt->datum.tag == 2 && welt->datum.viertel == 1 && spielt(welt)) {
        pruefen(welt, 0);
    }
}

uint16_t eb_szenario_zieljahr(const eb_welt *welt)
{
    return welt->szenario != 0 ? welt->daten->szenario->ende[EB_ETAPPEN - 1]
                               : welt->daten->zieljahr;
}

uint8_t eb_szenario_etappenende(const eb_welt *welt)
{
    uint8_t i;

    for (i = 0; welt->szenario != 0 && i < EB_ETAPPEN; i++) {
        if (welt->daten->szenario->ende[i] == welt->datum.jahr) {
            return 1;
        }
    }
    return 0;
}

uint16_t eb_szenario_punkte(const eb_welt *welt)
{
    uint16_t summe = 0;
    uint8_t i;

    for (i = 0; welt->szenario != 0 && i < welt->daten->szenario->anzahl_aufgaben; i++) {
        if (welt->aufgaben[i] == EB_AUFGABE_ERLEDIGT) {
            summe = (uint16_t)(summe + welt->daten->szenario->aufgaben[i].punkte);
        }
    }
    return summe;
}

uint16_t eb_szenario_punkte_alle(const eb_szenario *szenario)
{
    uint16_t summe = 0;
    uint8_t i;

    for (i = 0; i < szenario->anzahl_aufgaben; i++) {
        summe = (uint16_t)(summe + szenario->aufgaben[i].punkte);
    }
    return summe;
}

uint8_t eb_szenario_gueltig(const eb_welt *welt)
{
    uint8_t i;

    if (welt->szenario > EB_MAX_FIRMEN || (welt->szenario != 0 && welt->daten->szenario == 0)) {
        return 0;
    }
    for (i = 0; i < EB_MAX_AUFGABEN; i++) {
        if (welt->aufgaben[i] > EB_AUFGABE_VERPASST) {
            return 0;
        }
    }
    return 1;
}
