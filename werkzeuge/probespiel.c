/* Zum Balancieren: spielt ganze Partien in sechs Spielweisen und zeigt, wie
   sich Kasse, Firmenwert und Netz entwickeln. Liest daten/spiel, ein neuer Build ist nach
   einer Änderung nicht nötig.

   Aufruf: probespiel [Datenordner] [Kartennummer] [Jahre] [Spielweise 0 bis 5]
           probespiel [Datenordner] strategien [Karten] [Strategie 0 bis 2]
           probespiel [Datenordner] rheinruhr [Partien] [Strategie 0 bis 2]
           probespiel [Datenordner] szenario [Partien] [Strategie 0 bis 2] [ohne]
           probespiel [Datenordner] gegen [Partien] [Gegner 1 bis 3]
   Am Ende jedes Aufrufs kann leicht, mittel oder schwer stehen: So stark sind
   die Gegner, sonst schwer.

   Kartennummer 0 ist die Karte von Rhein und Ruhr, jede andere eine Zufallskarte.

   Mit "strategien" spielt es stattdessen die drei Strategien der Abnahme von
   Phase 3 bis zum Zieljahr, jede gegen alle drei Gegner. Mit "rheinruhr" auch,
   aber jede Partie auf derselben Karte und nur mit anderem Zufall. "szenario"
   spielt dort bis 1914 und zeigt die Punkte. Mit "ohne" verfolgen die Strategien
   die Aufgaben nicht. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_ausweiche.h"
#include "eb_bank.h"
#include "eb_geld.h"
#include "eb_nachricht.h"
#include "eb_rang.h"
#include "eb_szenario.h"
#include "eb_welt.h"
#include "rechner.h"
#include "spieldaten_lesen.h"
#include "strecke.h"

#define STILLSTAND 0 /* baut die erste Strecke und schaut dann nur zu */
#define EINSTEIGER 1 /* schließt jedes halbe Jahr die nächste Stadt an */
#define AUSBAUER 2   /* schließt Städte an, sobald das Geld reicht, kauft neue Lokarten */
#define VERDICHTER 3 /* dasselbe, dazu immer mehr Züge auf der besten Strecke */
#define WAGHALS 4    /* gibt jeden Monat alles aus, ohne zu rechnen */
#define ANLEIHER 5   /* wie der Ausbauer, baut aber mit geliehenem Geld schneller */
#define SPIELWEISEN 6

#define NAH 4 /* so viele neue Städte werden versucht */
#define AUSWEICHEN_ALLE 14 /* Felder */

static const char *const namen[SPIELWEISEN] = {"Nur die erste Strecke", "Einsteiger", "Ausbauer",
                                               "Verdichter", "Waghals", "Ausbauer mit Anleihen"};

static spieldaten_t s;
static eb_welt welt, probe;
static int stufe; /* der Gegner, EB_STUFE_... */
static uint32_t zufall;
static uint16_t gescheitert[EB_MAX_STAEDTE]; /* in diesem Jahr war kein Anschluss möglich */

static uint32_t wuerfeln(uint32_t anzahl)
{
    zufall = zufall * 1103515245U + 12345U;
    return (zufall >> 16) % anzahl;
}

/* --- Bauen und kaufen, auf jeder Welt --- */

static uint8_t befehl(eb_welt *w, eb_befehl b, uint8_t art, uint16_t feld)
{
    b.tick = w->tick;
    b.art = art;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    return eb_welt_befehl(w, &b);
}

static uint16_t stadtfeld(const eb_welt *w, uint8_t stadt)
{
    return eb_karte_feld(w->staedte[stadt].ort.x, w->staedte[stadt].ort.y);
}

static uint8_t bahnhof_von(const eb_welt *w, uint8_t stadt)
{
    return eb_welt_bahnhof(w, stadtfeld(w, stadt));
}

static int abstand(const eb_welt *w, uint8_t a, uint8_t b)
{
    const int dx = abs((int)w->staedte[a].ort.x - (int)w->staedte[b].ort.x);
    const int dy = abs((int)w->staedte[a].ort.y - (int)w->staedte[b].ort.y);

    return dx > dy ? dx : dy;
}

/* Gleis auf dem günstigsten Weg, Ausweichstellen unterwegs, zwei Bahnhöfe */
static int verbinden(eb_welt *w, uint8_t a, uint8_t b)
{
    const eb_befehl leer = {0};
    const uint16_t ziel = stadtfeld(w, b);
    uint16_t feld = stadtfeld(w, a);
    int seit = 0;
    uint8_t e;

    eb_strecke_suchen(w, feld, ziel);
    while (feld != ziel) {
        eb_befehl g = {0};

        g.laenge = 1;
        g.richtung = eb_strecke_weiter[feld];
        e = befehl(w, g, EB_BEFEHL_GLEIS, feld);
        if (e != EB_OK && e != EB_NICHTS_ZU_TUN) {
            return 0;
        }
        feld = eb_karte_nachbar(feld, g.richtung);
    }
    e = bahnhof_von(w, a) == EB_MAX_BAHNHOEFE ? befehl(w, leer, EB_BEFEHL_BAHNHOF, stadtfeld(w, a)) : EB_OK;
    if (e != EB_OK
        || (bahnhof_von(w, b) == EB_MAX_BAHNHOEFE
            && befehl(w, leer, EB_BEFEHL_BAHNHOF, stadtfeld(w, b)) != EB_OK)) {
        return 0;
    }
    for (feld = stadtfeld(w, a); feld != ziel; feld = eb_karte_nachbar(feld, eb_strecke_weiter[feld])) {
        if (eb_karte_halteplatz(&w->karte, feld)
            || (seit >= AUSWEICHEN_ALLE
                && eb_ausweiche_bauen(w, 0, feld, eb_strecke_weiter[feld]))) {
            seit = 0;
        }
        seit++;
    }
    return 1;
}

/* Stärkste Lok im Angebot, an Tempo mal Zugkraft gemessen */
static uint8_t beste_lok(const eb_welt *w)
{
    const eb_spieldaten *d = w->daten;
    uint32_t wert = 0;
    uint8_t beste = 0, i;

    for (i = 0; i < d->anzahl_lokarten; i++) {
        const eb_lokart *l = &d->lokarten[i];

        if (l->ab_jahr <= w->datum.jahr && w->datum.jahr <= l->bis_jahr
            && (uint32_t)l->tempo * l->zugkraft > wert) {
            wert = (uint32_t)l->tempo * l->zugkraft;
            beste = i;
        }
    }
    return beste;
}

/* Wagen nach geschätztem Erlös je Rundfahrt, bis die Zugkraft erreicht ist */
static uint8_t wagen_waehlen(const eb_welt *w, uint8_t a, uint8_t b, uint8_t lok, uint8_t *liste)
{
    const eb_spieldaten *d = w->daten;
    const eb_lokart *l = &d->lokarten[lok];
    const int tage = abstand(w, a, b) * 256 / (l->tempo * d->tempo_massstab * EB_TICKS_PRO_TAG) + 3;
    uint8_t je_ware[EB_MAX_WAREN] = {0};
    int tonnen = 0;
    uint8_t anzahl = 0;

    while (anzahl < EB_MAX_WAGEN) {
        long bester = 0;
        uint8_t ware = 0, i, k;

        for (i = 0; i < d->anzahl_waren; i++) {
            long wert = 0;

            for (k = 0; k < 2; k++) {
                const uint8_t von = k == 0 ? a : b;
                const uint8_t nach = k == 0 ? b : a;
                /* Lagerbestand auf ein halbes Jahr verteilt */
                const long da = (long)w->staedte[von].angebot[i] * tage * 2 / 90 - je_ware[i] * 100L;

                if (da > 0 && w->staedte[nach].bedarf[i] > 0) {
                    wert += eb_geld_erloes(w, i, (uint8_t)(da > 100 ? 100 : da), von, nach,
                                           (uint16_t)tage, eb_nachricht_preis(w, 0, nach, i));
                }
            }
            if (wert > bester && tonnen + d->waren[i].gewicht <= l->zugkraft) {
                bester = wert;
                ware = i;
            }
        }
        if (bester == 0) {
            break;
        }
        liste[anzahl++] = ware;
        je_ware[ware]++;
        tonnen += d->waren[ware].gewicht;
    }
    return anzahl;
}

static int zug_kaufen(eb_welt *w, uint8_t a, uint8_t b)
{
    eb_befehl z = {0};

    while (z.nummer < EB_MAX_ZUEGE && w->zuege[z.nummer].besitzer != 0) {
        z.nummer++;
    }
    z.wert = beste_lok(w);
    if (befehl(w, z, EB_BEFEHL_ZUG_KAUFEN, stadtfeld(w, a)) != EB_OK) {
        return 0;
    }
    z.anzahl = wagen_waehlen(w, a, b, z.wert, z.liste);
    if (z.anzahl == 0 || befehl(w, z, EB_BEFEHL_ZUG_WAGEN, 0) != EB_OK) {
        return 0;
    }
    z.anzahl = 2;
    z.liste[0] = bahnhof_von(w, a);
    z.liste[1] = bahnhof_von(w, b);
    return befehl(w, z, EB_BEFEHL_ZUG_FAHRPLAN, 0) == EB_OK;
}

/* Alte Lok weg, neue her, auf derselben Strecke. Geht nur beim Halt. */
static int zug_ersetzen(eb_welt *w, uint8_t nummer)
{
    const eb_zug alt = w->zuege[nummer];
    eb_befehl z = {0};

    z.nummer = nummer;
    return alt.zustand == EB_ZUG_HAELT && befehl(w, z, EB_BEFEHL_ZUG_VERKAUFEN, 0) == EB_OK
           && zug_kaufen(w, w->bahnhoefe[alt.halte[0]].stadt, w->bahnhoefe[alt.halte[1]].stadt);
}

/* --- Entscheiden --- */

typedef struct {
    uint8_t art; /* 0 = nichts, 1 = neue Strecke mit Zug, 2 = weiterer Zug, 3 = Lok ersetzen */
    uint8_t a;
    uint8_t b;
} plan;

static int ausfuehren(eb_welt *w, const plan *p)
{
    switch (p->art) {
    case 1:
        return verbinden(w, p->a, p->b) && zug_kaufen(w, p->a, p->b);
    case 2:
        return zug_kaufen(w, p->a, p->b);
    default:
        return zug_ersetzen(w, p->a);
    }
}

/* Führt den Plan nur aus, wenn er ganz gelingt und reserve übrig bleibt */
static int wagen(eb_welt *w, const plan *p, long reserve)
{
    memcpy(&probe, w, sizeof(probe));
    if (!ausfuehren(&probe, p) || probe.firmen[0].kasse < reserve) {
        return 0;
    }
    memcpy(w, &probe, sizeof(*w));
    return 1;
}

static int angeschlossen(const eb_welt *w, uint8_t stadt)
{
    return bahnhof_von(w, stadt) != EB_MAX_BAHNHOEFE;
}

/* Die nächste freie Stadt zum Netz, die nicht schon in weg steht */
static int naechste_stadt(const eb_welt *w, const uint8_t *weg, plan *p)
{
    int bester = 1000;
    uint8_t a, b;

    p->art = 1;
    for (a = 0; a < w->anzahl_staedte; a++) {
        if (!angeschlossen(w, a)) {
            continue;
        }
        for (b = 0; b < w->anzahl_staedte; b++) {
            if (!angeschlossen(w, b) && !weg[b] && abstand(w, a, b) < bester) {
                bester = abstand(w, a, b);
                p->a = a;
                p->b = b;
            }
        }
    }
    return bester < 1000;
}

/* Klappt es mit der nächsten Stadt nicht, dann mit der übernächsten */
static int stadt_anschliessen(long reserve)
{
    const eb_spieldaten *d = welt.daten;
    uint8_t weg[EB_MAX_STAEDTE] = {0};
    plan p;
    int i;

    for (i = 0; i < welt.anzahl_staedte; i++) {
        weg[i] = gescheitert[i] == welt.datum.jahr;
    }
    for (i = 0; i < NAH && naechste_stadt(&welt, weg, &p); i++) {
        /* Billiger als durch die Ebene geht es nicht */
        const long mindestens = (long)abstand(&welt, p.a, p.b) * d->gleis[EB_EBENE] + d->bahnhof
                                + d->lokarten[beste_lok(&welt)].preis;

        weg[p.b] = 1;
        if (welt.firmen[0].kasse < reserve + mindestens) {
            continue;
        }
        if (wagen(&welt, &p, reserve)) {
            return 1;
        }
        /* Mit viel Geld liegt es nicht am Preis: erst nächstes Jahr wieder */
        if (welt.firmen[0].kasse > reserve + 3 * mindestens) {
            gescheitert[p.b] = welt.datum.jahr;
        }
    }
    return 0;
}

/* Noch ein Zug dorthin, wo im Vorjahr am meisten verdient wurde */
static void beste_strecke_verstaerken(void)
{
    plan p = {2, 0, 0};
    long bester = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &welt.zuege[i];

        if (zug->besitzer == 1 && zug->anzahl_halte == 2 && zug->gewinn_vorjahr > bester) {
            bester = zug->gewinn_vorjahr;
            p.a = welt.bahnhoefe[zug->halte[0]].stadt;
            p.b = welt.bahnhoefe[zug->halte[1]].stadt;
        }
    }
    if (bester > 0) {
        (void)wagen(&welt, &p, 10000);
    }
}

/* Loks am Ende ihrer Lebensdauer ersetzt jeder, der überhaupt spielt */
static void loks_erneuern(int modern)
{
    const uint8_t beste = beste_lok(&welt);
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &welt.zuege[i];
        const plan p = {3, i, 0};
        const int alter = welt.datum.jahr - zug->kaufjahr;

        if (zug->besitzer == 1 && zug->zustand == EB_ZUG_HAELT
            && (alter >= welt.daten->lokarten[zug->lokart].lebensdauer
                || (modern && alter >= 5 && zug->lokart != beste))) {
            (void)wagen(&welt, &p, 1000);
        }
    }
}

/* Leiht, solange der Zins höchstens normal ist, und tauscht teure Anleihen
   gegen billigere. Tilgt, wenn viel mehr in der Kasse liegt als nötig. */
static void bank(void)
{
    const eb_firma *f = &welt.firmen[0];
    const uint8_t zins = eb_bank_zins(&welt);
    eb_befehl b = {0};
    uint8_t i;

    for (i = 0; i < f->anzahl_anleihen; i++) {
        if (f->kasse > 200000 || (f->anleihen[i] > zins + 1 && f->kasse > 40000)) {
            b.nummer = i;
            (void)befehl(&welt, b, EB_BEFEHL_ANLEIHE_ZURUECK, 0);
            return;
        }
    }
    if (zins <= welt.daten->anleihe_zins && f->kasse < 40000) {
        (void)befehl(&welt, b, EB_BEFEHL_ANLEIHE, 0);
    }
}

static void spielzug(int weise)
{
    const int erster = welt.datum.tag == 1 && welt.datum.viertel == 0;
    plan p = {0, 0, 0};

    if (weise == STILLSTAND || welt.datum.viertel != 0) {
        return;
    }
    if (weise == ANLEIHER && erster) {
        bank();
    }
    loks_erneuern(weise == AUSBAUER || weise == VERDICHTER || weise == ANLEIHER);
    if (weise == EINSTEIGER && erster && welt.datum.monat % 6 == 1) {
        (void)stadt_anschliessen(10000);
    } else if ((weise == AUSBAUER || weise == VERDICHTER || weise == ANLEIHER) && erster) {
        if (!stadt_anschliessen(5000) && weise == VERDICHTER && welt.datum.monat % 3 == 1) {
            beste_strecke_verstaerken();
        }
    } else if (weise == WAGHALS && erster) {
        int i;

        for (i = 0; i < 5; i++) {
            p.art = (uint8_t)(1 + wuerfeln(2));
            p.a = (uint8_t)wuerfeln(welt.anzahl_staedte);
            p.b = (uint8_t)wuerfeln(welt.anzahl_staedte);
            if (p.a != p.b && angeschlossen(&welt, p.a) && (p.art == 1 || angeschlossen(&welt, p.b))
                && abstand(&welt, p.a, p.b) < 70) {
                (void)wagen(&welt, &p, 0);
            }
        }
    }
}

/* Womit wird gefahren? Eine Ware ohne Wagen lohnt sich nicht oder ist nie in
   Reichweite. */
static void wagen_zeigen(void)
{
    int anzahl[EB_MAX_WAREN] = {0};
    int i, k;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        for (k = 0; welt.zuege[i].besitzer != 0 && k < welt.zuege[i].anzahl_wagen; k++) {
            anzahl[welt.zuege[i].wagen[k]]++;
        }
    }
    printf("\n  Wagen am Ende:");
    for (i = 0; i < welt.daten->anzahl_waren; i++) {
        printf(" %s %d%s", s.waren[i], anzahl[i], i + 1 < welt.daten->anzahl_waren ? "," : "\n");
    }
}

static long ohne_bau(const eb_firma *f)
{
    return (long)f->letztes_jahr[EB_POSTEN_ERLOES] + f->letztes_jahr[EB_POSTEN_STRECKE]
           + f->letztes_jahr[EB_POSTEN_ZUEGE] + f->letztes_jahr[EB_POSTEN_ZINSEN];
}

/* Von der ersten Stadt zu einer in Reichweite, etwa 30 Felder */
static plan erste_strecke(void)
{
    plan erste = {1, 0, 0};
    int nah = 1000;
    uint8_t b;

    for (b = 1; b < welt.anzahl_staedte; b++) {
        const int d = abs(abstand(&welt, 0, b) - 30);

        if (d < nah) {
            nah = d;
            erste.b = b;
        }
    }
    return erste;
}

static int spielen(int weise, uint32_t karte, int jahre)
{
    const eb_befehl leer = {0};
    const eb_firma *f = &welt.firmen[0];
    plan erste;
    long summe = 0, einsatz;
    int bezahlt = 0, jahr;
    uint8_t b;

    zufall = karte;
    memset(gescheitert, 0, sizeof(gescheitert));
    if (eb_welt_anlegen(&welt, (uint32_t)sizeof(welt), karte, &s.daten) == NULL
        || befehl(&welt, leer, EB_BEFEHL_GRUENDEN, 0) != EB_OK) {
        fprintf(stderr, "Die Spielwelt entsteht nicht\n");
        return 0;
    }
    erste = erste_strecke();
    printf("\n%s\n\n", namen[weise]);
    if (!wagen(&welt, &erste, 0)) {
        printf("  Das Startkapital reicht nicht für die erste Strecke.\n");
        return 1;
    }
    einsatz = -(long)f->dieses_jahr[EB_POSTEN_BAU] - f->dieses_jahr[EB_POSTEN_FAHRZEUGE];
    printf("  %4s %4s %10s %10s %10s %10s %10s %6s %6s %6s\n", "Jahr", "Lage", "Kasse", "Wert", "Anleihen",
           "Gewinn", "Ausgebaut", "Züge", "Städte", "warten");
    for (jahr = 1; jahr <= jahre; jahr++) {
        uint32_t t;
        int zuege = 0, staedte = 0, warten = 0;

        for (t = 0; t < EB_TICKS_PRO_JAHR; t++) {
            spielzug(weise);
            eb_welt_tick(&welt);
        }
        summe += ohne_bau(f);
        if (!bezahlt && weise == STILLSTAND && summe >= einsatz) {
            bezahlt = jahr;
        }
        for (b = 0; b < EB_MAX_ZUEGE; b++) {
            zuege += welt.zuege[b].besitzer == 1;
            warten += welt.zuege[b].besitzer == 1 && welt.zuege[b].zustand == EB_ZUG_WARTET;
        }
        for (b = 0; b < welt.anzahl_staedte; b++) {
            staedte += angeschlossen(&welt, b);
        }
        if (jahr <= 5 || jahr % 5 == 0 || f->minusjahre > 0) {
            printf("  %4d %4d %10ld %10ld %10ld %10ld %10ld %6d %6d %6d%s\n", jahr, welt.konjunktur, (long)f->kasse,
                   (long)f->wert_neujahr, (long)f->anzahl_anleihen * welt.daten->anleihe, ohne_bau(f),
                   -(long)f->letztes_jahr[EB_POSTEN_BAU] - f->letztes_jahr[EB_POSTEN_FAHRZEUGE], zuege,
                   staedte, warten, f->minusjahre > 0 ? "  im Minus" : "");
        }
        if (f->minusjahre >= EB_PLEITE_JAHRE) {
            printf("  Pleite nach %d Jahren.\n", jahr);
            break;
        }
    }
    if (weise == EINSTEIGER || weise == AUSBAUER) {
        wagen_zeigen();
    }
    if (weise == STILLSTAND) {
        printf("\n  Einsatz %ld Taler, ", einsatz);
        if (bezahlt) {
            printf("verdient nach %d Jahren\n", bezahlt);
        } else {
            printf("nie wieder verdient\n");
        }
    }
    return 1;
}

/* --- Die drei Strategien --- */

#define TESTKARTEN 4 /* zählen für die Abnahme: 1838, 1, 2 und 3 */
#define NOETIG 3     /* auf so vielen davon muss jede Strategie gewinnen */

static const rechner_art strategien[] = {
    /* Name, Schwerpunkt, Züge, Jahre, Anleihen, Aktien, Telegraf, Aufgaben */
    {"Großes Netz mit Post und Passagieren", 50, 0, EB_MAX_ZUEGE, 12, 8, 0, 1, 0},
    {"Fracht mit Betrieben", 0, 50, EB_MAX_ZUEGE, 12, 8, 0, 1, 0},
    {"Börse mit Übernahmen", 0, 0, 10, 6, 8, 1, 0, 0},
};

/* Eine ganze Partie im Szenario. Ergebnis: Punkte, -1 = Fehler */
static int szenario_partie(const rechner_art *art, uint32_t karte)
{
    const eb_szenario *z = s.daten.szenario;
    uint16_t seit[EB_MAX_AUFGABEN] = {0};
    long wert[EB_ETAPPEN] = {0};
    eb_befehl b = {0};
    int i;

    if (eb_welt_anlegen(&welt, (uint32_t)sizeof(welt), karte, &s.daten) == NULL) {
        return -1;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        b.firma = (uint8_t)i;
        b.wert = (uint8_t)i;
        b.nummer = i > 0 ? (uint8_t)stufe : 0;
        if (befehl(&welt, b, EB_BEFEHL_GRUENDEN, 0) != EB_OK) {
            return -1;
        }
    }
    b.firma = 0;
    if (befehl(&welt, b, EB_BEFEHL_SZENARIO, 0) != EB_OK) {
        return -1;
    }
    rechner_beginnen();
    while (welt.datum.jahr < eb_szenario_zieljahr(&welt)) {
        rechner_zug(&welt, art, eb_szenario_zieljahr(&welt));
        eb_welt_tick(&welt);
        for (i = 0; i < z->anzahl_aufgaben; i++) {
            if (seit[i] == 0 && welt.aufgaben[i] == EB_AUFGABE_ERLEDIGT) {
                seit[i] = welt.datum.jahr;
            }
        }
        for (i = 0; i < EB_ETAPPEN; i++) {
            if (wert[i] == 0 && welt.datum.jahr == z->ende[i]) {
                wert[i] = (long)welt.firmen[0].wert_neujahr;
            }
        }
    }
    printf("  %5lu %6u %6u", (unsigned long)karte, (unsigned)eb_szenario_punkte(&welt),
           (unsigned)welt.firmen[0].platz);
    for (i = 0; i < EB_ETAPPEN; i++) {
        printf(" %11ld", wert[i]);
    }
    printf("  ");
    for (i = 0; i < z->anzahl_aufgaben; i++) {
        if (seit[i] != 0) {
            printf(" %4u", (unsigned)seit[i]);
        } else {
            printf("    -");
        }
    }
    printf("%s\n", welt.firmen[0].uebernommen != 0 ? "  ÜBERNOMMEN" : !welt.firmen[0].aktiv ? "  PLEITE" : "");
    return eb_szenario_punkte(&welt);
}

static int szenario_spielen(int partien, int nur, int aufgaben)
{
    int i, k;

    if (s.daten.szenario == NULL) {
        fprintf(stderr, "Zu diesen Daten gehört kein Szenario\n");
        return 0;
    }
    s.daten.karte = &s.karte;
    printf("SZENARIO gegen alle drei Gegner, bis zum 1. Januar %u, Firmenwert in Taler\n"
           "Rechts steht, in welchem Jahr jede Aufgabe erledigt war\n",
           (unsigned)s.daten.szenario->ende[EB_ETAPPEN - 1]);
    for (i = 0; i < (int)(sizeof(strategien) / sizeof(strategien[0])); i++) {
        rechner_art art = strategien[i];
        long summe = 0;

        if (nur >= 0 && nur != i) {
            continue;
        }
        art.aufgaben = aufgaben;
        printf("\n%s\n\n  %5s %6s %6s %11u %11u %11u\n", art.name, "Start", "Punkte", "Platz",
               (unsigned)s.daten.szenario->ende[0], (unsigned)s.daten.szenario->ende[1],
               (unsigned)s.daten.szenario->ende[2]);
        for (k = 0; k < partien; k++) {
            const int punkte = szenario_partie(&art, k == 0 ? 1838 : (uint32_t)k);

            if (punkte < 0) {
                return 0;
            }
            summe += punkte;
        }
        printf("  Im Mittel %ld von %u Punkten\n", summe / partien,
               (unsigned)eb_szenario_punkte_alle(s.daten.szenario));
    }
    return 1;
}

/* Eine Partie bis zum Zieltag. Ergebnis 1 = gewonnen, -1 = Fehler */
static int strategie_spielen(const rechner_art *art, uint32_t karte)
{
    eb_befehl b = {0};
    int zuege = 0, wagen_alle = 0, wagen_fracht = 0, i, k;
    long gegner = 0;

    if (eb_welt_anlegen(&welt, (uint32_t)sizeof(welt), karte, &s.daten) == NULL) {
        return -1;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        b.firma = (uint8_t)i;
        b.wert = (uint8_t)i;
        b.nummer = i > 0 ? (uint8_t)stufe : 0;
        if (befehl(&welt, b, EB_BEFEHL_GRUENDEN, 0) != EB_OK) {
            return -1;
        }
    }
    rechner_beginnen();
    while (welt.datum.jahr < s.daten.zieljahr) {
        rechner_zug(&welt, art, s.daten.zieljahr);
        eb_welt_tick(&welt);
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege += welt.zuege[i].besitzer == 1;
        for (k = 0; welt.zuege[i].besitzer == 1 && k < welt.zuege[i].anzahl_wagen; k++) {
            wagen_alle++;
            wagen_fracht += s.daten.waren[welt.zuege[i].wagen[k]].erzeugt == 0;
        }
    }
    printf("  %5lu %6u %10ld", (unsigned long)karte, (unsigned)welt.firmen[0].platz,
           (long)welt.firmen[0].wert_neujahr);
    for (i = 1; i < EB_MAX_FIRMEN; i++) {
        const eb_firma *f = &welt.firmen[i];

        if (f->aktiv) {
            gegner = f->wert_neujahr > gegner ? f->wert_neujahr : gegner;
        }
    }
    printf(" %10ld %6d %5d %%  ", gegner, zuege, wagen_alle > 0 ? wagen_fracht * 100 / wagen_alle : 0);
    for (i = 1; i < EB_MAX_FIRMEN; i++) {
        const eb_firma *f = &welt.firmen[i];

        printf(" %s%s", s.gegner[i - 1],
               f->uebernommen == 1 ? " von dir übernommen," : f->uebernommen ? " übernommen,"
               : f->aktiv ? "," : " pleite,");
    }
    if (welt.firmen[0].uebernommen != 0) {
        printf(" DU BIST ÜBERNOMMEN");
    } else if (welt.firmen[0].minusjahre >= EB_PLEITE_JAHRE) {
        printf(" DU BIST PLEITE");
    }
    printf("\n");
    return welt.firmen[0].platz == 1;
}

/* nur = nur diese Strategie, -1 = alle */
static int strategien_spielen(int karten, int feste, int nur)
{
    int bestanden = 1, i, k;

    s.daten.karte = feste ? &s.karte : NULL;
    printf("DREI STRATEGIEN gegen alle drei Gegner, bis zum 1. Januar %u, Beträge in Taler\n",
           (unsigned)s.daten.zieljahr);
    if (feste) {
        printf("Immer die Karte von Rhein und Ruhr, die Nummer ist der Startwert für den Zufall\n");
    }
    for (i = 0; i < (int)(sizeof(strategien) / sizeof(strategien[0])); i++) {
        int gewonnen = 0, zaehlt = 0;

        if (nur >= 0 && i != nur) {
            continue;
        }
        printf("\n%s\n\n  %5s %6s %10s %10s %6s %7s\n", strategien[i].name, "Karte", "Platz", "Wert",
               "Gegner", "Züge", "Fracht");
        for (k = 0; k < karten; k++) {
            const int ergebnis = strategie_spielen(&strategien[i], k == 0 ? 1838 : (uint32_t)k);

            if (ergebnis < 0) {
                return 0;
            }
            gewonnen += ergebnis;
            zaehlt += k < TESTKARTEN ? ergebnis : 0;
        }
        printf("  Gewonnen auf %d von %d Karten", gewonnen, karten);
        if (karten >= TESTKARTEN) {
            printf(", auf den Testkarten %d von %d: %s", zaehlt, TESTKARTEN,
                   zaehlt >= NOETIG ? "bestanden" : "NICHT BESTANDEN");
            bestanden = bestanden && zaehlt >= NOETIG;
        }
        printf("\n");
    }
    if (karten >= TESTKARTEN) {
        printf("\n%s: %s\n", nur < 0 ? "Abnahme" : "Diese Strategie", bestanden ? "bestanden" : "NICHT BESTANDEN");
    }
    return 1;
}

/* Wie ergeht es jemandem, der nicht rechnet, gegen so viele Gegner? Auf der
   Karte von Rhein und Ruhr, im freien Spiel */
static int gegen_gegner(int weise, int gegner, int partien)
{
    static const uint16_t jahre[4] = {1845, 1850, 1860, 1880};
    int vorn[4] = {0}, uebernommen = 0, pleite = 0, k, i;
    double ich[4] = {0}, er[4] = {0};

    s.daten.karte = &s.karte;
    for (k = 0; k < partien; k++) {
        eb_befehl b = {0};
        plan erste;
        int j = 0;

        zufall = (uint32_t)k;
        memset(gescheitert, 0, sizeof(gescheitert));
        if (eb_welt_anlegen(&welt, (uint32_t)sizeof(welt), k == 0 ? 1838 : (uint32_t)k, &s.daten) == NULL) {
            return 0;
        }
        for (i = 0; i <= gegner; i++) {
            b.firma = (uint8_t)i;
            b.wert = (uint8_t)i;
            b.nummer = i > 0 ? (uint8_t)stufe : 0;
            if (befehl(&welt, b, EB_BEFEHL_GRUENDEN, 0) != EB_OK) {
                return 0;
            }
        }
        erste = erste_strecke();
        (void)wagen(&welt, &erste, 0);
        while (j < 4) {
            long bester = 0;

            if (welt.firmen[0].aktiv && welt.firmen[0].minusjahre < EB_PLEITE_JAHRE) {
                spielzug(weise);
            }
            eb_welt_tick(&welt);
            if (welt.datum.jahr < jahre[j]) {
                continue;
            }
            for (i = 1; i <= gegner; i++) {
                if (welt.firmen[i].aktiv && welt.firmen[i].wert_neujahr > bester) {
                    bester = welt.firmen[i].wert_neujahr;
                }
            }
            if (welt.firmen[0].aktiv && welt.firmen[0].minusjahre < EB_PLEITE_JAHRE) {
                ich[j] += welt.firmen[0].wert_neujahr;
                vorn[j] += welt.firmen[0].wert_neujahr >= bester;
            }
            er[j] += bester;
            j++;
        }
        uebernommen += welt.firmen[0].uebernommen != 0;
        pleite += welt.firmen[0].minusjahre >= EB_PLEITE_JAHRE;
    }
    printf("  %-24s gegen %d:", namen[weise], gegner);
    for (k = 0; k < 4; k++) {
        printf("  %u %5.0f/%5.0f %3d%%", (unsigned)jahre[k], ich[k] / partien / 1000, er[k] / partien / 1000,
               vorn[k] * 100 / partien);
    }
    printf("  übernommen %d, pleite %d\n", uebernommen, pleite);
    return 1;
}

int main(int argc, char *argv[])
{
    const uint32_t karte = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : 1838;
    const int jahre = argc > 3 ? atoi(argv[3]) : 40;
    int weise;

    stufe = stufe_lesen(&argc, argv);
    if (!spieldaten_lesen(argc > 1 ? argv[1] : "daten/spiel", &s)) {
        return 1;
    }
    if (!startkarte_daneben_lesen(argc > 1 ? argv[1] : "daten/spiel", &s)) {
        return 1;
    }
    if (argc > 2 && (strcmp(argv[2], "strategien") == 0 || strcmp(argv[2], "rheinruhr") == 0)) {
        const int karten = argc > 3 ? atoi(argv[3]) : TESTKARTEN;

        return strategien_spielen(karten < 1 ? 1 : karten, argv[2][0] == 'r',
                                  argc > 4 ? atoi(argv[4]) : -1) ? 0 : 1;
    }
    if (argc > 2 && strcmp(argv[2], "szenario") == 0) {
        const int partien = argc > 3 ? atoi(argv[3]) : 1;

        return szenario_spielen(partien < 1 ? 1 : partien, argc > 4 ? atoi(argv[4]) : -1,
                                argc <= 5 || strcmp(argv[5], "ohne") != 0) ? 0 : 1;
    }
    if (argc > 2 && strcmp(argv[2], "gegen") == 0) {
        const int partien = argc > 3 ? atoi(argv[3]) : 12;
        int gegner;

        printf("OHNE RECHNEN GEGEN DIE GEGNER, Firmenwert im Mittel in 1000 Talern:\n"
               "eigener / stärkster Gegner, und wie oft man vorn liegt\n");
        for (gegner = 1; gegner < EB_MAX_FIRMEN; gegner++) {
            if ((argc <= 4 || atoi(argv[4]) == gegner)
                && !gegen_gegner(EINSTEIGER, gegner, partien < 1 ? 1 : partien)) {
                return 1;
            }
        }
        return 0;
    }
    s.daten.karte = karte == 0 ? &s.karte : NULL;
    printf("PROBESPIEL auf Karte %lu, %d Jahre, Beträge in Taler\n", (unsigned long)karte, jahre);
    for (weise = 0; weise < SPIELWEISEN; weise++) {
        if ((argc <= 4 || atoi(argv[4]) == weise) && !spielen(weise, karte, jahre)) {
            return 1;
        }
    }
    return 0;
}
