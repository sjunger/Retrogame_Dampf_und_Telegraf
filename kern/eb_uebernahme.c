#include "eb_uebernahme.h"

#include "eb_boerse.h"
#include "eb_gegner.h"
#include "eb_geld.h"
#include "eb_kreuzung.h"
#include "eb_nachricht.h"
#include "eb_telegraf.h"
#include "eb_zug.h"

/* Gibt den Weg frei, den ein fahrender Zug belegt. Fahren mehrere hinter-
   einander, belegt der letzte auch die Felder der anderen. */
static void weg_freigeben(eb_welt *welt, const eb_zug *zug)
{
    eb_karte *karte = &welt->karte;
    uint16_t feld = zug->naechstes;

    if (zug->zustand != EB_ZUG_FAEHRT || zug->hinten != 0) {
        return;
    }
    if (zug->belegt) {
        eb_karte_freigeben(karte, zug->feld);
    }
    while (feld != zug->bis) {
        const uint8_t richtung = eb_karte_wegrichtung(karte, feld);

        eb_karte_freigeben(karte, feld);
        feld = eb_netz_schritt(feld, richtung);
    }
}

static void aufloesen(eb_welt *welt, uint8_t nummer)
{
    eb_firma *firma = &welt->firmen[nummer];
    uint8_t i;

    /* Erst alle Wege, dann alle Züge: Sie verweisen aufeinander */
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (welt->zuege[i].besitzer == nummer + 1) {
            weg_freigeben(welt, &welt->zuege[i]);
        }
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (welt->zuege[i].besitzer == nummer + 1) {
            if (welt->zuege[i].schwanz != 0) {
                eb_zug_abhaengen(welt, i);
            }
            eb_zug_leeren(&welt->zuege[i]);
        }
    }
    for (i = 0; i < EB_MAX_ANLEIHEN; i++) {
        firma->anleihen[i] = 0;
    }
    firma->anzahl_anleihen = 0;
    firma->kasse = 0;
    firma->wert_neujahr = 0;
    firma->aktiv = 0;
    eb_boerse_aufloesen(welt, nummer);
    welt->rueck.firma = 0;
    eb_gegner_abbrechen(welt, nummer);
}

void eb_uebernahme_neujahr(eb_welt *welt)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        const eb_firma *firma = &welt->firmen[i];

        if (firma->aktiv && firma->computer && firma->minusjahre >= EB_PLEITE_JAHRE) {
            aufloesen(welt, i);
        }
    }
}

uint8_t eb_uebernahme_moeglich(const eb_welt *welt, uint8_t firma)
{
    const eb_firma *f = &welt->firmen[firma];

    return (uint8_t)(!f->aktiv && f->minusjahre >= EB_PLEITE_JAHRE && f->gleise > 0);
}

/* So viele Anleihen beider Firmen zusammen sind zu viel */
static uint8_t ueberzaehlige(const eb_welt *welt, const eb_befehl *b)
{
    const uint8_t summe = (uint8_t)(welt->firmen[b->firma].anzahl_anleihen
                                    + welt->firmen[b->nummer].anzahl_anleihen);

    return (uint8_t)(summe > EB_MAX_ANLEIHEN ? summe - EB_MAX_ANLEIHEN : 0);
}

/* Der Käufer zahlt alle übrigen Aktionäre aus und gleicht Schulden aus, die
   sich nicht übernehmen lassen */
static uint8_t kauf_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const eb_firma *ziel = &welt->firmen[b->nummer];
    const uint8_t andere =
        (uint8_t)(EB_AKTIEN - ziel->aktien[b->firma] - ziel->aktien[b->nummer]);

    if (b->nummer == b->firma) {
        return EB_NICHTS_ZU_TUN;
    }
    if (ziel->aktien[b->firma] <= EB_AKTIEN / 2) {
        return EB_KEINE_MEHRHEIT;
    }
    *kosten = eb_geld_addieren(eb_boerse_mal(eb_boerse_preis(welt, b->nummer), andere),
                               (int32_t)((uint32_t)welt->daten->anleihe * ueberzaehlige(welt, b)));
    if (ziel->kasse < 0) {
        *kosten = eb_geld_addieren(*kosten, -ziel->kasse);
    }
    return EB_OK;
}

uint8_t eb_uebernahme_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten)
{
    const eb_spieldaten *d = welt->daten;
    uint16_t knoten = welt->netz.anzahl;
    uint32_t bahnhoefe = 0;
    uint8_t i;

    if (befehl->nummer >= EB_MAX_FIRMEN
        || (!welt->firmen[befehl->nummer].aktiv
            && !eb_uebernahme_moeglich(welt, befehl->nummer))) {
        return EB_NICHTS_ZU_TUN;
    }
    /* Kreuzungen der beiden Netze werden zu Weichen */
    for (i = 0; i < welt->anzahl_kreuzungen; i++) {
        const eb_kreuzung *k = &welt->kreuzungen[i];

        if (k->firma[0] + k->firma[1] == befehl->firma + befehl->nummer + 2
            && (k->firma[0] == befehl->firma + 1 || k->firma[1] == befehl->firma + 1)
            && eb_netz_ist_knoten(welt->karte.gleise[k->feld], 0)) {
            knoten++;
        }
    }
    if (knoten > EB_MAX_KNOTEN) {
        return EB_NETZ_VOLL;
    }
    if (welt->firmen[befehl->nummer].aktiv) {
        return kauf_planen(welt, befehl, kosten);
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer == befehl->nummer + 1) {
            bahnhoefe++;
        }
    }
    /* Durch 100 zuerst, damit nichts überläuft */
    *kosten = (int32_t)((welt->firmen[befehl->nummer].gleise * d->gleis[EB_EBENE] / 100
                         + bahnhoefe * d->bahnhof / 100)
                        * d->uebernahme);
    return EB_OK;
}

/* Kasse, Bücher und Anleihen gehen in der anderen Firma auf */
static void geld_uebertragen(eb_welt *welt, const eb_befehl *b)
{
    static const uint8_t betrieb[4] = {EB_POSTEN_ERLOES, EB_POSTEN_STRECKE, EB_POSTEN_ZUEGE,
                                       EB_POSTEN_ZINSEN};
    eb_firma *neu = &welt->firmen[b->firma];
    eb_firma *alt = &welt->firmen[b->nummer];
    const uint8_t zu_viel = ueberzaehlige(welt, b);
    int32_t rest = alt->kasse > 0 ? alt->kasse : 0; /* Schulden sind schon bezahlt */
    uint8_t i;

    /* Für den Firmenwert zählt der Gewinn beider Firmen */
    for (i = 0; i < 4; i++) {
        const uint8_t p = betrieb[i];

        neu->letztes_jahr[p] = eb_geld_addieren(neu->letztes_jahr[p], alt->letztes_jahr[p]);
        eb_geld_buchen(neu, p, alt->dieses_jahr[p]);
        rest = eb_geld_addieren(rest, -alt->dieses_jahr[p]);
    }
    eb_geld_buchen(neu, EB_POSTEN_AKTIEN, rest);
    for (i = 0; i < alt->anzahl_anleihen - zu_viel; i++) {
        neu->anleihen[neu->anzahl_anleihen++] = alt->anleihen[i];
    }
    for (i = 0; i < EB_MAX_ANLEIHEN; i++) {
        alt->anleihen[i] = 0;
    }
    alt->anzahl_anleihen = 0;
}

/* Zahlt die anderen Firmen aus und übernimmt die Aktien, die sie selbst hatte */
static void aktien_uebertragen(eb_welt *welt, const eb_befehl *b)
{
    const eb_firma *alt = &welt->firmen[b->nummer];
    const int32_t preis = eb_boerse_preis(welt, b->nummer);
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        eb_firma *firma = &welt->firmen[i];

        if (i == b->nummer) {
            continue;
        }
        if (i != b->firma && alt->aktien[i] > 0) {
            eb_geld_buchen(firma, EB_POSTEN_AKTIEN, eb_boerse_mal(preis, alt->aktien[i]));
        }
        firma->aktien[b->firma] = (uint8_t)(firma->aktien[b->firma] + firma->aktien[b->nummer]);
        if (i == b->firma && firma->aktien[i] > EB_AKTIEN / 2) {
            firma->aktien[i] = EB_AKTIEN / 2; /* der Rest kommt in den freien Handel */
        }
    }
    eb_boerse_aufloesen(welt, b->nummer);
}

/* Die Firma lebte noch: Alles außer der Strecke. Kasse und Bücher der alten
   Firma bleiben für ihre letzte Zeitung stehen. */
static void firma_uebertragen(eb_welt *welt, const eb_befehl *b)
{
    eb_firma *alt = &welt->firmen[b->nummer];
    uint8_t i;

    geld_uebertragen(welt, b);
    aktien_uebertragen(welt, b);
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (welt->zuege[i].besitzer == b->nummer + 1) {
            welt->zuege[i].besitzer = (uint8_t)(b->firma + 1);
        }
    }
    alt->wert_neujahr = 0;
    alt->minusjahre = 0;
    alt->aktiv = 0;
    alt->uebernommen = (uint8_t)(b->firma + 1);
    eb_gegner_abbrechen(welt, b->nummer);
}

void eb_uebernahme_ausfuehren(eb_welt *welt, const eb_befehl *befehl)
{
    const uint8_t lebt = welt->firmen[befehl->nummer].aktiv;
    uint8_t i;

    if (lebt) {
        firma_uebertragen(welt, befehl);
    }
    eb_kreuzung_uebertragen(welt, befehl->nummer, befehl->firma);
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer == befehl->nummer + 1) {
            welt->bahnhoefe[i].besitzer = (uint8_t)(befehl->firma + 1);
        }
    }
    welt->firmen[befehl->firma].gleise += welt->firmen[befehl->nummer].gleise;
    welt->firmen[befehl->nummer].gleise = 0;
    (void)eb_netz_aufbauen(&welt->netz, &welt->karte); /* passt, siehe Planung */
    eb_nachricht_wege(welt, befehl->nummer);
    eb_nachricht_wege(welt, befehl->firma);
    eb_telegraf_verbinden(welt);
    if (lebt) {
        eb_boerse_kurs(welt, befehl->firma);
    }
}
