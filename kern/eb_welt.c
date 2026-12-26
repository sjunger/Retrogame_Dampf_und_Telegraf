#include "eb_welt.h"

#include <stddef.h>

#include "eb_bank.h"
#include "eb_bau.h"
#include "eb_boerse.h"
#include "eb_gegner.h"
#include "eb_geld.h"
#include "eb_nachricht.h"
#include "eb_rang.h"
#include "eb_stadt.h"
#include "eb_szenario.h"
#include "eb_telegraf.h"
#include "eb_uebernahme.h"
#include "eb_zug.h"

uint32_t eb_welt_groesse(void)
{
    return (uint32_t)sizeof(eb_welt);
}

/* Ausrichtung, die der Compiler für die Struktur vorsieht: 2 auf dem 68000,
   4 auf den Desktop-Geräten. Globale Variablen erfüllen sie immer. */
typedef struct {
    uint8_t davor;
    eb_welt welt;
} ausrichtung;
#define AUSRICHTUNG offsetof(ausrichtung, welt)

eb_welt *eb_welt_anlegen(void *speicher, uint32_t groesse, uint32_t startwert,
                         const eb_spieldaten *daten)
{
    eb_welt *welt = speicher;
    eb_ort orte[EB_MAX_STAEDTE];
    uint16_t i;
    uint8_t k;

    if (speicher == NULL || daten == NULL || groesse < eb_welt_groesse()
        || (uintptr_t)speicher % AUSRICHTUNG != 0) {
        return NULL;
    }

    welt->daten = daten;
    welt->daten_kennung = eb_spieldaten_kennung(daten);
    welt->tick = 0;
    eb_kalender_start(&welt->datum, daten->startjahr);
    eb_zufall_start(&welt->zufall, startwert);
    eb_bank_anlegen(welt);
    if (daten->karte == NULL) {
        welt->anzahl_staedte = eb_karte_erzeugen(&welt->karte, &welt->zufall, orte);
    } else if (eb_karte_laden(&welt->karte, daten->karte)) {
        welt->anzahl_staedte = daten->karte->anzahl_staedte;
    } else {
        return NULL;
    }

    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        eb_stadt *stadt = &welt->staedte[i];
        const uint8_t belegt = (uint8_t)(i < welt->anzahl_staedte);

        if (belegt && daten->karte != NULL) {
            stadt->ort = daten->karte->staedte[i].ort;
            stadt->einwohner = daten->karte->staedte[i].einwohner;
            continue;
        }
        stadt->ort.x = belegt ? orte[i].x : 0;
        stadt->ort.y = belegt ? orte[i].y : 0;
        stadt->einwohner = belegt ? (int32_t)1000 + eb_zufall_bis(&welt->zufall, 9000) : 0;
    }
    eb_stadt_anlegen(welt);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        welt->firmen[i].kasse = 0;
        welt->firmen[i].gleise = 0;
        welt->firmen[i].aktiv = 0;
        welt->firmen[i].computer = 0;
        welt->stufe[i] = EB_STUFE_SCHWER;
        welt->firmen[i].minusjahre = 0;
        welt->firmen[i].wert_neujahr = 0;
        welt->firmen[i].anzahl_anleihen = 0;
        welt->firmen[i].uebernommen = 0;
        eb_boerse_aufloesen(welt, (uint8_t)i);
        for (k = 0; k < EB_MAX_ANLEIHEN; k++) {
            welt->firmen[i].anleihen[k] = 0;
        }
        for (k = 0; k < EB_POSTEN; k++) {
            welt->firmen[i].dieses_jahr[k] = 0;
            welt->firmen[i].letztes_jahr[k] = 0;
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        welt->bahnhoefe[i].feld = 0;
        welt->bahnhoefe[i].besitzer = 0;
        welt->bahnhoefe[i].stadt = EB_KEINE_STADT;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        eb_zug_leeren(&welt->zuege[i]);
        welt->wagen_weiter[i] = 0;
    }
    eb_nachricht_anlegen(welt);
    eb_rang_anlegen(welt);
    eb_szenario_anlegen(welt);
    for (i = 0; i < EB_WAGEN_LISTEN; i++) {
        welt->wagen_liste[i] = 0;
    }
    eb_netz_leeren(&welt->netz);
    welt->rueck.firma = 0;
    welt->anzahl_kreuzungen = 0;
    eb_gegner_anlegen(welt);
    return welt;
}

uint8_t eb_welt_bahnhof(const eb_welt *welt, uint16_t feld)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer != 0 && welt->bahnhoefe[i].feld == feld) {
            break;
        }
    }
    return i;
}

uint16_t eb_welt_heute(const eb_welt *welt)
{
    return (uint16_t)(welt->tick >> 2);
}

static uint8_t bankbefehl(const eb_befehl *befehl)
{
    return (uint8_t)(befehl->art == EB_BEFEHL_ANLEIHE
                     || befehl->art == EB_BEFEHL_ANLEIHE_ZURUECK);
}

static uint8_t boersenbefehl(const eb_befehl *befehl)
{
    return (uint8_t)(befehl->art == EB_BEFEHL_AKTIEN_KAUFEN
                     || befehl->art == EB_BEFEHL_AKTIEN_VERKAUFEN);
}

static uint8_t leitungsbefehl(const eb_befehl *befehl)
{
    return (uint8_t)(befehl->art == EB_BEFEHL_LEITUNG || befehl->art == EB_BEFEHL_LEITUNG_ABRISS);
}

/* Alles, was sich mit "Rückgängig" zurücknehmen lässt */
static uint8_t baubefehl(const eb_befehl *befehl)
{
    return (uint8_t)((befehl->art < EB_BEFEHL_ZUG_KAUFEN && befehl->art != EB_BEFEHL_GRUENDEN)
                     || leitungsbefehl(befehl));
}

uint8_t eb_welt_vorschau(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten)
{
    const eb_firma *firma;
    uint8_t ergebnis;

    *kosten = 0;
    if (befehl->tick != welt->tick) {
        return EB_FALSCHER_TICK;
    }
    if (befehl->firma >= EB_MAX_FIRMEN) {
        return EB_FALSCHE_FIRMA;
    }
    firma = &welt->firmen[befehl->firma];
    if (befehl->art == EB_BEFEHL_GRUENDEN) {
        /* Eine Firma, die pleite war oder übernommen wurde, entsteht nicht noch einmal */
        if (firma->aktiv || firma->minusjahre >= EB_PLEITE_JAHRE || firma->uebernommen) {
            return EB_SCHON_GEGRUENDET;
        }
        return befehl->wert > EB_CHARAKTERE || befehl->nummer >= EB_STUFEN ? EB_FALSCHER_WERT : EB_OK;
    }

    /* Alles Weitere darf nur eine gegründete Firma */
    if (!firma->aktiv) {
        return EB_FALSCHE_FIRMA;
    }
    if (firma->minusjahre >= EB_PLEITE_JAHRE) {
        return EB_PLEITE;
    }
    if (befehl->art == EB_BEFEHL_SZENARIO) {
        return eb_szenario_planen(welt);
    }
    if (befehl->art == EB_BEFEHL_RUECKGAENGIG) {
        return eb_bau_rueck_planen(welt, befehl, kosten);
    }
    if (bankbefehl(befehl)) {
        ergebnis = eb_bank_planen(welt, befehl, kosten);
    } else if (boersenbefehl(befehl)) {
        ergebnis = eb_boerse_planen(welt, befehl, kosten);
    } else if (befehl->art == EB_BEFEHL_UEBERNEHMEN) {
        ergebnis = eb_uebernahme_planen(welt, befehl, kosten);
    } else if (!baubefehl(befehl)) {
        ergebnis = eb_zug_planen(welt, befehl, kosten);
    } else {
        ergebnis = eb_bau_planen(welt, befehl, kosten);
    }
    if (ergebnis != EB_OK) {
        *kosten = 0;
        return ergebnis;
    }
    return *kosten > 0 && *kosten > firma->kasse ? EB_ZU_WENIG_GELD : EB_OK;
}

uint8_t eb_welt_befehl(eb_welt *welt, const eb_befehl *befehl)
{
    int32_t kosten;
    const uint8_t ergebnis = eb_welt_vorschau(welt, befehl, &kosten);
    eb_firma *firma;

    if (ergebnis != EB_OK) {
        return ergebnis;
    }
    firma = &welt->firmen[befehl->firma];
    if (befehl->art == EB_BEFEHL_RUECKGAENGIG) {
        eb_bau_rueck_ausfuehren(welt);
        eb_nachricht_wege(welt, befehl->firma);
        welt->draht_alt = 1;
        return EB_OK;
    }
    if (baubefehl(befehl)) {
        eb_bau_merken(welt, befehl);
    } else {
        /* Ein Zug könnte schon auf dem neuen Bahnhof stehen */
        welt->rueck.firma = 0;
    }
    if (befehl->art == EB_BEFEHL_GRUENDEN) {
        firma->aktiv = 1;
        firma->computer = befehl->wert;
        welt->stufe[befehl->firma] = befehl->nummer;
        firma->kasse = welt->daten->startkapital;
        firma->wert_neujahr = firma->kasse;
        firma->kurs = firma->kasse / EB_AKTIEN;
        eb_nachricht_gruenden(welt, befehl->firma);
        eb_rang_gruenden(welt, befehl->firma);
        return EB_OK;
    }
    if (befehl->art == EB_BEFEHL_SZENARIO) {
        eb_szenario_beginnen(welt, befehl->firma);
        return EB_OK;
    }
    if (bankbefehl(befehl)) {
        eb_geld_buchen(firma, EB_POSTEN_ANLEIHEN, -kosten);
        eb_bank_ausfuehren(welt, befehl);
    } else if (boersenbefehl(befehl)) {
        eb_geld_buchen(firma, EB_POSTEN_AKTIEN, -kosten);
        eb_boerse_ausfuehren(welt, befehl);
    } else if (befehl->art == EB_BEFEHL_UEBERNEHMEN) {
        eb_geld_buchen(firma,
                       welt->firmen[befehl->nummer].aktiv ? EB_POSTEN_AKTIEN : EB_POSTEN_BAU,
                       -kosten);
        eb_uebernahme_ausfuehren(welt, befehl);
    } else if (!baubefehl(befehl)) {
        eb_geld_buchen(firma, EB_POSTEN_FAHRZEUGE, -kosten);
        eb_zug_ausfuehren(welt, befehl);
    } else {
        eb_geld_buchen(firma, EB_POSTEN_BAU, -kosten);
        eb_bau_ausfuehren(welt, befehl);
        if (befehl->art == EB_BEFEHL_BAHNHOF || befehl->art == EB_BEFEHL_BAHNHOF_ABRISS) {
            eb_nachricht_wege(welt, befehl->firma);
            welt->draht_alt = 1;
        } else if (leitungsbefehl(befehl)) {
            welt->draht_alt = 1;
        }
    }
    return EB_OK;
}

void eb_welt_tick(eb_welt *welt)
{
    /* Einmal für alle Aufträge seit dem vorigen Tick: Die Suche über die ganze Karte
       dauert auf dem 68000 bis zu einer Sekunde */
    if (welt->draht_alt) {
        eb_telegraf_verbinden(welt);
    }
    welt->tick++;
    if ((eb_kalender_weiter(&welt->datum) & EB_NEUES_JAHR) != 0) {
        eb_geld_jahreswechsel(welt);
        eb_boerse_neujahr(welt);
        eb_bank_jahreswechsel(welt);
        eb_uebernahme_neujahr(welt);
        eb_rang_neujahr(welt);
        eb_szenario_ereignisse(welt);
        eb_szenario_neujahr(welt);
    }
    eb_stadt_tick(welt);
    eb_geld_tick(welt);
    eb_boerse_tick(welt);
    eb_zug_tick(welt);
    eb_nachricht_tick(welt);
    eb_gegner_tick(welt);
    eb_szenario_tick(welt);
}
