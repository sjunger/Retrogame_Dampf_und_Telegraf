#include "rechner.h"

#include <string.h>

#include "eb_ausweiche.h"
#include "eb_bank.h"
#include "eb_boerse.h"
#include "eb_geld.h"
#include "eb_kreuzung.h"
#include "eb_nachricht.h"
#include "eb_netz.h"
#include "eb_szenario.h"
#include "eb_telegraf.h"
#include "eb_wegsuche.h"
#include "eb_zug.h"

#define KEINER EB_MAX_BAHNHOEFE
#define AUSWEICHEN_ALLE 10 /* Felder */
#define RESERVE 5000       /* Taler */
#define VERSUCHE 4         /* so viele Strecken plant er im Monat durch */
#define ZUEGE_ZUERST 8     /* erst danach sichert er sich ohne Not ab */
#define GEFAHR 10          /* eigene Aktien in einer fremden Hand */

static eb_welt probe;
static eb_wegsuche suche;
static uint16_t meiden[EB_MAX_STAEDTE][EB_MAX_STAEDTE]; /* vor diesem Jahr nicht noch einmal */

typedef struct {
    uint8_t a, b;
    uint8_t lok;
    uint8_t anzahl;
    uint8_t wagen[EB_MAX_WAGEN];
    long kosten;
    long gewinn; /* im Jahr, geschätzt */
} vorhaben;

static uint8_t befehl(eb_welt *w, eb_befehl b, uint8_t art, uint16_t feld)
{
    b.tick = w->tick;
    b.firma = 0;
    b.art = art;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    return eb_welt_befehl(w, &b);
}

static uint8_t bahnhof_in(const eb_welt *w, uint8_t stadt)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (w->bahnhoefe[i].besitzer == 1 && w->bahnhoefe[i].stadt == stadt) {
            return i;
        }
    }
    return KEINER;
}

static int eigene_zuege(const eb_welt *w)
{
    int anzahl = 0, i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        anzahl += w->zuege[i].besitzer == 1;
    }
    return anzahl;
}

/* --- Rechnen --- */

/* Welche Waren holen eigene Züge schon in dieser Stadt? */
static uint32_t abgeholt(const eb_welt *w, uint8_t bahnhof)
{
    uint32_t waren = 0;
    int i, k;

    for (i = 0; bahnhof != KEINER && i < EB_MAX_ZUEGE; i++) {
        const eb_zug *z = &w->zuege[i];

        if (z->besitzer == 1 && z->anzahl_halte == 2
            && (z->halte[0] == bahnhof || z->halte[1] == bahnhof)) {
            for (k = 0; k < z->anzahl_wagen; k++) {
                waren |= 1UL << z->wagen[k];
            }
        }
    }
    return waren;
}

/* So viel stellt die Stadt auf Dauer im Monat her, in Hundertstel Wagen. Was im
   Lager liegt, zählt nicht: Es ist nach der ersten Fahrt weg. */
static long herstellung(const eb_welt *w, uint8_t stadt, int ware)
{
    const eb_spieldaten *d = w->daten;
    const eb_stadt *s = &w->staedte[stadt];
    long summe = (long)s->einwohner * d->waren[ware].erzeugt / 100;
    int i, k;

    for (i = 0; i < d->anzahl_betriebsarten; i++) {
        const eb_betriebsart *b = &d->betriebsarten[i];
        long auslastung = 100;

        if (((s->betriebe >> i) & 1) == 0 || b->ausgang.ware != ware) {
            continue;
        }
        for (k = 0; k < EB_MAX_EINGAENGE; k++) {
            const uint8_t e = b->eingang[k].ware;

            if (b->eingang[k].menge > 0) {
                long da = ((long)s->vorrat[e] + s->angebot[e]) * 100 / (s->bedarf[e] + 1);

                da = da < 30 ? 30 : da; /* so viel bringen Fuhrwerke im Mittel */
                auslastung = da < auslastung ? da : auslastung;
            }
        }
        summe += b->ausgang.menge * auslastung;
    }
    return summe;
}

/* Kommt dort schon ein eigener Zug mit dieser Ware an? */
static int beliefert(const eb_welt *w, uint8_t bahnhof, int ware)
{
    return (int)((abgeholt(w, bahnhof) >> ware) & 1);
}

/* Stellt mit der Lok aus v den besten Zug zusammen und schätzt den Gewinn im Jahr,
   ohne Strecke */
static void mit_lok_rechnen(const eb_welt *w, const rechner_art *art, const uint8_t *bahnhof, vorhaben *v)
{
    const eb_spieldaten *d = w->daten;
    const eb_lokart *lok = &d->lokarten[v->lok];
    const long felder =
        (long)eb_geld_entfernung(&w->staedte[v->a].ort, &w->staedte[v->b].ort) * 5 / 4;
    /* Etwa jedes zehnte Feld geht bergauf, dort bremst die Last eine schwache Lok */
    const long last = lok->zugkraft < 80 ? lok->zugkraft : 80;
    const long berg = last * (100 + d->steigung) / 100;
    const long mehr = berg > lok->zugkraft ? felder * (berg - lok->zugkraft) / lok->zugkraft / 10 : 0;
    const long tage = (felder + mehr) * 256
                          / ((long)lok->tempo * d->tempo_massstab * EB_TICKS_PRO_TAG)
                      + d->aufenthalt + 1;
    long menge[2][EB_MAX_WAREN], wert[2][EB_MAX_WAREN];
    long einwohner = 0, fracht = 0;
    int tonnen = 0, i, r;

    for (r = 0; r < 2; r++) {
        const uint8_t von = r ? v->b : v->a;
        const uint8_t nach = r ? v->a : v->b;
        const uint32_t schon = abgeholt(w, bahnhof[von]);

        for (i = 0; i < d->anzahl_waren; i++) {
            menge[r][i] = 0;
            wert[r][i] = 0;
            if (((schon >> i) & 1) == 0 && w->staedte[nach].bedarf[i] > 0) {
                const long bedarf = w->staedte[nach].bedarf[i];
                const long da = herstellung(w, von, i);
                const long kauft = beliefert(w, bahnhof[nach], i) ? bedarf / 3 : bedarf * 5 / 4;
                const long monat = da < kauft ? da : kauft;
                /* Mit jeder Lieferung fällt der Preis, ein Drittel bringen Fuhrwerke */
                const long dann = 2L * d->waren[i].preis * bedarf / (bedarf + bedarf / 3 + monat * 2 / 3);
                const long jetzt = eb_nachricht_preis(w, 0, nach, (uint8_t)i);

                menge[r][i] = monat * 2 * tage / EB_TAGE_PRO_MONAT;
                wert[r][i] = eb_geld_erloes(w, (uint8_t)i, 100, von, nach, (uint16_t)tage,
                                            (uint16_t)(jetzt < dann ? jetzt : dann));
            }
        }
    }
    v->anzahl = 0;
    v->kosten = lok->preis;
    while (v->anzahl < EB_MAX_WAGEN) {
        long bester = 0, erloes = 0;
        int ware = 0;

        for (i = 0; i < d->anzahl_waren; i++) {
            const long summe = (menge[0][i] > 100 ? 100 : menge[0][i]) * wert[0][i] / 100
                               + (menge[1][i] > 100 ? 100 : menge[1][i]) * wert[1][i] / 100;
            /* Beim Zusammenstellen hat der Schwerpunkt Vorrang */
            const long zaehlt = summe * (100 + (d->waren[i].erzeugt > 0 ? art->einwohner : art->fracht));

            if (zaehlt > bester && tonnen + d->waren[i].gewicht <= lok->zugkraft) {
                bester = zaehlt;
                erloes = summe;
                ware = i;
            }
        }
        if (bester == 0) {
            break;
        }
        v->wagen[v->anzahl++] = (uint8_t)ware;
        v->kosten += d->waren[ware].wagenpreis;
        tonnen += d->waren[ware].gewicht;
        *(d->waren[ware].erzeugt > 0 ? &einwohner : &fracht) += erloes;
        for (r = 0; r < 2; r++) {
            menge[r][ware] = menge[r][ware] > 100 ? menge[r][ware] - 100 : 0;
        }
    }
    if (einwohner * 100 < (einwohner + fracht) * art->einwohner
        || fracht * 100 < (einwohner + fracht) * art->fracht) {
        v->anzahl = 0;
    }
    v->gewinn = (einwohner + fracht) * (EB_MONATE_PRO_JAHR * EB_TAGE_PRO_MONAT / 2) / tage
                - (long)lok->unterhalt * (200 + d->alterung) / 200
                - (long)v->anzahl * d->wagen_unterhalt;
}

/* Rechnet alle Loks durch, die es gerade gibt, und nimmt die einträglichste */
static void zug_rechnen(const eb_welt *w, const rechner_art *art, const uint8_t *bahnhof, vorhaben *v)
{
    const eb_spieldaten *d = w->daten;
    vorhaben versuch = *v;
    long bester = 0;
    uint8_t i;

    v->anzahl = 0;
    v->lok = 0;
    for (i = 0; i < d->anzahl_lokarten; i++) {
        const eb_lokart *lok = &d->lokarten[i];
        long wert;

        if (lok->ab_jahr > w->datum.jahr || lok->bis_jahr < w->datum.jahr) {
            continue;
        }
        versuch.lok = i;
        mit_lok_rechnen(w, art, bahnhof, &versuch);
        wert = versuch.gewinn - (long)lok->preis / lok->lebensdauer;
        if (versuch.anzahl > 0 && (v->anzahl == 0 || wert > bester)) {
            bester = wert;
            *v = versuch;
        }
    }
}

/* --- Bauen --- */

/* Freies Feld am Stadtrand, möglichst nah am anderen Ende */
static uint16_t bauplatz(const eb_welt *w, uint8_t stadt, uint8_t gegen)
{
    const int weit = w->daten->einzugsgebiet;
    uint16_t bester = EB_KEIN_FELD;
    int naehe = 65535, dx, dy;

    for (dy = -weit; dy <= weit; dy++) {
        for (dx = -weit; dx <= weit; dx++) {
            const int x = w->staedte[stadt].ort.x + dx;
            const int y = w->staedte[stadt].ort.y + dy;
            eb_ort ort;
            uint16_t feld;
            uint8_t art;

            if (x < 1 || y < 1 || x > EB_KARTE_BREITE - 2 || y > EB_KARTE_HOEHE - 2) {
                continue;
            }
            ort.x = (uint8_t)x;
            ort.y = (uint8_t)y;
            feld = eb_karte_feld(ort.x, ort.y);
            art = eb_karte_art(&w->karte, feld);
            if (w->karte.besitz[feld] == 0 && art != EB_STADT && art != EB_FLUSS
                && eb_geld_entfernung(&ort, &w->staedte[gegen].ort) < naehe) {
                naehe = eb_geld_entfernung(&ort, &w->staedte[gegen].ort);
                bester = feld;
            }
        }
    }
    return bester;
}

/* Gleise in geraden Stücken, fremde überquert er geradeaus */
static int gleise_bauen(eb_welt *w, uint16_t start, uint16_t ziel)
{
    uint16_t feld = start, anfang = start;
    eb_befehl g = {0};
    int schritte = 0;

    g.richtung = eb_wegsuche_richtung(&suche, start);
    while (feld != ziel) {
        uint8_t e, r;

        if (g.richtung > 7 || ++schritte > 1000) {
            return 0;
        }
        feld = eb_karte_nachbar(feld, g.richtung);
        if (feld == EB_KEIN_FELD || g.laenge > 200) {
            return 0;
        }
        g.laenge++;
        if (feld != ziel && eb_kreuzung_fremd(w, feld, 0)) {
            continue;
        }
        r = eb_wegsuche_richtung(&suche, feld);
        if (feld != ziel && r == g.richtung) {
            continue;
        }
        e = befehl(w, g, EB_BEFEHL_GLEIS, anfang);
        if (e != EB_OK && e != EB_NICHTS_ZU_TUN) {
            return 0;
        }
        anfang = feld;
        g.richtung = r;
        g.laenge = 0;
    }
    return 1;
}

static void ausweichen_bauen(eb_welt *w, uint16_t start, uint16_t ziel)
{
    uint16_t feld = start;
    uint8_t richtung = 0;
    int seit = 0;

    while (feld != ziel) {
        if (!eb_kreuzung_fremd(w, feld, 0)) {
            richtung = eb_wegsuche_richtung(&suche, feld);
        }
        if (eb_karte_halteplatz(&w->karte, feld)
            || (seit >= AUSWEICHEN_ALLE && eb_ausweiche_bauen(w, 0, feld, richtung))) {
            seit = 0;
        }
        feld = eb_karte_nachbar(feld, richtung);
        seit++;
    }
}

static int strecke_bauen(eb_welt *w, uint8_t a, uint8_t b)
{
    const eb_befehl leer = {0};
    const uint8_t ba = bahnhof_in(w, a), bb = bahnhof_in(w, b);
    const uint16_t start = ba != KEINER ? w->bahnhoefe[ba].feld : bauplatz(w, a, b);
    const uint16_t ziel = bb != KEINER ? w->bahnhoefe[bb].feld : bauplatz(w, b, a);
    uint8_t zustand = EB_SUCHE_LAEUFT;

    if (start == EB_KEIN_FELD || ziel == EB_KEIN_FELD
        || !eb_wegsuche_start(&suche, w, 0, start, ziel)) {
        return 0;
    }
    while (zustand == EB_SUCHE_LAEUFT) {
        zustand = eb_wegsuche_weiter(&suche, w, 1000);
    }
    if (zustand != EB_SUCHE_FERTIG || !gleise_bauen(w, start, ziel)
        || (ba == KEINER && befehl(w, leer, EB_BEFEHL_BAHNHOF, start) != EB_OK)
        || (bb == KEINER && befehl(w, leer, EB_BEFEHL_BAHNHOF, ziel) != EB_OK)) {
        return 0;
    }
    ausweichen_bauen(w, start, ziel);
    return 1;
}

static int zug_kaufen(eb_welt *w, const vorhaben *v)
{
    const uint8_t von = bahnhof_in(w, v->a), nach = bahnhof_in(w, v->b);
    eb_befehl z = {0};

    while (z.nummer < EB_MAX_ZUEGE && w->zuege[z.nummer].besitzer != 0) {
        z.nummer++;
    }
    z.wert = v->lok;
    if (von == KEINER || nach == KEINER
        || befehl(w, z, EB_BEFEHL_ZUG_KAUFEN, w->bahnhoefe[von].feld) != EB_OK) {
        return 0;
    }
    z.anzahl = v->anzahl;
    memcpy(z.liste, v->wagen, v->anzahl);
    if (befehl(w, z, EB_BEFEHL_ZUG_WAGEN, 0) != EB_OK) {
        return 0;
    }
    z.anzahl = 2;
    z.liste[0] = von;
    z.liste[1] = nach;
    return befehl(w, z, EB_BEFEHL_ZUG_FAHRPLAN, 0) == EB_OK;
}

/* --- Entscheiden --- */

static int leihen(eb_welt *w, const rechner_art *art)
{
    const eb_befehl leer = {0};

    return w->firmen[0].anzahl_anleihen < art->anleihen
           && eb_bank_zins(w) <= w->daten->anleihe_zins
           && befehl(w, leer, EB_BEFEHL_ANLEIHE, 0) == EB_OK;
}

/* Baut auf der Probe, dann echt. Ergebnis 1 = gebaut */
static int versuchen(eb_welt *w, const rechner_art *art, const vorhaben *v, int neu)
{
    long vorher, kosten, gewinn, gleise;

    memcpy(&probe, w, sizeof(probe));
    while (leihen(&probe, art)) {
    }
    vorher = probe.firmen[0].kasse;
    gleise = (long)probe.firmen[0].gleise;
    if ((neu && !strecke_bauen(&probe, v->a, v->b)) || !zug_kaufen(&probe, v)) {
        return 0;
    }
    kosten = vorher - probe.firmen[0].kasse;
    gewinn = v->gewinn - ((long)probe.firmen[0].gleise - gleise) * w->daten->gleis_unterhalt
             - (long)neu * w->daten->bahnhof_unterhalt;
    if (probe.firmen[0].kasse < RESERVE || gewinn < kosten / art->jahre) {
        return 0;
    }
    while (w->firmen[0].kasse < kosten + RESERVE) {
        if (!leihen(w, art)) {
            return 0;
        }
    }
    if (neu && !strecke_bauen(w, v->a, v->b)) {
        return 0;
    }
    return zug_kaufen(w, v);
}

/* Die beste neue Strecke oder der beste Zug auf vorhandenen Gleisen */
static int ausbauen(eb_welt *w, const rechner_art *art)
{
    const eb_spieldaten *d = w->daten;
    uint8_t bahnhof[EB_MAX_STAEDTE];
    vorhaben beste[VERSUCHE];
    int neu_bei[VERSUCHE];
    int anzahl = 0, erste = 1, i;
    uint8_t a, b;

    if (eigene_zuege(w) >= art->zuege) {
        return 0;
    }
    for (a = 0; a < w->anzahl_staedte; a++) {
        bahnhof[a] = bahnhof_in(w, a);
        erste = erste && bahnhof[a] == KEINER;
    }
    for (a = 0; a < w->anzahl_staedte; a++) {
        for (b = 0; b < w->anzahl_staedte; b++) {
            const int dx = w->staedte[a].ort.x - w->staedte[b].ort.x;
            const int dy = w->staedte[a].ort.y - w->staedte[b].ort.y;
            int neu = (bahnhof[a] == KEINER) + (bahnhof[b] == KEINER);
            vorhaben v;

            if (a == b || dx > 50 || dx < -50 || dy > 50 || dy < -50
                || meiden[a][b] > w->datum.jahr
                || (neu != 1 && b < a) || (neu == 1 && bahnhof[a] == KEINER)
                || (neu == 2 && !erste && w->firmen[0].kasse < 100000)) {
                continue;
            }
            v.a = a;
            v.b = b;
            zug_rechnen(w, art, bahnhof, &v);
            if (v.anzahl == 0) {
                continue;
            }
            if (neu == 0
                && eb_netz_richtung(&w->netz, &w->karte, w->bahnhoefe[bahnhof[b]].feld, bahnhof[a],
                                    w->bahnhoefe[bahnhof[a]].feld) == EB_KEINE_RICHTUNG) {
                neu = 2; /* beide da, aber ohne Gleis dazwischen */
            }
            if (neu > 0) {
                const long felder =
                    (long)eb_geld_entfernung(&w->staedte[a].ort, &w->staedte[b].ort) * 5 / 4;

                v.kosten += felder * d->gleis[EB_EBENE] * 5 / 4 + (long)neu * d->bahnhof
                            + felder / AUSWEICHEN_ALLE * eb_ausweiche_kosten(d);
                v.gewinn -= felder * d->gleis_unterhalt + (long)neu * d->bahnhof_unterhalt;
            }
            v.gewinn -= v.kosten / art->jahre;
            if (v.gewinn <= 0) {
                continue;
            }
            /* Einsortieren, das beste zuerst */
            for (i = anzahl; i > 0 && beste[i - 1].gewinn < v.gewinn; i--) {
                if (i < VERSUCHE) {
                    beste[i] = beste[i - 1];
                    neu_bei[i] = neu_bei[i - 1];
                }
            }
            if (i < VERSUCHE) {
                beste[i] = v;
                neu_bei[i] = neu;
                anzahl += anzahl < VERSUCHE;
            }
        }
    }
    for (i = 0; i < anzahl; i++) {
        beste[i].gewinn += beste[i].kosten / art->jahre;
        if (neu_bei[i] > 0) { /* ohne den geschätzten Unterhalt, versuchen kennt den echten */
            beste[i].gewinn += (long)eb_geld_entfernung(&w->staedte[beste[i].a].ort,
                                                        &w->staedte[beste[i].b].ort)
                                   * 5 / 4 * d->gleis_unterhalt
                               + (long)neu_bei[i] * d->bahnhof_unterhalt;
        }
        if (versuchen(w, art, &beste[i], neu_bei[i])) {
            return 1;
        }
        /* Mit viel Geld lag es nicht am Preis */
        if (w->firmen[0].kasse > 3 * beste[i].kosten) {
            meiden[beste[i].a][beste[i].b] = (uint16_t)(w->datum.jahr + 2);
        }
    }
    return 0;
}

/* Verkauft Züge mit Verlust und ersetzt alte. Täglich, weil es nur beim Halt geht. */
static void zuege_pflegen(eb_welt *w, const rechner_art *art, int ziel)
{
    const eb_spieldaten *d = w->daten;
    uint8_t bahnhof[EB_MAX_STAEDTE];
    eb_befehl z = {0};
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug alt = w->zuege[i];
        const int alter = w->datum.jahr - alt.kaufjahr;
        const int leben = d->lokarten[alt.lokart].lebensdauer;
        vorhaben v;

        if (alt.besitzer != 1 || alt.zustand != EB_ZUG_HAELT || alt.anzahl_halte < 2) {
            continue;
        }
        z.nummer = i;
        if (alter >= 2 && alt.gewinn_vorjahr < 0 && alter < leben) {
            (void)befehl(w, z, EB_BEFEHL_ZUG_VERKAUFEN, 0);
            continue;
        }
        if ((alter < leben && alter < 6) || w->datum.jahr >= ziel - 1) {
            continue;
        }
        v.a = w->bahnhoefe[alt.halte[0]].stadt;
        v.b = w->bahnhoefe[alt.halte[1]].stadt;
        if (v.a == EB_KEINE_STADT || v.b == EB_KEINE_STADT || v.a == v.b) {
            continue;
        }
        memset(bahnhof, KEINER, sizeof(bahnhof));
        bahnhof[v.a] = bahnhof_in(w, v.a);
        bahnhof[v.b] = bahnhof_in(w, v.b);
        /* So, als gäbe es den alten Zug nicht mehr */
        w->zuege[i].besitzer = 0;
        zug_rechnen(w, art, bahnhof, &v);
        w->zuege[i].besitzer = alt.besitzer;
        if (w->firmen[0].kasse < RESERVE + (long)d->lokarten[v.lok].preis + 3000
            || (alter < leben && (v.anzahl == 0 || v.lok == alt.lokart))
            || befehl(w, z, EB_BEFEHL_ZUG_VERKAUFEN, 0) != EB_OK) {
            continue;
        }
        if (v.anzahl > 0 && v.gewinn > v.kosten / art->jahre) {
            (void)zug_kaufen(w, &v);
        }
    }
}

/* Leitung entlang der Gleise, wo ein Zug auf einen anderen wartet, oder überall */
static void leitungen_bauen(eb_welt *w, int ueberall)
{
    int i, schritte;

    if (!eb_telegraf_vorhanden(w)) {
        return;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *z = &w->zuege[i];
        uint16_t feld, ziel;
        uint8_t zuletzt = EB_KEINE_RICHTUNG;

        if (z->besitzer != 1 || z->anzahl_halte != 2 || (!ueberall && z->zustand != EB_ZUG_WARTET)
            || w->firmen[0].kasse < 4 * RESERVE) {
            continue;
        }
        feld = w->bahnhoefe[z->halte[0]].feld;
        ziel = w->bahnhoefe[z->halte[1]].feld;
        for (schritte = 0; feld != ziel && schritte < 300; schritte++) {
            const uint8_t bits = eb_kreuzung_gleise(w, feld, 0);
            eb_befehl l = {0};
            uint8_t r = zuletzt; /* auf fremden Kreuzungen geradeaus */

            if (!eb_kreuzung_fremd(w, feld, 0)) {
                if (eb_netz_ist_knoten(bits, (uint8_t)eb_karte_halteplatz(&w->karte, feld))) {
                    r = eb_netz_richtung(&w->netz, &w->karte, feld, z->halte[1], ziel);
                } else { /* auf freier Strecke weiter, nur nicht zurück */
                    for (r = 0; r < 8 && (((bits >> r) & 1) == 0 || r == ((zuletzt + 4) & 7)); r++) {
                    }
                }
            }
            if (r > 7 || ((bits >> r) & 1) == 0) {
                break;
            }
            l.richtung = r;
            l.laenge = 1;
            (void)befehl(w, l, EB_BEFEHL_LEITUNG, feld);
            zuletzt = r;
            feld = eb_karte_nachbar(feld, r);
        }
    }
}

/* Baut eine Strecke auch ohne Aussicht auf Gewinn, wenn rest übrig bleibt */
static int strecke_leisten(eb_welt *w, uint8_t a, uint8_t b, long rest)
{
    memcpy(&probe, w, sizeof(probe));
    if (!strecke_bauen(&probe, a, b) || probe.firmen[0].kasse < rest) {
        return 0;
    }
    return strecke_bauen(w, a, b);
}

/* Die nächste Stadt ohne Bahnhof ans Netz. Klappt es nicht, erst in zwei Jahren wieder. */
static void stadt_dazu(eb_welt *w, long rest)
{
    int nah = 60;
    uint8_t a, b, von = 0, nach = 0;

    for (a = 0; a < w->anzahl_staedte; a++) {
        for (b = 0; bahnhof_in(w, a) != KEINER && b < w->anzahl_staedte; b++) {
            const int weit = eb_geld_entfernung(&w->staedte[a].ort, &w->staedte[b].ort);

            if (weit < nah && meiden[b][b] <= w->datum.jahr && bahnhof_in(w, b) == KEINER) {
                nah = weit;
                von = a;
                nach = b;
            }
        }
    }
    if (von != nach && !strecke_leisten(w, von, nach, rest)
        && w->firmen[0].kasse > 4 * rest) {
        meiden[nach][nach] = (uint16_t)(w->datum.jahr + 2);
    }
}

/* Was von den Aufgaben des Szenarios noch offen ist: je Monat ein Schritt. In den
   letzten fünf Jahren einer Etappe gibt er dafür mehr von seinem Geld aus. */
static void aufgaben_angehen(eb_welt *w)
{
    const eb_szenario *z = w->daten->szenario;
    uint8_t i;

    for (i = 0; i < z->anzahl_aufgaben; i++) {
        const eb_aufgabe *a = &z->aufgaben[i];
        const long rest = w->datum.jahr + 5 >= z->ende[a->etappe] ? 2 * RESERVE : 10 * RESERVE;

        if (w->aufgaben[i] != EB_AUFGABE_OFFEN || eb_szenario_stand(w, i) >= a->ziel
            || w->firmen[0].kasse < rest) {
            continue;
        }
        if (a->art == EB_AUFGABE_VERBINDEN) {
            (void)strecke_leisten(w, a->von, a->nach, rest);
        } else if (a->art == EB_AUFGABE_STAEDTE) {
            stadt_dazu(w, rest);
        } else if (a->art == EB_AUFGABE_TELEGRAF) {
            leitungen_bauen(w, 1);
        }
    }
}

static void tilgen(eb_welt *w)
{
    const eb_firma *f = &w->firmen[0];
    eb_befehl b = {0};
    uint8_t i;

    for (i = 1; i < f->anzahl_anleihen; i++) {
        if (f->anleihen[i] > f->anleihen[b.nummer]) {
            b.nummer = i;
        }
    }
    (void)befehl(w, b, EB_BEFEHL_ANLEIHE_ZURUECK, 0);
}

static void aktien_kaufen(eb_welt *w, uint8_t firma, int bis)
{
    eb_befehl b = {0};

    b.nummer = firma;
    b.anzahl = 1;
    while (w->firmen[firma].aktien[0] < bis && befehl(w, b, EB_BEFEHL_AKTIEN_KAUFEN, 0) == EB_OK
           && w->firmen[0].kasse > RESERVE) {
    }
}

/* Eigene Aktien schützen, sind aber nichts wert. Früh kosten sie wenig, deshalb
   wartet er nicht auf einen Käufer. Vorher baut er aber genug Strecken: Geld in
   eigenen Aktien verdient nichts. */
static void schuetzen(eb_welt *w)
{
    const eb_firma *f = &w->firmen[0];
    int gefahr = 0, i;

    for (i = 1; i < EB_MAX_FIRMEN; i++) {
        gefahr = gefahr || f->aktien[i] >= GEFAHR;
    }
    if (gefahr || (eigene_zuege(w) >= ZUEGE_ZUERST && f->kasse > 40 * (long)f->kurs)) {
        aktien_kaufen(w, 0, EB_AKTIEN / 2);
    }
}

/* Übernimmt, was er sich leisten kann, und kauft sich in die nächste Firma ein.
   Ergebnis 1 = Er spart auf eine Übernahme. */
static int zur_boerse(eb_welt *w, int ziel)
{
    eb_firma *f = w->firmen;
    int sparen = 0, runde;
    uint8_t i;

    for (i = 1; i < EB_MAX_FIRMEN; i++) {
        eb_befehl b = {0};

        b.nummer = i;
        if (f[i].aktiv && f[i].aktien[0] > EB_AKTIEN / 2
            && befehl(w, b, EB_BEFEHL_UEBERNEHMEN, 0) != EB_OK) {
            sparen = 1;
        }
    }
    if (sparen || w->datum.jahr >= ziel - 1) {
        return sparen;
    }
    /* Erst die, von der er schon am meisten hat, sonst die mit dem meisten
       Gewinn je Taler Preis */
    for (runde = 1; runde < EB_MAX_FIRMEN; runde++) {
        double bester = 0;
        uint8_t wahl = 0;

        for (i = 1; i < EB_MAX_FIRMEN; i++) {
            const double punkte =
                f[i].aktien[0] + (double)(eb_bank_gewinn(&f[i]) + 1) / ((double)eb_boerse_preis(w, i) * EB_AKTIEN);

            if (f[i].aktiv && punkte > bester && f[i].gekauft[0] < w->daten->aktien_jahr
                && f[i].aktien[i] < EB_AKTIEN / 2 && eb_boerse_frei(w, i) > 0) {
                bester = punkte;
                wahl = i;
            }
        }
        if (wahl == 0) {
            break;
        }
        aktien_kaufen(w, wahl, EB_AKTIEN / 2 + 1);
    }
    return 0;
}

void rechner_beginnen(void)
{
    memset(meiden, 0, sizeof(meiden));
}

void rechner_zug(eb_welt *w, const rechner_art *art, int ziel)
{
    static int sparen;
    const eb_firma *f = &w->firmen[0];
    int i;

    if (w->tick == 0) {
        sparen = 0;
    }
    if (w->datum.viertel != 0 || f->minusjahre >= EB_PLEITE_JAHRE || !f->aktiv) {
        return;
    }
    zuege_pflegen(w, art, ziel);
    if (w->datum.tag != 1) {
        return;
    }
    if (w->datum.jahr >= ziel - 1) { /* im letzten Jahr nur noch Schulden weg */
        while (f->anzahl_anleihen > 0 && f->kasse > w->daten->anleihe + 4 * RESERVE) {
            tilgen(w);
        }
    } else {
        for (i = 0; i < 3 && !sparen && ausbauen(w, art); i++) {
        }
        if (art->telegraf) {
            leitungen_bauen(w, 0);
        }
        if (art->aufgaben && w->szenario == 1 && !sparen) {
            aufgaben_angehen(w);
        }
        while (f->anzahl_anleihen > 0 && f->kasse > 150000 && !sparen) {
            tilgen(w);
        }
    }
    schuetzen(w);
    if (art->aktien) {
        sparen = zur_boerse(w, ziel);
    }
    while (f->kasse < 0 && leihen(w, art)) {
    }
}
