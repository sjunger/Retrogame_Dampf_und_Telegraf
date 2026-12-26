#include "eb_stadt.h"

#include <stddef.h>

#define MENGE_MAX ((uint32_t)60000)
#define EINWOHNER_MIN ((int32_t)500)
#define EINWOHNER_MAX ((int32_t)500000)
#define MONATE_OHNE_ZUG 12 /* so lange nach dem letzten Zug gilt sie als angebunden */
#define ZWEITER_BETRIEB 40 /* Prozent der Städte haben zwei */

static uint16_t begrenzt(uint32_t menge)
{
    return (uint16_t)(menge > MENGE_MAX ? MENGE_MAX : menge);
}

uint16_t eb_stadt_preis(uint16_t grundpreis, uint16_t vorrat, uint16_t bedarf)
{
    const uint16_t mindestens = (uint16_t)((grundpreis + 3) >> 2);
    uint16_t preis;

    if (bedarf == 0) {
        return 0;
    }
    /* Höchstens 2 * 20000 * 60000, passt in 32 Bit */
    preis = (uint16_t)((uint32_t)2 * grundpreis * bedarf / ((uint32_t)bedarf + vorrat));
    return preis < mindestens ? mindestens : preis;
}

/* Was die Stadt selbst herstellt, zählt beim Preis wie Vorrat. Post und
   Reisende nicht, die wollen weg. */
static void preis_setzen(const eb_welt *welt, eb_stadt *stadt, uint8_t ware)
{
    const eb_spieldaten *d = welt->daten;
    uint32_t menge = stadt->vorrat[ware];

    if (d->waren[ware].erzeugt == 0) {
        menge += stadt->angebot[ware];
    }
    stadt->preis[ware] =
        eb_stadt_preis(welt->grundpreis[ware], begrenzt(menge), stadt->bedarf[ware]);
}

static void bedarf_rechnen(const eb_welt *welt, eb_stadt *stadt)
{
    const eb_spieldaten *d = welt->daten;
    uint32_t bedarf[EB_MAX_WAREN];
    uint8_t i, k;

    for (i = 0; i < d->anzahl_waren; i++) {
        const uint8_t verbraucht = d->waren[i].verbraucht;

        /* Werte gelten je 10000 Einwohner: mal 100 für Hundertstel */
        bedarf[i] = verbraucht == 0 ? 0 : (uint32_t)stadt->einwohner * verbraucht / 100;
    }
    for (i = 0; i < d->anzahl_betriebsarten; i++) {
        if (((stadt->betriebe >> i) & 1) != 0) {
            for (k = 0; k < EB_MAX_EINGAENGE; k++) {
                const eb_posten *p = &d->betriebsarten[i].eingang[k];

                bedarf[p->ware] += (uint32_t)p->menge * EB_LADUNG;
            }
        }
    }
    for (i = 0; i < d->anzahl_waren; i++) {
        stadt->bedarf[i] = begrenzt(bedarf[i]);
    }
}

/* Verbraucht den Monatsbedarf, soweit er da ist. Eigene Erzeugnisse decken
   ihn zuerst. deckung in Prozent, Ergebnis: Versorgung der Einwohner */
static uint8_t verbrauchen(const eb_spieldaten *d, eb_stadt *stadt, uint8_t *deckung)
{
    uint16_t summe = 0;
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < d->anzahl_waren; i++) {
        const uint16_t bedarf = stadt->bedarf[i];

        deckung[i] = 0;
        if (bedarf == 0) {
            continue;
        }
        /* Post und Reisende wollen in eine andere Stadt */
        if (d->waren[i].erzeugt == 0 && stadt->vorrat[i] < bedarf && stadt->angebot[i] > 0) {
            const uint16_t fehlt = (uint16_t)(bedarf - stadt->vorrat[i]);
            const uint16_t menge = stadt->angebot[i] < fehlt ? stadt->angebot[i] : fehlt;

            stadt->angebot[i] = (uint16_t)(stadt->angebot[i] - menge);
            stadt->vorrat[i] = (uint16_t)(stadt->vorrat[i] + menge);
        }
        if (stadt->vorrat[i] >= bedarf) {
            deckung[i] = 100;
            stadt->vorrat[i] = (uint16_t)(stadt->vorrat[i] - bedarf);
        } else {
            deckung[i] = (uint8_t)((uint32_t)stadt->vorrat[i] * 100 / bedarf);
            stadt->vorrat[i] = 0;
        }
        if (d->waren[i].verbraucht > 0) {
            summe = (uint16_t)(summe + deckung[i]);
            anzahl++;
        }
    }
    return anzahl == 0 ? 0 : (uint8_t)(summe / anzahl);
}

/* Einwohner und Betriebe stellen her. Ist das Lager voll, ruht die Arbeit. */
static void herstellen(const eb_spieldaten *d, eb_stadt *stadt, const uint8_t *deckung)
{
    uint32_t neu[EB_MAX_WAREN];
    uint8_t i, k;

    for (i = 0; i < d->anzahl_waren; i++) {
        const uint8_t erzeugt = d->waren[i].erzeugt;

        neu[i] = erzeugt == 0 ? 0 : (uint32_t)stadt->einwohner * erzeugt / 100;
    }
    for (i = 0; i < d->anzahl_betriebsarten; i++) {
        const eb_betriebsart *b = &d->betriebsarten[i];
        uint8_t auslastung = 100;

        if (((stadt->betriebe >> i) & 1) == 0) {
            continue;
        }
        for (k = 0; k < EB_MAX_EINGAENGE; k++) {
            if (b->eingang[k].menge > 0 && deckung[b->eingang[k].ware] < auslastung) {
                auslastung = deckung[b->eingang[k].ware];
            }
        }
        neu[b->ausgang.ware] += (uint32_t)b->ausgang.menge * auslastung;
    }
    for (i = 0; i < d->anzahl_waren; i++) {
        const uint32_t menge = begrenzt(neu[i]);

        if (menge > 0 && stadt->angebot[i] < menge * d->lager_monate) {
            stadt->angebot[i] = begrenzt(stadt->angebot[i] + menge);
        }
    }
}

static void wachsen(const eb_spieldaten *d, eb_stadt *stadt)
{
    const uint8_t ab = (uint8_t)d->wachstum_ab;

    if (stadt->versorgung > ab) {
        /* Volles Wachstum bei 100 Prozent Versorgung */
        const uint16_t rate = (uint16_t)((uint16_t)(d->wachstum * (uint16_t)(stadt->versorgung - ab))
                                         / (uint16_t)(100 - ab));

        stadt->wachstum_rest += stadt->einwohner * (int32_t)rate;
    } else if (stadt->ohne_zug >= MONATE_OHNE_ZUG) {
        stadt->wachstum_rest -= stadt->einwohner * (int32_t)d->schrumpfen;
    }
    stadt->einwohner += stadt->wachstum_rest / 10000;
    stadt->wachstum_rest %= 10000;
    if (stadt->einwohner < EINWOHNER_MIN) {
        stadt->einwohner = EINWOHNER_MIN;
    } else if (stadt->einwohner > EINWOHNER_MAX) {
        stadt->einwohner = EINWOHNER_MAX;
    }
    if (stadt->ohne_zug < MONATE_OHNE_ZUG) {
        stadt->ohne_zug++;
    }
}

/* Fuhrwerke und Postkutschen bringen jeden Monat unterschiedlich viel */
static void fuhrwerke(eb_welt *welt, eb_stadt *stadt)
{
    const eb_spieldaten *d = welt->daten;
    uint8_t i;

    for (i = 0; i < d->anzahl_waren; i++) {
        const uint16_t bedarf = stadt->bedarf[i];

        if (bedarf != 0 && stadt->vorrat[i] < bedarf) {
            const uint16_t prozent = eb_zufall_bis(&welt->zufall, (uint16_t)(d->fuhrwerke + 1));

            stadt->vorrat[i] = begrenzt(stadt->vorrat[i] + (uint32_t)bedarf * prozent / 100);
        }
        preis_setzen(welt, stadt, i);
    }
}

static void monat(eb_welt *welt, eb_stadt *stadt)
{
    uint8_t deckung[EB_MAX_WAREN];

    stadt->versorgung = verbrauchen(welt->daten, stadt, deckung);
    herstellen(welt->daten, stadt, deckung);
    wachsen(welt->daten, stadt);
    bedarf_rechnen(welt, stadt);
    fuhrwerke(welt, stadt);
}

void eb_stadt_anlegen(eb_welt *welt)
{
    const uint8_t arten = welt->daten->anzahl_betriebsarten;
    uint16_t i;
    uint8_t w;

    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        eb_stadt *stadt = &welt->staedte[i];

        stadt->wachstum_rest = 0;
        stadt->betriebe = 0;
        stadt->versorgung = 0;
        stadt->ohne_zug = 0;
        for (w = 0; w < EB_MAX_WAREN; w++) {
            stadt->angebot[w] = 0;
            stadt->vorrat[w] = 0;
            stadt->bedarf[w] = 0;
            stadt->preis[w] = 0;
        }
        if (i >= welt->anzahl_staedte) {
            continue;
        }
        if (welt->daten->karte != NULL) {
            stadt->betriebe = welt->daten->karte->staedte[i].betriebe;
        } else if (arten > 0) {
            /* Reihum, damit jeder Betrieb gleich oft vorkommt. Die Orte sind zufällig. */
            stadt->betriebe = (uint16_t)(1U << (i % arten));
            if (eb_zufall_bis(&welt->zufall, 100) < ZWEITER_BETRIEB) {
                stadt->betriebe =
                    (uint16_t)(stadt->betriebe | (1U << eb_zufall_bis(&welt->zufall, arten)));
            }
        }
        bedarf_rechnen(welt, stadt);
        monat(welt, stadt);
        stadt->ohne_zug = 0;
    }
}

void eb_stadt_tick(eb_welt *welt)
{
    /* 0 bis 119: Tick im Monat. Jede dritte Stelle gehört einer Stadt. */
    const uint8_t stelle =
        (uint8_t)((uint8_t)(welt->datum.tag - 1) * EB_TICKS_PRO_TAG + welt->datum.viertel);
    const uint8_t nummer = (uint8_t)(stelle / 3);

    if ((uint8_t)(nummer * 3) == stelle && nummer < welt->anzahl_staedte) {
        monat(welt, &welt->staedte[nummer]);
    }
}

uint8_t eb_stadt_nahe(const eb_welt *welt, uint16_t feld)
{
    const int16_t x = (int16_t)(feld & 255);
    const int16_t y = (int16_t)(feld >> 8);
    const int16_t weit = (int16_t)welt->daten->einzugsgebiet;
    uint8_t i;

    /* Städte liegen so weit auseinander, dass höchstens eine passt */
    for (i = 0; i < welt->anzahl_staedte; i++) {
        const int16_t dx = (int16_t)(x - welt->staedte[i].ort.x);
        const int16_t dy = (int16_t)(y - welt->staedte[i].ort.y);

        if (dx <= weit && dx >= -weit && dy <= weit && dy >= -weit) {
            return i;
        }
    }
    return EB_KEINE_STADT;
}

uint8_t eb_stadt_abholen(eb_welt *welt, uint8_t nummer, uint8_t ware, uint8_t hoechstens)
{
    eb_stadt *stadt = &welt->staedte[nummer];
    const uint8_t menge =
        stadt->angebot[ware] < hoechstens ? (uint8_t)stadt->angebot[ware] : hoechstens;

    if (menge > 0) {
        stadt->angebot[ware] = (uint16_t)(stadt->angebot[ware] - menge);
        preis_setzen(welt, stadt, ware);
        stadt->ohne_zug = 0;
    }
    return menge;
}

uint8_t eb_stadt_liefern(eb_welt *welt, uint8_t nummer, uint8_t ware, uint8_t menge)
{
    eb_stadt *stadt = &welt->staedte[nummer];

    if (stadt->bedarf[ware] == 0) {
        return 0;
    }
    stadt->vorrat[ware] = begrenzt((uint32_t)stadt->vorrat[ware] + menge);
    preis_setzen(welt, stadt, ware);
    stadt->ohne_zug = 0;
    return 1;
}
