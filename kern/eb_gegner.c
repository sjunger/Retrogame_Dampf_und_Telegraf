#include "eb_gegner.h"

#include "eb_ausweiche.h"
#include "eb_bank.h"
#include "eb_boerse.h"
#include "eb_geld.h"
#include "eb_kreuzung.h"
#include "eb_nachricht.h"
#include "eb_netz.h"
#include "eb_stadt.h"
#include "eb_wegsuche.h"
#include "eb_zug.h"

/* Woran die Planung gerade arbeitet. Je Tick ein Schritt. */
#define RUHE 0
#define DURCHSICHT 1 /* Welche Züge sind alt oder machen Verlust? */
#define ABLOESEN 2   /* wartet, bis der Zug im Bahnhof steht, und verkauft ihn */
#define BANK 3
#define PAAR 4    /* sucht das nächste Städtepaar */
#define HINWEG 5  /* bewertet die Waren von a nach b */
#define RUECKWEG 6
#define WAGEN 7   /* stellt den Zug zusammen, vergleicht oder kauft ihn */
#define WAEHLEN 8
#define SUCHEN 9  /* Wegsuche */
#define KOSTEN 10 /* Was kostet der gefundene Weg? */
#define BAUEN 11
#define BOERSE 12 /* Was tun mit Geld, das gerade niemand braucht? */
#define SCHRITTE 13

#define GEDULD 2000         /* Ticks, so lange wartet er auf einen Zug */
#define AUSWEICHEN_ALLE 16  /* Felder. Mit 12 gewinnt der Spieler seltener, siehe probespiel */
#define MEIDEN_WEG 5        /* Jahre, wenn es keinen Weg gibt */
#define MEIDEN_GELD 1       /* Jahre, wenn es zu teuer war */
#define WEITESTE (EB_SUCHFENSTER - 2 * EB_SUCHE_RAND)
#define PAKET 10            /* Aktien, so viele kauft er höchstens auf einmal */
#define GEFAHR 20           /* Aktien in einer fremden Hand, ab dann schützt er sich */
#define KEIN_BAHNHOF EB_MAX_BAHNHOEFE

/* Ein Lager reicht für so viele Tage, siehe lager_monate */
#define LAGERTAGE(d) ((uint16_t)((d)->lager_monate * EB_TAGE_PRO_MONAT))

static uint8_t befehl(eb_welt *welt, eb_befehl *b, uint8_t art, uint16_t feld)
{
    b->tick = welt->tick;
    b->firma = welt->planung.firma;
    b->art = art;
    b->x = (uint8_t)(feld & 255);
    b->y = (uint8_t)(feld >> 8);
    return eb_welt_befehl(welt, b);
}

static eb_firma *eigene(eb_welt *welt)
{
    return &welt->firmen[welt->planung.firma];
}

/* Wie die planende Firma entscheidet */
static const eb_charakter *charakter(const eb_welt *welt)
{
    return &welt->daten->gegner[welt->firmen[welt->planung.firma].computer - 1];
}

/* Was die Schwierigkeitsstufe dieser Firma vorgibt */
static const eb_stufe *stufe(const eb_welt *welt, uint8_t firma)
{
    return &welt->daten->stufen[welt->stufe[firma]];
}

static void meiden(eb_welt *welt, uint8_t stadt, uint8_t jahre)
{
    welt->planung.meiden[welt->planung.firma][stadt] = (uint16_t)(welt->datum.jahr + jahre);
}

static void ruhen(eb_welt *welt)
{
    welt->planung.schritt = RUHE;
    welt->planung.seit = eb_welt_heute(welt);
}

/* --- Beginn --- */

/* In welcher Stadt hat die Firma welchen Bahnhof? */
static void bahnhoefe_merken(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        p->bahnhof[i] = KEIN_BAHNHOF;
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &welt->bahnhoefe[i];

        if (b->besitzer == p->firma + 1 && b->stadt != EB_KEINE_STADT) {
            p->bahnhof[b->stadt] = i;
            anzahl++;
        }
    }
    p->neues_netz = (uint8_t)(anzahl == 0 || p->sackgasse[p->firma]);
}

/* Stärkste Lok im Angebot, an Tempo mal Zugkraft gemessen */
static uint8_t beste_lok(const eb_welt *welt)
{
    const eb_spieldaten *d = welt->daten;
    uint32_t wert = 0;
    uint8_t beste = 0;
    uint8_t i;

    for (i = 0; i < d->anzahl_lokarten; i++) {
        const eb_lokart *lok = &d->lokarten[i];

        if (lok->ab_jahr <= welt->datum.jahr && welt->datum.jahr <= lok->bis_jahr
            && (uint32_t)lok->tempo * lok->zugkraft > wert) {
            wert = (uint32_t)lok->tempo * lok->zugkraft;
            beste = i;
        }
    }
    return beste;
}

/* Der nächste Gegner kommt an die Reihe */
static void beginnen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    const uint16_t heute = eb_welt_heute(welt);
    const uint16_t gewartet = (uint16_t)(heute - p->seit);
    uint8_t i;

    /* Auf "Schwer" ist die Pause am kürzesten. Das spart meistens die Schleife. */
    if (gewartet < welt->daten->stufen[EB_STUFE_SCHWER].pause) {
        return;
    }
    for (i = 1; i <= EB_MAX_FIRMEN; i++) {
        const uint8_t nummer = (uint8_t)((p->firma + i) % EB_MAX_FIRMEN);
        const eb_firma *firma = &welt->firmen[nummer];

        if (firma->aktiv && firma->computer) {
            if (gewartet < stufe(welt, nummer)->pause || heute < stufe(welt, nummer)->beginn) {
                return;
            }
            p->firma = nummer;
            p->schritt = DURCHSICHT;
            p->zug = 0;
            p->zuege = 0;
            p->lok = beste_lok(welt);
            bahnhoefe_merken(welt);
            return;
        }
    }
}

/* --- Alte Züge --- */

#define BEHALTEN 0
#define VERKAUFEN 1
#define ERSETZEN 2

static uint8_t beurteilen(eb_welt *welt, const eb_zug *zug)
{
    const eb_spieldaten *d = welt->daten;
    const uint16_t alter = (uint16_t)(welt->datum.jahr - zug->kaufjahr);
    const eb_lokart *neue = &d->lokarten[welt->planung.lok];

    if (zug->anzahl_halte < 2) {
        return VERKAUFEN;
    }
    if (alter >= 2 && zug->gewinn_vorjahr < 0 && alter < d->lokarten[zug->lokart].lebensdauer) {
        return VERKAUFEN;
    }
    if ((alter >= d->lokarten[zug->lokart].lebensdauer
         || (alter >= charakter(welt)->modern_ab && zug->lokart != welt->planung.lok))
        && eigene(welt)->kasse >= charakter(welt)->reserve + (int32_t)neue->preis) {
        return ERSETZEN;
    }
    return BEHALTEN;
}

/* Vier Plätze je Tick */
static void durchsehen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    uint8_t i;

    for (i = 0; i < 4 && p->zug < EB_MAX_ZUEGE; i++, p->zug++) {
        const eb_zug *zug = &welt->zuege[p->zug];

        if (zug->besitzer == p->firma + 1) {
            p->urteil = beurteilen(welt, zug);
            if (p->urteil != BEHALTEN) {
                p->schritt = ABLOESEN;
                p->warten = GEDULD;
                return;
            }
            p->zuege++;
        }
    }
    if (p->zug == EB_MAX_ZUEGE) {
        p->schritt = BANK;
    }
}

static void bewerten(eb_planung *p, uint8_t a, uint8_t b, uint8_t kaufen)
{
    p->a = a;
    p->b = b;
    p->kaufen = kaufen;
    p->schritt = HINWEG;
}

static void abloesen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    const eb_zug *zug = &welt->zuege[p->zug];
    const uint8_t halte = zug->anzahl_halte;
    const uint8_t a = welt->bahnhoefe[zug->halte[0]].stadt;
    const uint8_t b = welt->bahnhoefe[zug->halte[1]].stadt;
    eb_befehl verkauf = {0};

    if (p->warten == 0) {
        ruhen(welt);
        return;
    }
    p->warten--;
    if (zug->zustand == EB_ZUG_FAEHRT) {
        return;
    }
    verkauf.nummer = p->zug;
    if (befehl(welt, &verkauf, EB_BEFEHL_ZUG_VERKAUFEN, 0) != EB_OK) {
        return; /* steht auf freier Strecke */
    }
    if (p->urteil == ERSETZEN && halte >= 2 && a != EB_KEINE_STADT && b != EB_KEINE_STADT
        && a != b) {
        bewerten(p, a, b, 1);
    } else {
        p->schritt = DURCHSICHT;
    }
}

/* --- Geld --- */

static uint8_t leihen(eb_welt *welt)
{
    eb_befehl b = {0};

    return (uint8_t)(befehl(welt, &b, EB_BEFEHL_ANLEIHE, 0) == EB_OK);
}

static uint8_t zins_ist_gut(const eb_welt *welt)
{
    return (uint8_t)(eb_bank_zins(welt) <= charakter(welt)->zins_bis);
}

/* Die teuerste Anleihe zuerst */
static void tilgen(eb_welt *welt)
{
    const eb_firma *firma = eigene(welt);
    eb_befehl b = {0};
    uint8_t i;

    for (i = 1; i < firma->anzahl_anleihen; i++) {
        if (firma->anleihen[i] > firma->anleihen[b.nummer]) {
            b.nummer = i;
        }
    }
    (void)befehl(welt, &b, EB_BEFEHL_ANLEIHE_ZURUECK, 0);
}

/* Aktien anderer Firmen verkaufen, wenn die Kasse leer ist */
static uint8_t aktien_verkaufen(eb_welt *welt)
{
    eb_befehl b = {0};

    for (; b.nummer < EB_MAX_FIRMEN; b.nummer++) {
        const uint8_t hat = welt->firmen[b.nummer].aktien[welt->planung.firma];

        if (b.nummer != welt->planung.firma && hat > 0) {
            b.anzahl = hat < PAKET ? hat : PAKET;
            return (uint8_t)(befehl(welt, &b, EB_BEFEHL_AKTIEN_VERKAUFEN, 0) == EB_OK);
        }
    }
    return 0;
}

/* Kauft bis zu einem Paket, aber nie mehr als bis zu diesem Bestand */
static void aktien_kaufen(eb_welt *welt, uint8_t nummer, uint8_t bis)
{
    const eb_firma *ziel = &welt->firmen[nummer];
    const uint8_t ich = welt->planung.firma;
    const uint8_t frei = eb_boerse_frei(welt, nummer);
    uint8_t rest = (uint8_t)(welt->daten->aktien_jahr > ziel->gekauft[ich]
                                 ? welt->daten->aktien_jahr - ziel->gekauft[ich] : 0);
    eb_befehl b = {0};

    if (rest > bis - ziel->aktien[ich]) {
        rest = (uint8_t)(bis - ziel->aktien[ich]);
    }
    rest = rest < frei ? rest : frei;
    b.nummer = nummer;
    b.anzahl = rest < PAKET ? rest : PAKET;
    if (b.anzahl > 0) {
        (void)befehl(welt, &b, EB_BEFEHL_AKTIEN_KAUFEN, 0);
    }
}

/* Eine Firma, die er übernehmen kann oder an der er sich beteiligt. Er bleibt
   bei der, von der er schon am meisten hat, sonst nimmt er die billigste.
   EB_MAX_FIRMEN = keine */
static uint8_t beteiligung(const eb_welt *welt)
{
    const uint8_t ich = welt->planung.firma;
    const uint8_t anteil = charakter(welt)->anteil;
    const uint16_t aktien = stufe(welt, ich)->aktien;
    uint8_t beste = EB_MAX_FIRMEN;
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        const eb_firma *f = &welt->firmen[i];
        const eb_firma *b = &welt->firmen[beste < EB_MAX_FIRMEN ? beste : 0];

        if (i == ich || !f->aktiv || f->aktien[ich] >= anteil || aktien == EB_AKTIEN_KEINE
            || (aktien == EB_AKTIEN_GEGNER && !f->computer)
            /* Wer übernehmen will, braucht noch genug freie Aktien */
            || (anteil > EB_AKTIEN / 2
                && f->aktien[ich] + eb_boerse_frei(welt, i) <= EB_AKTIEN / 2)) {
            continue;
        }
        if (beste == EB_MAX_FIRMEN || f->aktien[ich] > b->aktien[ich]
            || (f->aktien[ich] == b->aktien[ich] && f->kurs < b->kurs)) {
            beste = i;
        }
    }
    return beste;
}

/* Höchstens ein Geschäft je Planung */
static void zur_boerse(eb_welt *welt)
{
    const eb_charakter *g = charakter(welt);
    const uint8_t ich = welt->planung.firma;
    const eb_firma *firma = eigene(welt);
    eb_befehl b = {0};
    uint8_t gefahr = 0;
    uint8_t i;

    ruhen(welt);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (i != ich && firma->aktien[i] > gefahr) {
            gefahr = firma->aktien[i];
        }
    }
    if (gefahr >= GEFAHR && gefahr <= EB_AKTIEN / 2 && firma->aktien[ich] < EB_AKTIEN / 2) {
        aktien_kaufen(welt, ich, EB_AKTIEN / 2);
        return;
    }
    for (; b.nummer < EB_MAX_FIRMEN; b.nummer++) {
        if (b.nummer != ich && welt->firmen[b.nummer].aktien[ich] > EB_AKTIEN / 2) {
            /* Reicht das Geld noch nicht, spart er darauf */
            (void)befehl(welt, &b, EB_BEFEHL_UEBERNEHMEN, 0);
            return;
        }
    }
    if (firma->kasse < g->boerse_ab) {
        return;
    }
    if (firma->aktien[ich] < g->eigene) {
        aktien_kaufen(welt, ich, g->eigene);
        return;
    }
    i = beteiligung(welt);
    if (i < EB_MAX_FIRMEN) {
        aktien_kaufen(welt, i, g->anteil);
    }
}

static void zur_bank(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    const eb_firma *firma = eigene(welt);

    if (firma->anzahl_anleihen > 0 && firma->kasse >= charakter(welt)->tilgen_ab) {
        tilgen(welt);
        return;
    }
    if (firma->kasse < 0 && (leihen(welt) || aktien_verkaufen(welt))) {
        return; /* Schulden bei der Bank sind besser als eine leere Kasse */
    }
    p->verfuegbar = firma->kasse - charakter(welt)->reserve;
    if (zins_ist_gut(welt)) {
        p->verfuegbar = eb_geld_addieren(p->verfuegbar,
                                         (int32_t)((uint32_t)welt->daten->anleihe
                                                   * eb_bank_noch_moeglich(welt, p->firma)));
    }
    if (p->zuege >= eb_zug_hoechstens(welt, p->firma) || p->verfuegbar <= 0) {
        p->schritt = BOERSE;
        return;
    }
    p->bester = 0;
    p->von = EB_KEINE_STADT;
    p->nach = EB_KEINE_STADT;
    p->a = 0;
    p->b = 0;
    p->schritt = PAAR;
}

/* --- Wohin? --- */

static void waren_bewerten(eb_welt *welt, uint8_t rueckweg);

static uint8_t zu_weit(uint8_t a, uint8_t b)
{
    return (uint8_t)((a > b ? a - b : b - a) > WEITESTE);
}

/* Führen eigene Gleise von einem Bahnhof zum anderen? */
static uint8_t verbunden(eb_welt *welt, uint8_t von, uint8_t nach)
{
    return (uint8_t)(eb_netz_richtung(&welt->netz, &welt->karte, welt->bahnhoefe[nach].feld, von,
                                      welt->bahnhoefe[von].feld)
                     != EB_KEINE_RICHTUNG);
}

/* Lohnt es sich, dieses Paar zu bewerten? */
static uint8_t passt(eb_welt *welt, uint8_t a, uint8_t b)
{
    const eb_planung *p = &welt->planung;
    const eb_ort *ort_a = &welt->staedte[a].ort;
    const eb_ort *ort_b = &welt->staedte[b].ort;

    if ((p->bahnhof[b] != KEIN_BAHNHOF || p->neues_netz) && b <= a) {
        return 0; /* jedes Paar nur einmal */
    }
    if (p->bahnhof[a] != KEIN_BAHNHOF && p->bahnhof[b] != KEIN_BAHNHOF) {
        return verbunden(welt, p->bahnhof[a], p->bahnhof[b]);
    }
    return (uint8_t)(a != b && !zu_weit(ort_a->x, ort_b->x) && !zu_weit(ort_a->y, ort_b->y)
                     && p->meiden[p->firma][b] <= welt->datum.jahr
                     && p->meiden[p->firma][a] <= welt->datum.jahr);
}

/* Höchstens alle Städte b zu einer Stadt a je Tick */
static void paar_suchen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;

    if (p->a >= welt->anzahl_staedte) {
        p->schritt = WAEHLEN;
        return;
    }
    if (p->neues_netz || p->bahnhof[p->a] != KEIN_BAHNHOF) {
        for (; p->b < welt->anzahl_staedte; p->b++) {
            if (passt(welt, p->a, p->b)) {
                bewerten(p, p->a, p->b, 0);
                waren_bewerten(welt, 0); /* passt noch in denselben Tick */
                return;
            }
        }
    }
    p->a++;
    p->b = 0;
}

/* Welche Waren holen eigene Züge schon in dieser Stadt? Je Ware ein Bit */
static uint16_t abgeholt(const eb_welt *welt, uint8_t stadt)
{
    const uint8_t bahnhof = welt->planung.bahnhof[stadt];
    const uint8_t besitzer = (uint8_t)(welt->planung.firma + 1);
    const eb_zug *zug = welt->zuege;
    uint16_t waren = 0;
    uint8_t i, k;

    for (i = 0; bahnhof != KEIN_BAHNHOF && i < EB_MAX_ZUEGE; i++, zug++) {
        if (zug->besitzer != besitzer || zug->anzahl_halte < 2
            || (zug->halte[0] != bahnhof && zug->halte[1] != bahnhof)) {
            continue;
        }
        for (k = 0; k < zug->anzahl_wagen; k++) {
            waren = (uint16_t)(waren | (1U << zug->wagen[k]));
        }
    }
    return waren;
}

/* Wie viel gibt es in dieser Richtung zu holen, und was bringt es? */
static void waren_bewerten(eb_welt *welt, uint8_t rueckweg)
{
    const eb_spieldaten *d = welt->daten;
    const eb_charakter *g = charakter(welt);
    eb_planung *p = &welt->planung;
    const uint8_t von = rueckweg ? p->b : p->a;
    const uint8_t nach = rueckweg ? p->a : p->b;
    const uint16_t schon = abgeholt(welt, von);
    uint8_t i;

    if (!rueckweg) {
        /* Gleise machen Umwege, und an beiden Enden wird gehalten */
        const uint32_t felder =
            (uint32_t)eb_geld_entfernung(&welt->staedte[von].ort, &welt->staedte[nach].ort) * 5 / 4;

        p->tage = (uint16_t)(felder * 256
                                 / ((uint32_t)d->lokarten[p->lok].tempo * d->tempo_massstab
                                    * EB_TICKS_PRO_TAG)
                             + d->aufenthalt + 1);
    }
    for (i = 0; i < d->anzahl_waren; i++) {
        const uint16_t angebot = welt->staedte[von].angebot[i];
        uint32_t menge = 0;
        uint32_t wert = 0;

        /* Ein zweiter Zug für dieselbe Ware führe meist halb leer */
        if (((schon >> i) & 1) == 0 && angebot >= 10 && welt->staedte[nach].bedarf[i] > 0) {
            menge = (uint32_t)angebot * 2 * p->tage / LAGERTAGE(d);
            if (menge > angebot) {
                menge = angebot;
            }
            wert = (uint32_t)eb_geld_erloes(welt, i, EB_LADUNG, von, nach, p->tage,
                                            eb_nachricht_preis(welt, p->firma, nach, i));
            /* Vorlieben: Was Einwohner erzeugen, sind Post und Passagiere */
            wert = wert * (d->waren[i].erzeugt > 0 ? g->einwohner : g->fracht) / 100;
        }
        p->menge[rueckweg][i] = (uint16_t)(menge > 60000 ? 60000 : menge);
        p->wert[rueckweg][i] = (uint16_t)(wert > 60000 ? 60000 : wert);
    }
    p->schritt = rueckweg ? WAGEN : RUECKWEG;
}

/* Erlös eines weiteren Wagens dieser Ware je Rundfahrt */
static uint32_t wagenwert(const eb_planung *p, uint8_t ware)
{
    uint32_t summe = 0;
    uint8_t r;

    for (r = 0; r < 2; r++) {
        const uint16_t menge = p->menge[r][ware];

        summe += menge >= EB_LADUNG ? p->wert[r][ware]
                                    : (uint32_t)p->wert[r][ware] * menge / EB_LADUNG;
    }
    return summe;
}

/* Hängt immer den Wagen an, der am meisten bringt. Ergebnis: Erlös je Rundfahrt */
static uint32_t wagen_zusammenstellen(eb_welt *welt)
{
    const eb_spieldaten *d = welt->daten;
    const uint16_t zugkraft = d->lokarten[welt->planung.lok].zugkraft;
    eb_planung *p = &welt->planung;
    uint32_t wert[EB_MAX_WAREN];
    uint32_t summe = 0;
    uint16_t tonnen = 0;
    uint8_t i, r;

    for (i = 0; i < d->anzahl_waren; i++) {
        wert[i] = wagenwert(p, i);
    }
    p->anzahl_wagen = 0;
    while (p->anzahl_wagen < EB_MAX_WAGEN) {
        uint32_t bester = 0;
        uint8_t ware = 0;

        for (i = 0; i < d->anzahl_waren; i++) {
            if (wert[i] > bester && tonnen + d->waren[i].gewicht <= zugkraft) {
                bester = wert[i];
                ware = i;
            }
        }
        if (bester == 0) {
            break;
        }
        p->wagen[p->anzahl_wagen++] = ware;
        tonnen = (uint16_t)(tonnen + d->waren[ware].gewicht);
        summe += bester;
        for (r = 0; r < 2; r++) {
            uint16_t *menge = &p->menge[r][ware];

            *menge = (uint16_t)(*menge > EB_LADUNG ? *menge - EB_LADUNG : 0);
        }
        wert[ware] = wagenwert(p, ware);
    }
    return summe;
}

static int32_t zugpreis(const eb_welt *welt)
{
    const eb_planung *p = &welt->planung;
    int32_t summe = welt->daten->lokarten[p->lok].preis;
    uint8_t i;

    for (i = 0; i < p->anzahl_wagen; i++) {
        summe += welt->daten->waren[p->wagen[i]].wagenpreis;
    }
    return summe;
}

/* Merkt sich das Paar, wenn es bezahlbar ist und mehr bringt als alle davor */
static void vergleichen(eb_welt *welt, uint32_t rundfahrt)
{
    const eb_spieldaten *d = welt->daten;
    eb_planung *p = &welt->planung;
    const uint8_t neu = (uint8_t)((p->bahnhof[p->a] == KEIN_BAHNHOF)
                                  + (p->bahnhof[p->b] == KEIN_BAHNHOF));
    int32_t kosten = zugpreis(welt);
    int32_t gewinn = 0;

    if (neu > 0) {
        const int32_t felder =
            (int32_t)eb_geld_entfernung(&welt->staedte[p->a].ort, &welt->staedte[p->b].ort) * 5 / 4;

        kosten += felder * (int32_t)d->gleis[EB_EBENE] * 5 / 4
                  + (int32_t)neu * (int32_t)d->bahnhof
                  + felder / AUSWEICHEN_ALLE * eb_ausweiche_kosten(d);
        gewinn = -felder * (int32_t)d->gleis_unterhalt
                 - (int32_t)neu * (int32_t)d->bahnhof_unterhalt;
    }
    if (kosten > p->verfuegbar) {
        return;
    }
    /* Unterhalt der Lok im Durchschnitt ihrer Lebensdauer */
    gewinn += (int32_t)(rundfahrt * (EB_MONATE_PRO_JAHR * EB_TAGE_PRO_MONAT / 2) / p->tage)
              - (int32_t)((uint32_t)d->lokarten[p->lok].unterhalt * (200U + d->alterung) / 200)
              - (int32_t)p->anzahl_wagen * (int32_t)d->wagen_unterhalt;
    /* Was die Ausgabe jedes Jahr bringen muss, zählt nicht als Vorteil */
    gewinn -= kosten / (int32_t)charakter(welt)->jahre;
    if (gewinn > p->bester) {
        p->bester = gewinn;
        p->von = p->a;
        p->nach = p->b;
    }
}

/* Lok, Wagen und Fahrplan, alles im selben Tick */
static void zug_kaufen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    eb_befehl b = {0};
    uint8_t i;

    if (eigene(welt)->kasse < zugpreis(welt)) {
        if (!leihen(welt)) {
            ruhen(welt);
        }
        return; /* mit dem geliehenen Geld im nächsten Tick */
    }
    ruhen(welt);
    if (p->bahnhof[p->a] == KEIN_BAHNHOF || p->bahnhof[p->b] == KEIN_BAHNHOF) {
        return;
    }
    while (b.nummer < EB_MAX_ZUEGE && welt->zuege[b.nummer].besitzer != 0) {
        b.nummer++;
    }
    b.wert = p->lok;
    if (befehl(welt, &b, EB_BEFEHL_ZUG_KAUFEN, welt->bahnhoefe[p->bahnhof[p->a]].feld) != EB_OK) {
        return;
    }
    b.anzahl = p->anzahl_wagen;
    for (i = 0; i < p->anzahl_wagen; i++) {
        b.liste[i] = p->wagen[i];
    }
    (void)befehl(welt, &b, EB_BEFEHL_ZUG_WAGEN, 0);
    b.anzahl = 2;
    b.liste[0] = p->bahnhof[p->a];
    b.liste[1] = p->bahnhof[p->b];
    (void)befehl(welt, &b, EB_BEFEHL_ZUG_FAHRPLAN, 0);
}

static void zug_planen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    const uint32_t rundfahrt = wagen_zusammenstellen(welt);

    if (p->kaufen) {
        if (p->anzahl_wagen > 0) {
            p->schritt = HINWEG; /* reicht das Geld nicht, beginnt er noch einmal */
            zug_kaufen(welt);
        } else {
            ruhen(welt);
        }
        return;
    }
    if (p->anzahl_wagen > 0) {
        vergleichen(welt, rundfahrt);
    }
    p->b++;
    p->schritt = PAAR;
}

/* --- Bauen --- */

/* Freies Feld am Stadtrand, möglichst nah am anderen Ende. Die Mitte bleibt
   frei, damit auch andere Firmen dort Platz haben. */
static uint16_t bauplatz(const eb_welt *welt, uint8_t stadt, const eb_ort *gegen)
{
    const eb_ort *mitte = &welt->staedte[stadt].ort;
    const int16_t weit = (int16_t)welt->daten->einzugsgebiet;
    uint16_t bester = EB_KEIN_FELD;
    uint16_t naehe = 65535;
    int16_t dx, dy;

    for (dy = (int16_t)-weit; dy <= weit; dy++) {
        for (dx = (int16_t)-weit; dx <= weit; dx++) {
            const int16_t x = (int16_t)(mitte->x + dx);
            const int16_t y = (int16_t)(mitte->y + dy);
            uint16_t feld, abstand;
            uint8_t art;
            eb_ort ort;

            if (x < 1 || y < 1 || x > EB_KARTE_BREITE - 2 || y > EB_KARTE_HOEHE - 2) {
                continue;
            }
            ort.x = (uint8_t)x;
            ort.y = (uint8_t)y;
            feld = eb_karte_feld(ort.x, ort.y);
            art = eb_karte_art(&welt->karte, feld);
            if (welt->karte.besitz[feld] != 0 || art == EB_STADT || art == EB_FLUSS) {
                continue;
            }
            abstand = eb_geld_entfernung(&ort, gegen);
            if (abstand < naehe) {
                naehe = abstand;
                bester = feld;
            }
        }
    }
    return bester;
}

static void suche_beginnen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    uint8_t a;

    /* Begonnen wird an der Stadt, die schon einen Bahnhof hat */
    if (p->bahnhof[p->nach] != KEIN_BAHNHOF) {
        a = p->von;
        p->von = p->nach;
        p->nach = a;
    }
    a = p->bahnhof[p->von];
    p->start = a != KEIN_BAHNHOF ? welt->bahnhoefe[a].feld
                                 : bauplatz(welt, p->von, &welt->staedte[p->nach].ort);
    p->ziel = bauplatz(welt, p->nach, &welt->staedte[p->von].ort);
    if (p->start == EB_KEIN_FELD || p->ziel == EB_KEIN_FELD
        || !eb_wegsuche_start(&welt->suche, welt, p->firma, p->start, p->ziel)) {
        meiden(welt, p->nach, MEIDEN_WEG);
        ruhen(welt);
        return;
    }
    p->schritt = SUCHEN;
}

static void waehlen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;

    if (p->von == EB_KEINE_STADT) {
        /* Mit viel Geld in der Kasse versucht er es beim nächsten Mal mit einem
           getrennten Netz. Das kostet Zeit, deshalb nur abwechselnd. */
        p->sackgasse[p->firma] = (uint8_t)(!p->sackgasse[p->firma]
                                           && p->verfuegbar >= welt->daten->startkapital / 2);
        p->schritt = BOERSE;
    } else if (p->bahnhof[p->von] != KEIN_BAHNHOF && p->bahnhof[p->nach] != KEIN_BAHNHOF) {
        bewerten(p, p->von, p->nach, 1);
    } else {
        suche_beginnen(welt);
    }
}

static void suchen(eb_welt *welt)
{
    const uint8_t zustand = eb_wegsuche_weiter(&welt->suche, welt, 1);

    if (zustand == EB_SUCHE_FERTIG) {
        welt->planung.schritt = KOSTEN;
    } else if (zustand == EB_SUCHE_OHNE_WEG) {
        meiden(welt, welt->planung.nach, MEIDEN_WEG);
        ruhen(welt);
    }
}

/* Zerlegt den gefundenen Weg in gerade Stücke und fragt nach den Kosten oder
   baut sie. Ergebnis 0 = Das geht so nicht mehr. */
static uint8_t weg_ablaufen(eb_welt *welt, uint8_t bau, int32_t *kosten)
{
    const eb_planung *p = &welt->planung;
    uint16_t feld = p->start;
    uint16_t anfang = feld;
    uint16_t schritte = 0;
    eb_befehl b = {0};

    *kosten = 0;
    b.richtung = eb_wegsuche_richtung(&welt->suche, feld);
    while (feld != p->ziel) {
        uint8_t richtung, ergebnis;
        int32_t teil = 0;

        if (b.richtung > 7 || ++schritte > EB_SUCHFENSTER * EB_SUCHFENSTER) {
            return 0;
        }
        feld = eb_karte_nachbar(feld, b.richtung);
        if (feld == EB_KEIN_FELD || b.laenge == 255) {
            return 0;
        }
        b.laenge++;
        if (feld != p->ziel && eb_kreuzung_fremd(welt, feld, p->firma)) {
            continue; /* geradeaus hinüber */
        }
        richtung = eb_wegsuche_richtung(&welt->suche, feld);
        if (feld != p->ziel && richtung == b.richtung) {
            continue;
        }
        if (bau) {
            ergebnis = befehl(welt, &b, EB_BEFEHL_GLEIS, anfang);
        } else {
            b.tick = welt->tick;
            b.firma = p->firma;
            b.art = EB_BEFEHL_GLEIS;
            b.x = (uint8_t)(anfang & 255);
            b.y = (uint8_t)(anfang >> 8);
            ergebnis = eb_welt_vorschau(welt, &b, &teil);
        }
        if (ergebnis != EB_OK && ergebnis != EB_NICHTS_ZU_TUN
            && (bau || ergebnis != EB_ZU_WENIG_GELD)) {
            return 0;
        }
        *kosten = eb_geld_addieren(*kosten, teil);
        anfang = feld;
        b.richtung = richtung;
        b.laenge = 0;
    }
    *kosten += (int32_t)(schritte / AUSWEICHEN_ALLE) * eb_ausweiche_kosten(welt->daten);
    return 1;
}

/* Ausweichstellen neben dem fertigen Gleis, wo es ein Stück geradeaus geht.
   Geht es irgendwo nicht, dann ein Feld weiter. */
static void ausweichen_bauen(eb_welt *welt)
{
    const eb_planung *p = &welt->planung;
    uint16_t feld = p->start;
    uint8_t richtung = 0;
    uint8_t seit = 0; /* Felder seit dem letzten Halteplatz */

    while (feld != p->ziel) {
        if (!eb_kreuzung_fremd(welt, feld, p->firma)) {
            richtung = eb_wegsuche_richtung(&welt->suche, feld);
        }
        if (eb_karte_halteplatz(&welt->karte, feld)
            || (seit >= AUSWEICHEN_ALLE
                && eb_ausweiche_bauen(welt, p->firma, feld, richtung))) {
            seit = 0;
        }
        feld = eb_karte_nachbar(feld, richtung);
        seit++;
    }
}

static uint8_t bahnhof_bauen(eb_welt *welt, uint8_t stadt, uint16_t feld)
{
    eb_befehl b = {0};

    return (uint8_t)(welt->planung.bahnhof[stadt] != KEIN_BAHNHOF
                     || befehl(welt, &b, EB_BEFEHL_BAHNHOF, feld) == EB_OK);
}

/* Reicht das Geld für Strecke, Bahnhöfe und den ersten Zug? */
static void kosten_pruefen(eb_welt *welt)
{
    const eb_spieldaten *d = welt->daten;
    eb_planung *p = &welt->planung;
    int32_t kosten;

    if (!weg_ablaufen(welt, 0, &kosten)) {
        meiden(welt, p->nach, MEIDEN_GELD);
        ruhen(welt);
        return;
    }
    kosten += (int32_t)2 * (int32_t)d->bahnhof + (int32_t)d->lokarten[p->lok].preis * 3 / 2;
    if (eigene(welt)->kasse >= kosten + charakter(welt)->reserve) {
        p->schritt = BAUEN;
    } else if (!zins_ist_gut(welt) || !leihen(welt)) {
        meiden(welt, p->nach, MEIDEN_GELD);
        ruhen(welt);
    }
}

/* Die ganze Strecke in einem Tick: Nach jedem Umbau suchen alle Züge ihren Weg
   neu, das soll nur einmal vorkommen. */
static void bauen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    int32_t kosten;

    if (!weg_ablaufen(welt, 1, &kosten) || !bahnhof_bauen(welt, p->von, p->start)
        || !bahnhof_bauen(welt, p->nach, p->ziel)) {
        meiden(welt, p->nach, MEIDEN_GELD);
        ruhen(welt);
        return;
    }
    ausweichen_bauen(welt);
    p->sackgasse[p->firma] = 0;
    bahnhoefe_merken(welt);
    bewerten(p, p->von, p->nach, 1);
}

/* --- Von außen --- */

void eb_gegner_tick(eb_welt *welt)
{
    switch (welt->planung.schritt) {
    case RUHE:
        beginnen(welt);
        break;
    case DURCHSICHT:
        durchsehen(welt);
        break;
    case ABLOESEN:
        abloesen(welt);
        break;
    case BANK:
        zur_bank(welt);
        break;
    case PAAR:
        paar_suchen(welt);
        break;
    case HINWEG:
        waren_bewerten(welt, 0);
        break;
    case RUECKWEG:
        waren_bewerten(welt, 1);
        break;
    case WAGEN:
        zug_planen(welt);
        break;
    case WAEHLEN:
        waehlen(welt);
        break;
    case SUCHEN:
        suchen(welt);
        break;
    case KOSTEN:
        kosten_pruefen(welt);
        break;
    case BAUEN:
        bauen(welt);
        break;
    case BOERSE:
        zur_boerse(welt);
        break;
    default:
        ruhen(welt);
        break;
    }
}

void eb_gegner_anlegen(eb_welt *welt)
{
    eb_planung *p = &welt->planung;
    uint8_t i, k;

    p->firma = 0;
    p->schritt = RUHE;
    p->urteil = BEHALTEN;
    p->kaufen = 0;
    p->neues_netz = 1;
    p->zug = 0;
    p->zuege = 0;
    p->lok = 0;
    p->a = 0;
    p->b = 0;
    p->von = EB_KEINE_STADT;
    p->nach = EB_KEINE_STADT;
    p->anzahl_wagen = 0;
    p->verfuegbar = 0;
    p->seit = 0;
    p->warten = 0;
    p->tage = 0;
    p->bester = 0;
    p->start = 0;
    p->ziel = 0;
    for (i = 0; i < EB_MAX_WAGEN; i++) {
        p->wagen[i] = 0;
    }
    for (i = 0; i < EB_MAX_WAREN; i++) {
        for (k = 0; k < 2; k++) {
            p->wert[k][i] = 0;
            p->menge[k][i] = 0;
        }
    }
    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        p->bahnhof[i] = KEIN_BAHNHOF;
        for (k = 0; k < EB_MAX_FIRMEN; k++) {
            p->meiden[k][i] = 0;
        }
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        p->sackgasse[i] = 0;
    }
}

void eb_gegner_abbrechen(eb_welt *welt, uint8_t firma)
{
    if (welt->planung.firma == firma) {
        ruhen(welt);
    }
}

uint8_t eb_gegner_sucht(const eb_welt *welt)
{
    const uint8_t schritt = welt->planung.schritt;

    return (uint8_t)(schritt == SUCHEN || schritt == KOSTEN || schritt == BAUEN);
}

uint8_t eb_gegner_gueltig(const eb_welt *welt)
{
    const eb_planung *p = &welt->planung;
    const uint8_t staedte = (uint8_t)welt->anzahl_staedte;
    uint8_t i;

    if (p->firma >= EB_MAX_FIRMEN || p->schritt >= SCHRITTE || p->urteil > ERSETZEN
        || p->kaufen > 1 || p->neues_netz > 1 || p->zug > EB_MAX_ZUEGE
        || p->lok >= welt->daten->anzahl_lokarten || p->anzahl_wagen > EB_MAX_WAGEN) {
        return 0;
    }
    if (p->schritt != RUHE
        && (!welt->firmen[p->firma].aktiv || !welt->firmen[p->firma].computer)) {
        return 0;
    }
    if (p->schritt == ABLOESEN
        && (p->zug >= EB_MAX_ZUEGE || welt->zuege[p->zug].besitzer != p->firma + 1)) {
        return 0;
    }
    if (p->schritt >= HINWEG && p->schritt <= WAGEN
        && (p->a >= staedte || p->b >= staedte || p->a == p->b
            || (p->schritt != HINWEG && p->tage == 0))) {
        return 0;
    }
    if ((p->von != EB_KEINE_STADT || eb_gegner_sucht(welt))
        && (p->von >= staedte || p->nach >= staedte)) {
        return 0;
    }
    if (eb_gegner_sucht(welt)
        && (p->start >= EB_KARTE_FELDER || p->ziel >= EB_KARTE_FELDER
            || !eb_wegsuche_gueltig(&welt->suche))) {
        return 0;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (p->sackgasse[i] > 1) {
            return 0;
        }
    }
    for (i = 0; i < EB_MAX_WAGEN; i++) {
        if (p->wagen[i] >= welt->daten->anzahl_waren) {
            return 0;
        }
    }
    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        if (p->bahnhof[i] > KEIN_BAHNHOF) {
            return 0;
        }
    }
    return 1;
}
