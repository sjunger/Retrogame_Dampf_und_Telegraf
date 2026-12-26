#include "eb_bank.h"

#include "eb_boerse.h"
#include "eb_geld.h"
#include "eb_szenario.h"

void eb_bank_anlegen(eb_welt *welt)
{
    welt->konjunktur = EB_KONJUNKTUR_NORMAL;
    welt->aufwaerts = 1;
    eb_bank_grundpreise(welt);
}

/* Steigt und fällt in Wellen. Manchmal bleibt es ein Jahr, wie es ist,
   manchmal dreht der Trend vorzeitig. */
static void konjunktur(eb_welt *welt)
{
    const eb_spieldaten *d = welt->daten;
    const uint16_t wurf = eb_zufall_bis(&welt->zufall, 100);

    if (wurf < d->konjunktur_wechsel) {
        welt->konjunktur =
            (uint8_t)(welt->aufwaerts ? welt->konjunktur + 1 : welt->konjunktur - 1);
        if (welt->konjunktur == 0) {
            welt->aufwaerts = 1;
        } else if (welt->konjunktur == EB_KONJUNKTUR_STUFEN - 1) {
            welt->aufwaerts = 0;
        }
    } else if (wurf < (uint16_t)(d->konjunktur_wechsel + d->konjunktur_umkehr)
               && welt->konjunktur != 0 && welt->konjunktur != EB_KONJUNKTUR_STUFEN - 1) {
        welt->aufwaerts = (uint8_t)!welt->aufwaerts;
    }
}

/* Im Szenario geht es in manchen Jahren auf eine feste Stufe zu, auch dann
   höchstens eine im Jahr */
static void vorgabe(eb_welt *welt, uint8_t davor)
{
    const uint8_t ziel = eb_szenario_konjunktur(welt);

    if (ziel == EB_KEINE_VORGABE) {
        return;
    }
    welt->konjunktur = (uint8_t)(davor + (davor < ziel) - (davor > ziel));
    welt->aufwaerts = (uint8_t)(welt->konjunktur == 0
                                || (welt->konjunktur < EB_KONJUNKTUR_STUFEN - 1 && davor < ziel));
}

void eb_bank_jahreswechsel(eb_welt *welt)
{
    const uint8_t davor = welt->konjunktur;
    uint8_t i;

    konjunktur(welt);
    vorgabe(welt, davor);
    eb_bank_grundpreise(welt);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (welt->firmen[i].aktiv) {
            eb_firmenwert wert;

            eb_bank_wert(welt, i, &wert);
            welt->firmen[i].wert_neujahr = wert.summe;
        }
    }
}

uint8_t eb_bank_preise(const eb_welt *welt)
{
    const uint8_t stufe = (uint8_t)welt->daten->konjunktur_stufe;

    return (uint8_t)(100 - EB_KONJUNKTUR_NORMAL * stufe + welt->konjunktur * stufe);
}

void eb_bank_grundpreise(eb_welt *welt)
{
    const uint8_t prozent = eb_bank_preise(welt);
    uint8_t i;

    for (i = 0; i < EB_MAX_WAREN; i++) {
        welt->grundpreis[i] = (uint16_t)((uint32_t)welt->daten->waren[i].preis * prozent / 100);
    }
}

uint8_t eb_bank_zins(const eb_welt *welt)
{
    const uint8_t stufe = (uint8_t)welt->daten->anleihe_zinsstufe;
    const uint8_t hoechster =
        (uint8_t)(welt->daten->anleihe_zins + EB_KONJUNKTUR_NORMAL * stufe);
    const uint8_t weniger = (uint8_t)(welt->konjunktur * stufe);

    return hoechster > weniger ? (uint8_t)(hoechster - weniger) : (uint8_t)1;
}

uint32_t eb_bank_jahreszins(const eb_welt *welt, const eb_firma *firma)
{
    uint16_t prozent = 0;
    uint8_t i;

    for (i = 0; i < firma->anzahl_anleihen; i++) {
        prozent = (uint16_t)(prozent + firma->anleihen[i]);
    }
    return (uint32_t)welt->daten->anleihe * prozent / 100;
}

/* --- Firmenwert --- */

static int32_t schulden(const eb_welt *welt, const eb_firma *firma)
{
    return (int32_t)((uint32_t)welt->daten->anleihe * firma->anzahl_anleihen);
}

static int32_t streckenwert(const eb_welt *welt, uint8_t nummer)
{
    const eb_spieldaten *d = welt->daten;
    uint32_t bahnhoefe = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer == nummer + 1) {
            bahnhoefe++;
        }
    }
    /* Durch 100 zuerst, damit nichts überläuft */
    return (int32_t)((welt->firmen[nummer].gleise * d->gleis[EB_EBENE] / 100
                      + bahnhoefe * d->bahnhof / 100)
                     * d->wert_strecke);
}

int32_t eb_bank_gewinn(const eb_firma *firma)
{
    const int32_t *posten = firma->letztes_jahr;
    int32_t gewinn = eb_geld_addieren(posten[EB_POSTEN_ERLOES], posten[EB_POSTEN_STRECKE]);

    gewinn = eb_geld_addieren(gewinn, posten[EB_POSTEN_ZUEGE]);
    return eb_geld_addieren(gewinn, posten[EB_POSTEN_ZINSEN]);
}

static int32_t ertragswert(const eb_welt *welt, const eb_firma *firma)
{
    const uint16_t jahre = welt->daten->wert_ertrag;
    const int32_t gewinn = eb_bank_gewinn(firma);

    if (gewinn <= 0 || jahre == 0) {
        return 0;
    }
    return gewinn > EB_BETRAG_MAX / (int32_t)jahre ? EB_BETRAG_MAX : gewinn * (int32_t)jahre;
}

void eb_bank_wert(const eb_welt *welt, uint8_t nummer, eb_firmenwert *wert)
{
    const eb_firma *firma = &welt->firmen[nummer];
    uint8_t i;

    wert->kasse = firma->kasse;
    wert->strecke = streckenwert(welt, nummer);
    wert->zuege = 0;
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (welt->zuege[i].besitzer == nummer + 1) {
            wert->zuege += eb_geld_zugwert(welt, &welt->zuege[i]);
        }
    }
    wert->ertrag = ertragswert(welt, firma);
    wert->aktien = eb_boerse_besitz(welt, nummer);
    wert->anleihen = schulden(welt, firma);
    wert->summe = eb_geld_addieren(wert->kasse, wert->strecke);
    wert->summe = eb_geld_addieren(wert->summe, wert->zuege);
    wert->summe = eb_geld_addieren(wert->summe, wert->ertrag);
    wert->summe = eb_geld_addieren(wert->summe, wert->aktien);
    wert->summe = eb_geld_addieren(wert->summe, -wert->anleihen);
}

/* --- Anleihen --- */

uint8_t eb_bank_noch_moeglich(const eb_welt *welt, uint8_t nummer)
{
    const eb_spieldaten *d = welt->daten;
    const eb_firma *firma = &welt->firmen[nummer];
    const uint8_t frei = (uint8_t)(EB_MAX_ANLEIHEN - firma->anzahl_anleihen);
    eb_firmenwert wert;
    int32_t rahmen;

    eb_bank_wert(welt, nummer, &wert);
    rahmen = wert.summe / 100 * (int32_t)d->anleihe_rahmen
             - wert.anleihen;
    if (rahmen < (int32_t)d->anleihe) {
        return 0;
    }
    rahmen /= (int32_t)d->anleihe;
    return rahmen < frei ? (uint8_t)rahmen : frei;
}

uint8_t eb_bank_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten)
{
    *kosten = (int32_t)welt->daten->anleihe;
    if (befehl->art == EB_BEFEHL_ANLEIHE) {
        *kosten = -*kosten;
        return eb_bank_noch_moeglich(welt, befehl->firma) > 0 ? EB_OK : EB_KEIN_KREDIT;
    }
    return befehl->nummer < welt->firmen[befehl->firma].anzahl_anleihen ? EB_OK
                                                                        : EB_KEINE_ANLEIHE;
}

void eb_bank_ausfuehren(eb_welt *welt, const eb_befehl *befehl)
{
    eb_firma *firma = &welt->firmen[befehl->firma];
    uint8_t i;

    if (befehl->art == EB_BEFEHL_ANLEIHE) {
        firma->anleihen[firma->anzahl_anleihen++] = eb_bank_zins(welt);
        return;
    }
    firma->anzahl_anleihen--;
    for (i = befehl->nummer; i < firma->anzahl_anleihen; i++) {
        firma->anleihen[i] = firma->anleihen[i + 1];
    }
    firma->anleihen[firma->anzahl_anleihen] = 0;
}
