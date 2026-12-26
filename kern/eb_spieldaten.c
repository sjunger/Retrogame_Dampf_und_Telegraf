#include "eb_spieldaten.h"

#include <stddef.h>

#include "eb_crc32.h"
#include "eb_kern.h"

static uint32_t posten_crc(uint32_t crc, const eb_posten *posten)
{
    crc = eb_crc32_u8(crc, posten->ware);
    return eb_crc32_u8(crc, posten->menge);
}

static uint32_t szenario_crc(uint32_t crc, const eb_szenario *szenario)
{
    uint8_t i;

    for (i = 0; i < EB_ETAPPEN; i++) {
        crc = eb_crc32_u16(crc, szenario->ende[i]);
    }
    for (i = 0; i < szenario->anzahl_aufgaben; i++) {
        const eb_aufgabe *a = &szenario->aufgaben[i];

        crc = eb_crc32_i32(crc, a->ziel);
        crc = eb_crc32_u8(crc, a->art);
        crc = eb_crc32_u8(crc, a->etappe);
        crc = eb_crc32_u8(crc, a->punkte);
        crc = eb_crc32_u8(crc, a->von);
        crc = eb_crc32_u8(crc, a->nach);
    }
    for (i = 0; i < szenario->anzahl_ereignisse; i++) {
        const eb_ereignis *e = &szenario->ereignisse[i];

        crc = eb_crc32_u16(crc, e->jahr);
        crc = eb_crc32_u16(crc, e->bis);
        crc = eb_crc32_u8(crc, e->konjunktur);
        crc = eb_crc32_u8(crc, e->stadt);
        crc = eb_crc32_u8(crc, e->betrieb);
    }
    return crc;
}

/* Preise vor Regelstand 19 */
#define SIGNAL_ALT 1500
#define SIGNAL_ABRISS_ALT 200

static uint32_t kennung_rechnen(const eb_spieldaten *daten, uint16_t signal, uint16_t signal_abriss)
{
    uint32_t crc = EB_CRC32_START;
    uint8_t i, k;

    crc = eb_crc32_i32(crc, daten->startkapital);
    crc = eb_crc32_u16(crc, daten->startjahr);
    crc = eb_crc32_u16(crc, daten->endjahr);
    crc = eb_crc32_u16(crc, daten->zieljahr);
    for (i = 0; i < EB_GELAENDE_ARTEN; i++) {
        crc = eb_crc32_u16(crc, daten->gleis[i]);
    }
    crc = eb_crc32_u16(crc, daten->gleis_abriss);
    crc = eb_crc32_u16(crc, daten->gleis_unterhalt);
    crc = eb_crc32_u16(crc, daten->bahnhof);
    crc = eb_crc32_u16(crc, daten->bahnhof_unterhalt);
    crc = eb_crc32_u16(crc, daten->bahnhof_abriss);
    crc = eb_crc32_u16(crc, signal);
    crc = eb_crc32_u16(crc, signal_abriss);
    crc = eb_crc32_u16(crc, daten->tempo_massstab);
    crc = eb_crc32_u16(crc, daten->steigung);
    crc = eb_crc32_u16(crc, daten->aufenthalt);
    crc = eb_crc32_u16(crc, daten->zug_verkauf);
    crc = eb_crc32_u16(crc, daten->leergewicht);
    crc = eb_crc32_u16(crc, daten->einzugsgebiet);
    crc = eb_crc32_u16(crc, daten->lager_monate);
    crc = eb_crc32_u16(crc, daten->fuhrwerke);
    crc = eb_crc32_u16(crc, daten->wachstum_ab);
    crc = eb_crc32_u16(crc, daten->wachstum);
    crc = eb_crc32_u16(crc, daten->schrumpfen);
    crc = eb_crc32_u16(crc, daten->entfernung);
    crc = eb_crc32_u16(crc, daten->entfernung_max);
    crc = eb_crc32_u16(crc, daten->alterung);
    crc = eb_crc32_u16(crc, daten->alterung_danach);
    crc = eb_crc32_u16(crc, daten->wagen_unterhalt);
    crc = eb_crc32_u16(crc, daten->schuldzins);
    crc = eb_crc32_u16(crc, daten->anleihe);
    crc = eb_crc32_u16(crc, daten->anleihe_rahmen);
    crc = eb_crc32_u16(crc, daten->anleihe_zins);
    crc = eb_crc32_u16(crc, daten->anleihe_zinsstufe);
    crc = eb_crc32_u16(crc, daten->konjunktur_stufe);
    crc = eb_crc32_u16(crc, daten->konjunktur_wechsel);
    crc = eb_crc32_u16(crc, daten->konjunktur_umkehr);
    crc = eb_crc32_u16(crc, daten->wert_strecke);
    crc = eb_crc32_u16(crc, daten->wert_ertrag);
    crc = eb_crc32_u16(crc, daten->postkutsche);
    crc = eb_crc32_u16(crc, daten->telegraf_ab);
    crc = eb_crc32_u16(crc, daten->leitung_gleis);
    crc = eb_crc32_u16(crc, daten->leitung_feld);
    crc = eb_crc32_u16(crc, daten->telegraf_abstand);
    crc = eb_crc32_u16(crc, daten->uebernahme);
    crc = eb_crc32_u16(crc, daten->aktien_jahr);
    crc = eb_crc32_u16(crc, daten->spesen);
    crc = eb_crc32_u16(crc, daten->dividende);
    crc = eb_crc32_u8(crc, daten->anzahl_waren);
    crc = eb_crc32_u8(crc, daten->anzahl_betriebsarten);
    crc = eb_crc32_u8(crc, daten->anzahl_lokarten);
    for (i = 0; i < daten->anzahl_waren; i++) {
        const eb_ware *w = &daten->waren[i];

        crc = eb_crc32_u16(crc, w->preis);
        crc = eb_crc32_u16(crc, w->wagenpreis);
        crc = eb_crc32_u8(crc, w->verlust);
        crc = eb_crc32_u8(crc, w->gewicht);
        crc = eb_crc32_u8(crc, w->erzeugt);
        crc = eb_crc32_u8(crc, w->verbraucht);
    }
    for (i = 0; i < daten->anzahl_betriebsarten; i++) {
        const eb_betriebsart *b = &daten->betriebsarten[i];

        for (k = 0; k < EB_MAX_EINGAENGE; k++) {
            crc = posten_crc(crc, &b->eingang[k]);
        }
        crc = posten_crc(crc, &b->ausgang);
    }
    for (i = 0; i < daten->anzahl_lokarten; i++) {
        const eb_lokart *l = &daten->lokarten[i];

        crc = eb_crc32_u16(crc, l->ab_jahr);
        crc = eb_crc32_u16(crc, l->bis_jahr);
        crc = eb_crc32_u16(crc, l->zugkraft);
        crc = eb_crc32_u16(crc, l->preis);
        crc = eb_crc32_u16(crc, l->unterhalt);
        crc = eb_crc32_u8(crc, l->tempo);
        crc = eb_crc32_u8(crc, l->lebensdauer);
    }
    for (i = 0; i < EB_CHARAKTERE; i++) {
        const eb_charakter *g = &daten->gegner[i];

        crc = eb_crc32_u32(crc, (uint32_t)g->reserve);
        crc = eb_crc32_u32(crc, (uint32_t)g->tilgen_ab);
        crc = eb_crc32_u32(crc, (uint32_t)g->boerse_ab);
        crc = eb_crc32_u8(crc, g->jahre);
        crc = eb_crc32_u8(crc, g->zins_bis);
        crc = eb_crc32_u8(crc, g->modern_ab);
        crc = eb_crc32_u8(crc, g->einwohner);
        crc = eb_crc32_u8(crc, g->fracht);
        crc = eb_crc32_u8(crc, g->eigene);
        crc = eb_crc32_u8(crc, g->anteil);
    }
    for (i = 0; i < EB_STUFEN; i++) {
        crc = eb_crc32_u16(crc, daten->stufen[i].beginn);
        crc = eb_crc32_u16(crc, daten->stufen[i].pause);
        crc = eb_crc32_u16(crc, daten->stufen[i].zuege);
        crc = eb_crc32_u16(crc, daten->stufen[i].aktien);
    }
    if (daten->karte != NULL) {
        crc = eb_crc32_u32(crc, daten->karte->kennung);
    }
    if (daten->szenario != NULL) {
        crc = szenario_crc(crc, daten->szenario);
    }
    return eb_crc32_ende(crc);
}

uint32_t eb_spieldaten_kennung(const eb_spieldaten *daten)
{
    return kennung_rechnen(daten, daten->ausweichstelle, daten->ausweichstelle_abriss);
}

uint8_t eb_spieldaten_passen(const eb_spieldaten *daten, uint32_t kennung, uint16_t regelstand,
                             uint32_t gespeichert)
{
    return (uint8_t)(regelstand >= 19 /* seitdem gelten die heutigen Preise */
                         ? gespeichert == kennung
                         : gespeichert == kennung_rechnen(daten, SIGNAL_ALT, SIGNAL_ABRISS_ALT));
}
