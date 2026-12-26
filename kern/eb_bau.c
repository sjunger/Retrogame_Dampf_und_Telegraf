#include "eb_bau.h"

#include "eb_ausweiche.h"
#include "eb_kreuzung.h"
#include "eb_stadt.h"
#include "eb_telegraf.h"
#include "eb_zug.h"

static uint8_t gleis_da(const eb_karte *karte, uint16_t feld, uint8_t richtung)
{
    return (uint8_t)((karte->gleise[feld] >> richtung) & 1);
}

int32_t eb_bau_gleiskosten(const eb_welt *welt, uint16_t feld, uint8_t richtung)
{
    const uint16_t *preise = welt->daten->gleis;
    const uint16_t nachbar = eb_karte_nachbar(feld, richtung);
    const int32_t beide = (int32_t)preise[eb_karte_art(&welt->karte, feld)]
                        + (int32_t)preise[eb_karte_art(&welt->karte, nachbar)];

    /* Halber Preis je Feld, schräg mal 1,4 */
    return (richtung & 1) != 0 ? beide * 7 / 10 : beide / 2;
}

/* Kreuzt ein schräges Gleisstück ein anderes zwischen den Feldern? Das andere
   verbindet die beiden Felder links und rechts davon. */
static uint8_t kreuzt(const eb_karte *karte, uint16_t feld, uint8_t richtung)
{
    if ((richtung & 1) == 0) {
        return 0;
    }
    return gleis_da(karte, eb_karte_nachbar(feld, (uint8_t)(richtung - 1)),
                    (uint8_t)((richtung + 2) & 7));
}

/* Gehört dieses Gleisstück der Firma? */
static uint8_t eigenes(const eb_welt *welt, uint16_t feld, uint8_t richtung, uint8_t firma)
{
    return (uint8_t)((eb_kreuzung_gleise(welt, feld, firma) >> richtung) & 1);
}

/* Auf einer Kreuzung bleibt nie ein halbes Gleis: Reicht der Abriss nur bis
   dorthin, nimmt er das Stück auf der anderen Seite mit. */
static eb_befehl verlaengert(const eb_welt *welt, const eb_befehl *befehl)
{
    const uint8_t zurueck = (uint8_t)((befehl->richtung + 4) & 7);
    eb_befehl b = *befehl;
    uint16_t feld = eb_karte_feld(b.x, b.y);
    uint8_t i;

    if (b.art != EB_BEFEHL_GLEIS_ABRISS) {
        return b;
    }
    while (b.laenge < 255 && eb_karte_besitzer(&welt->karte, feld) == EB_KREUZUNG
           && eigenes(welt, feld, zurueck, b.firma)) {
        feld = eb_karte_nachbar(feld, zurueck);
        b.laenge++;
    }
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    for (i = 0; i < b.laenge; i++) {
        feld = eb_karte_nachbar(feld, b.richtung);
        if (feld == EB_KEIN_FELD) {
            return b; /* fällt beim Planen auf */
        }
    }
    while (b.laenge < 255 && eb_karte_besitzer(&welt->karte, feld) == EB_KREUZUNG
           && eigenes(welt, feld, b.richtung, b.firma)) {
        feld = eb_karte_nachbar(feld, b.richtung);
        b.laenge++;
    }
    return b;
}

/* Ändert sich die Zahl der Netzknoten, wenn das Feld diese Gleise bekommt? */
static int16_t knoten_mehr(const eb_welt *welt, uint8_t firma, uint16_t feld, uint8_t gleise)
{
    const eb_karte *karte = &welt->karte;
    const uint8_t halteplatz = eb_karte_halteplatz(karte, feld);

    if (eb_kreuzung_fremd(welt, feld, firma)) {
        return 0; /* Kreuzungen sind nie Knoten */
    }

    return (int16_t)((int16_t)eb_netz_ist_knoten(gleise, halteplatz)
                     - (int16_t)eb_netz_ist_knoten(karte->gleise[feld], halteplatz));
}

static uint8_t netz_voll(const eb_welt *welt, int16_t mehr)
{
    return (uint8_t)((int16_t)welt->netz.anzahl + mehr > EB_MAX_KNOTEN);
}

static uint8_t gleis_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const eb_karte *karte = &welt->karte;
    const uint8_t hin = (uint8_t)(1U << b->richtung);
    const uint8_t zurueck = (uint8_t)(1U << ((b->richtung + 4) & 7));
    uint16_t feld = eb_karte_feld(b->x, b->y);
    int16_t mehr = 0;
    uint8_t neu = 0;
    uint8_t von_hinten = 0; /* Gleis zum vorigen Feld */
    const uint8_t kreuzungen = eb_kreuzung_pruefen(welt, b);
    uint8_t i;

    if (kreuzungen != EB_OK) {
        return kreuzungen;
    }
    for (i = 0; i < b->laenge; i++) {
        const uint16_t nachbar = eb_karte_nachbar(feld, b->richtung);

        if (nachbar == EB_KEIN_FELD) {
            return EB_AUSSERHALB;
        }
        if (!gleis_da(karte, feld, b->richtung)) {
            if (kreuzt(karte, feld, b->richtung)) {
                return EB_GLEIS_KREUZT;
            }
            if (eb_karte_halteplatz(karte, feld) && eb_karte_halteplatz(karte, nachbar)) {
                return EB_ZU_DICHT;
            }
            *kosten += eb_bau_gleiskosten(welt, feld, b->richtung);
            neu = 1;
        }
        mehr = (int16_t)(mehr + knoten_mehr(welt, b->firma, feld,
                                            (uint8_t)(karte->gleise[feld] | von_hinten | hin)));
        von_hinten = zurueck;
        feld = nachbar;
    }
    if (!neu) {
        return EB_NICHTS_ZU_TUN;
    }
    mehr = (int16_t)(mehr + knoten_mehr(welt, b->firma, feld,
                                        (uint8_t)(karte->gleise[feld] | von_hinten)));
    return netz_voll(welt, mehr) ? EB_NETZ_VOLL : EB_OK;
}

/* Bleibt unter einem Halteplatz ein Gleis, wenn die Richtungen aus weg fehlen? */
static uint8_t bahnhof_im_weg(const eb_karte *karte, uint16_t feld, uint8_t weg)
{
    return (uint8_t)(eb_karte_halteplatz(karte, feld) && (karte->gleise[feld] & ~weg & 255) == 0);
}

/* Bliebe nach dem Abriss auf einer Kreuzung ein halbes Gleis? Das passiert nur,
   wenn verlaengert an die größte Länge stößt. */
static uint8_t halbes_gleis(const eb_welt *welt, const eb_befehl *b)
{
    const uint8_t zurueck = (uint8_t)((b->richtung + 4) & 7);
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint8_t i;

    if (eb_karte_besitzer(&welt->karte, feld) == EB_KREUZUNG
        && eigenes(welt, feld, zurueck, b->firma)) {
        return 1;
    }
    for (i = 0; i < b->laenge; i++) {
        feld = eb_karte_nachbar(feld, b->richtung);
    }
    return (uint8_t)(eb_karte_besitzer(&welt->karte, feld) == EB_KREUZUNG
                     && eigenes(welt, feld, b->richtung, b->firma));
}

static uint8_t abriss_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const eb_karte *karte = &welt->karte;
    const uint8_t hin = (uint8_t)(1U << b->richtung);
    const uint8_t zurueck = (uint8_t)(1U << ((b->richtung + 4) & 7));
    uint16_t feld = eb_karte_feld(b->x, b->y);
    int16_t mehr = 0;
    uint8_t gefunden = 0;
    uint8_t weg = 0; /* fällt auf dem aktuellen Feld weg */
    uint8_t geprueft = 0; /* 1 = Dieses Gleis gehört zu keiner Ausweichstelle */
    uint8_t i;

    for (i = 0; i < b->laenge; i++) {
        const uint16_t nachbar = eb_karte_nachbar(feld, b->richtung);

        if (nachbar == EB_KEIN_FELD) {
            return EB_AUSSERHALB;
        }
        if (gleis_da(karte, feld, b->richtung)) {
            if (!eigenes(welt, feld, b->richtung, b->firma)) {
                return EB_FREMDER_BESITZ;
            }
            if (eb_karte_belegt(karte, feld) || eb_karte_belegt(karte, nachbar)) {
                return EB_ZUG_IM_WEG;
            }
            /* Einmal je Gleis zwischen zwei Knoten */
            if (!geprueft && eb_ausweiche_braucht(karte, feld, b->richtung)) {
                return EB_BAHNHOF_IM_WEG;
            }
            geprueft = (uint8_t)!eb_netz_feld_ist_knoten(karte, nachbar);
            weg = (uint8_t)(weg | hin);
            *kosten += welt->daten->gleis_abriss;
            gefunden = 1;
        }
        if (weg != 0 && bahnhof_im_weg(karte, feld, weg)) {
            return EB_BAHNHOF_IM_WEG;
        }
        mehr = (int16_t)(mehr + knoten_mehr(welt, b->firma, feld,
                                            (uint8_t)(karte->gleise[feld] & ~weg)));
        weg = gleis_da(karte, feld, b->richtung) ? zurueck : 0;
        geprueft = (uint8_t)(geprueft && weg != 0);
        feld = nachbar;
    }
    if (weg != 0 && bahnhof_im_weg(karte, feld, weg)) {
        return EB_BAHNHOF_IM_WEG;
    }
    if (!gefunden) {
        return EB_NICHTS_ZU_TUN;
    }
    if (halbes_gleis(welt, b)) {
        return EB_FALSCHER_WERT;
    }
    mehr = (int16_t)(mehr + knoten_mehr(welt, b->firma, feld,
                                        (uint8_t)(karte->gleise[feld] & ~weg)));
    return netz_voll(welt, mehr) ? EB_NETZ_VOLL : EB_OK;
}

/* Kann hier ein Bahnhof stehen? */
static uint8_t platz_planen(const eb_welt *welt, const eb_befehl *b, uint16_t feld)
{
    const eb_karte *karte = &welt->karte;
    uint8_t r;

    if (eb_kreuzung_fremd(welt, feld, b->firma)) {
        return EB_FREMDER_BESITZ;
    }
    if (karte->gleise[feld] == 0) {
        return EB_KEIN_GLEIS;
    }
    if (eb_karte_halteplatz(karte, feld)) {
        return EB_NICHTS_ZU_TUN;
    }
    for (r = 0; r < 8; r++) {
        if (gleis_da(karte, feld, r)
            && eb_karte_halteplatz(karte, eb_karte_nachbar(feld, r))) {
            return EB_ZU_DICHT;
        }
    }
    if (!eb_netz_ist_knoten(karte->gleise[feld], 0) && netz_voll(welt, 1)) {
        return EB_NETZ_VOLL;
    }
    return EB_OK;
}

static uint8_t bahnhof_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const uint8_t ergebnis = platz_planen(welt, b, eb_karte_feld(b->x, b->y));
    uint8_t i;

    if (ergebnis != EB_OK) {
        return ergebnis;
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer == 0) {
            *kosten = welt->daten->bahnhof;
            return EB_OK;
        }
    }
    return EB_ZU_VIELE_BAHNHOEFE;
}

static uint8_t bahnhof_abriss_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const uint16_t feld = eb_karte_feld(b->x, b->y);

    if (!eb_karte_bahnhof(&welt->karte, feld)) {
        return EB_NICHTS_ZU_TUN;
    }
    if (eb_kreuzung_fremd(welt, feld, b->firma)) {
        return EB_FREMDER_BESITZ;
    }
    if (eb_zug_am_halteplatz(welt, feld)) {
        return EB_ZUG_IM_WEG;
    }
    if (eb_zug_faehrt_an(welt, eb_welt_bahnhof(welt, feld))) {
        return EB_IM_FAHRPLAN;
    }
    *kosten = welt->daten->bahnhof_abriss;
    return EB_OK;
}

static uint8_t ausweiche_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    uint16_t felder[EB_MAX_SIGNALE];
    uint8_t anzahl;
    const uint8_t ergebnis =
        eb_ausweiche_planen(welt, eb_karte_feld(b->x, b->y), b->firma, felder, &anzahl);

    *kosten = (int32_t)anzahl * (int32_t)welt->daten->ausweichstelle;
    return ergebnis;
}

static uint8_t ausweiche_abriss_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const uint16_t feld = eb_karte_feld(b->x, b->y);

    if (!eb_karte_ausweichstelle(&welt->karte, feld)) {
        return EB_NICHTS_ZU_TUN;
    }
    if (eb_kreuzung_fremd(welt, feld, b->firma)) {
        return EB_FREMDER_BESITZ;
    }
    if (eb_zug_am_halteplatz(welt, feld)) {
        return EB_ZUG_IM_WEG;
    }
    *kosten = welt->daten->ausweichstelle_abriss;
    return EB_OK;
}

uint8_t eb_bau_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten)
{
    eb_befehl laenger;

    *kosten = 0;
    if (befehl->y >= EB_KARTE_HOEHE) {
        return EB_AUSSERHALB;
    }
    switch (befehl->art) {
    case EB_BEFEHL_GLEIS:
    case EB_BEFEHL_GLEIS_ABRISS:
        if (befehl->richtung > 7 || befehl->laenge == 0) {
            return EB_FALSCHER_WERT;
        }
        laenger = verlaengert(welt, befehl);
        return befehl->art == EB_BEFEHL_GLEIS ? gleis_planen(welt, befehl, kosten)
                                              : abriss_planen(welt, &laenger, kosten);
    case EB_BEFEHL_BAHNHOF:
        return bahnhof_planen(welt, befehl, kosten);
    case EB_BEFEHL_BAHNHOF_ABRISS:
        return bahnhof_abriss_planen(welt, befehl, kosten);
    case EB_BEFEHL_AUSWEICHE:
        return ausweiche_planen(welt, befehl, kosten);
    case EB_BEFEHL_AUSWEICHE_ABRISS:
        return ausweiche_abriss_planen(welt, befehl, kosten);
    case EB_BEFEHL_LEITUNG:
    case EB_BEFEHL_LEITUNG_ABRISS:
        return eb_telegraf_planen(welt, befehl, kosten);
    default:
        return EB_UNBEKANNTER_BEFEHL;
    }
}

static void gleis_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    eb_karte *karte = &welt->karte;
    const uint8_t hin = (uint8_t)(1U << b->richtung);
    const uint8_t zurueck = (uint8_t)(1U << ((b->richtung + 4) & 7));
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint8_t i;

    for (i = 0; i < b->laenge; i++) {
        const uint16_t nachbar = eb_karte_nachbar(feld, b->richtung);

        if (!gleis_da(karte, feld, b->richtung)) {
            eb_kreuzung_gleis_setzen(welt, feld, b->firma, hin, 1);
            eb_kreuzung_gleis_setzen(welt, nachbar, b->firma, zurueck, 1);
            welt->firmen[b->firma].gleise++;
        }
        feld = nachbar;
    }
}

static void abriss_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    eb_karte *karte = &welt->karte;
    const uint8_t hin = (uint8_t)(1U << b->richtung);
    const uint8_t zurueck = (uint8_t)(1U << ((b->richtung + 4) & 7));
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint8_t i;

    for (i = 0; i < b->laenge; i++) {
        const uint16_t nachbar = eb_karte_nachbar(feld, b->richtung);

        if (gleis_da(karte, feld, b->richtung)) {
            eb_kreuzung_gleis_setzen(welt, feld, b->firma, hin, 0);
            eb_kreuzung_gleis_setzen(welt, nachbar, b->firma, zurueck, 0);
            welt->firmen[b->firma].gleise--;
        }
        feld = nachbar;
    }
}

static void bahnhof_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    const uint16_t feld = eb_karte_feld(b->x, b->y);
    uint8_t i = 0;

    /* Nummern bleiben fest, eine frei gewordene wird wieder benutzt */
    while (welt->bahnhoefe[i].besitzer != 0) {
        i++;
    }
    welt->bahnhoefe[i].feld = feld;
    welt->bahnhoefe[i].besitzer = (uint8_t)(b->firma + 1);
    welt->bahnhoefe[i].stadt = eb_stadt_nahe(welt, feld);
    eb_karte_bahnhof_setzen(&welt->karte, feld, 1);
}

static void bahnhof_abriss_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    const uint16_t feld = eb_karte_feld(b->x, b->y);
    const uint8_t nummer = eb_welt_bahnhof(welt, feld);

    welt->bahnhoefe[nummer].feld = 0;
    welt->bahnhoefe[nummer].besitzer = 0;
    welt->bahnhoefe[nummer].stadt = EB_KEINE_STADT;
    eb_karte_bahnhof_setzen(&welt->karte, feld, 0);
}

static void ausweiche_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    uint16_t felder[EB_MAX_SIGNALE];
    uint8_t anzahl, i;

    (void)eb_ausweiche_planen(welt, eb_karte_feld(b->x, b->y), b->firma, felder, &anzahl);
    for (i = 0; i < anzahl; i++) {
        eb_karte_ausweichstelle_setzen(&welt->karte, felder[i], 1);
        eb_netz_feld_geaendert(&welt->netz, &welt->karte, felder[i]);
    }
}

/* Meldet alle Felder, die der Befehl berührt hat */
static void netz_melden(eb_welt *welt, const eb_befehl *b)
{
    const uint8_t strecke =
        (uint8_t)(b->art == EB_BEFEHL_GLEIS || b->art == EB_BEFEHL_GLEIS_ABRISS);
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint8_t i;

    /* Beim Umbau erst entfernen, dann einfügen: So reicht der Platz immer */
    for (i = 0; strecke && i < b->laenge; i++) {
        if (!eb_netz_feld_ist_knoten(&welt->karte, feld)) {
            eb_netz_feld_geaendert(&welt->netz, &welt->karte, feld);
        }
        feld = eb_karte_nachbar(feld, b->richtung);
    }
    eb_netz_feld_geaendert(&welt->netz, &welt->karte, feld);
    feld = eb_karte_feld(b->x, b->y);
    for (i = 0; strecke && i < b->laenge; i++) {
        eb_netz_feld_geaendert(&welt->netz, &welt->karte, feld);
        feld = eb_karte_nachbar(feld, b->richtung);
    }
}

void eb_bau_ausfuehren(eb_welt *welt, const eb_befehl *kurz)
{
    const eb_befehl laenger = verlaengert(welt, kurz);
    const eb_befehl *befehl = &laenger;

    switch (befehl->art) {
    case EB_BEFEHL_GLEIS:
        gleis_ausfuehren(welt, befehl);
        break;
    case EB_BEFEHL_GLEIS_ABRISS:
        abriss_ausfuehren(welt, befehl);
        break;
    case EB_BEFEHL_BAHNHOF:
        bahnhof_ausfuehren(welt, befehl);
        break;
    case EB_BEFEHL_BAHNHOF_ABRISS:
        bahnhof_abriss_ausfuehren(welt, befehl);
        break;
    case EB_BEFEHL_AUSWEICHE:
        ausweiche_ausfuehren(welt, befehl);
        return;
    case EB_BEFEHL_AUSWEICHE_ABRISS:
        eb_karte_ausweichstelle_setzen(&welt->karte, eb_karte_feld(befehl->x, befehl->y), 0);
        break;
    case EB_BEFEHL_LEITUNG:
    case EB_BEFEHL_LEITUNG_ABRISS:
        eb_telegraf_ausfuehren(welt, befehl);
        return; /* das Streckennetz bleibt, wie es war */
    default:
        break;
    }
    netz_melden(welt, befehl);
}

static void feld_merken(const eb_welt *welt, eb_rueck *r, uint16_t feld)
{
    if (r->anzahl >= EB_RUECK_FELDER) {
        r->firma = 0; /* passt nicht: lieber gar nicht zurücknehmen */
        return;
    }
    r->feld[r->anzahl] = feld;
    r->gelaende[r->anzahl] = welt->karte.gelaende[feld];
    r->gleis[r->anzahl] = welt->karte.gleise[feld];
    r->besitz[r->anzahl] = welt->karte.besitz[feld];
    r->leitung[r->anzahl] = eb_karte_leitung(&welt->karte, feld);
    r->anzahl++;
}

void eb_bau_merken(eb_welt *welt, const eb_befehl *kurz)
{
    const eb_befehl laenger = verlaengert(welt, kurz);
    const eb_befehl *befehl = &laenger;
    eb_rueck *r = &welt->rueck;
    const eb_firma *firma = &welt->firmen[befehl->firma];
    const uint8_t strecke =
        (uint8_t)(befehl->art == EB_BEFEHL_GLEIS || befehl->art == EB_BEFEHL_GLEIS_ABRISS
                  || befehl->art == EB_BEFEHL_LEITUNG || befehl->art == EB_BEFEHL_LEITUNG_ABRISS);
    uint16_t feld = eb_karte_feld(befehl->x, befehl->y);
    uint8_t i;

    if (!strecke || befehl->nummer != 1 || r->firma != befehl->firma + 1
        || r->tick != welt->tick) {
        r->tick = welt->tick;
        r->firma = (uint8_t)(befehl->firma + 1);
        r->kasse = firma->kasse;
        r->posten = firma->dieses_jahr[EB_POSTEN_BAU];
        r->gleise = firma->gleise;
        r->anzahl = 0;
        r->bahnhof = EB_MAX_BAHNHOEFE;
        r->anzahl_kreuzungen = welt->anzahl_kreuzungen;
        for (i = 0; i < welt->anzahl_kreuzungen; i++) {
            r->kreuzungen[i] = welt->kreuzungen[i];
        }
    }
    if (befehl->art == EB_BEFEHL_BAHNHOF || befehl->art == EB_BEFEHL_BAHNHOF_ABRISS) {
        /* Beim Bau der erste freie Platz, wie in bahnhof_ausfuehren */
        r->bahnhof = 0;
        while (befehl->art == EB_BEFEHL_BAHNHOF ? welt->bahnhoefe[r->bahnhof].besitzer != 0
                                                : r->bahnhof != eb_welt_bahnhof(welt, feld)) {
            r->bahnhof++;
        }
        r->bahnhof_vorher = welt->bahnhoefe[r->bahnhof];
    }
    feld_merken(welt, r, feld);
    if (befehl->art == EB_BEFEHL_AUSWEICHE) {
        uint16_t felder[EB_MAX_SIGNALE];
        uint8_t anzahl;

        (void)eb_ausweiche_planen(welt, feld, befehl->firma, felder, &anzahl);
        for (i = 0; i < anzahl; i++) {
            feld_merken(welt, r, felder[i]);
        }
    }
    for (i = 0; strecke && i < befehl->laenge; i++) {
        feld = eb_karte_nachbar(feld, befehl->richtung);
        feld_merken(welt, r, feld);
    }
}

uint8_t eb_bau_rueck_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten)
{
    const eb_rueck *r = &welt->rueck;

    if (r->firma != befehl->firma + 1 || r->tick != welt->tick) {
        return EB_NICHTS_ZU_TUN;
    }
    *kosten = welt->firmen[befehl->firma].kasse - r->kasse;
    return EB_OK;
}

void eb_bau_rueck_ausfuehren(eb_welt *welt)
{
    eb_rueck *r = &welt->rueck;
    eb_firma *firma = &welt->firmen[r->firma - 1];
    uint16_t i;

    /* Rückwärts: Ein Feld kann doppelt vorkommen, der älteste Stand gilt */
    for (i = r->anzahl; i > 0; i--) {
        const uint16_t feld = r->feld[i - 1];

        welt->karte.gelaende[feld] = r->gelaende[i - 1];
        welt->karte.gleise[feld] = r->gleis[i - 1];
        welt->karte.besitz[feld] = r->besitz[i - 1];
        eb_karte_leitung_setzen(&welt->karte, feld, r->leitung[i - 1]);
    }
    welt->anzahl_kreuzungen = r->anzahl_kreuzungen;
    for (i = 0; i < r->anzahl_kreuzungen; i++) {
        welt->kreuzungen[i] = r->kreuzungen[i];
    }
    if (r->bahnhof < EB_MAX_BAHNHOEFE) {
        welt->bahnhoefe[r->bahnhof] = r->bahnhof_vorher;
    }
    firma->kasse = r->kasse;
    firma->dieses_jahr[EB_POSTEN_BAU] = r->posten;
    firma->gleise = r->gleise;
    r->firma = 0;
    /* Das Netz passte vor dem Auftrag, also passt es wieder */
    (void)eb_netz_aufbauen(&welt->netz, &welt->karte);
}
