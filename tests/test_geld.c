/* Tests für Erlöse, Unterhalt, Alterung und Jahresabschluss */
#include <stdio.h>
#include <string.h>

#include "eb_geld.h"
#include "eb_pruefdaten.h"
#include "pruefnetz.h"
#include "test_kern.h"

#define POST 0
#define KOHLE 2

static void ticks(eb_welt *w, uint32_t anzahl)
{
    for (; anzahl > 0; anzahl--) {
        eb_welt_tick(w);
    }
}

static int32_t summe(const int32_t *posten)
{
    int32_t s = 0;
    int i;

    for (i = 0; i < EB_POSTEN; i++) {
        s += posten[i];
    }
    return s;
}

static void test_erloes(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    int gut = 1;
    int32_t davor = 1000000;
    uint16_t t;

    memset(&w->staedte[0].ort, 0, sizeof(w->staedte[0].ort));
    w->staedte[1].ort.x = 40;
    w->staedte[1].ort.y = 0;
    w->staedte[2].ort.x = 20;
    w->staedte[2].ort.y = 0;
    w->staedte[3].ort.x = 200;
    w->staedte[3].ort.y = 150;
    w->staedte[4].ort.x = 32;
    w->staedte[4].ort.y = 32;
    pruefe(eb_geld_erloes(w, KOHLE, 100, 0, 1, 30, 250) == 250
               && eb_geld_erloes(w, KOHLE, 50, 0, 1, 30, 250) == 125,
           "Erlös: 40 Felder, voller Preis, halbe Ladung halber Erlös");
    pruefe(eb_geld_erloes(w, KOHLE, 100, 0, 2, 0, 250) == 125
               && eb_geld_erloes(w, KOHLE, 100, 0, 3, 0, 250) == 500
               && eb_geld_erloes(w, KOHLE, 100, 0, 4, 0, 100) == 110,
           "Erlös: kurz bringt weniger, weit höchstens das Doppelte, schräg zählt mehr");
    pruefe(eb_geld_erloes(w, POST, 100, 0, 1, 10, 900) == 720
               && eb_geld_erloes(w, POST, 100, 0, 1, 50, 900) == 0
               && eb_geld_erloes(w, POST, 100, 0, 1, 60000, 900) == 0,
           "Erlös: Post verliert 20 Prozent in zehn Tagen und nie mehr als alles");
    for (t = 0; t < 200; t++) {
        const int32_t e = eb_geld_erloes(w, POST, 100, 0, 3, t, 20000);

        gut = gut && e <= davor && e >= 0;
        davor = e;
    }
    pruefe(gut, "Erlös: fällt mit jedem Tag");
}

static void test_alterung(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_zug z;

    /* test_a: 600 Taler Unterhalt, 15 Jahre, 8000 Taler, dazu zwei Kohlewagen */
    memset(&z, 0, sizeof(z));
    z.kaufjahr = 1838;
    z.anzahl_wagen = 2;
    z.wagen[0] = z.wagen[1] = KOHLE;
    pruefe(eb_geld_zugunterhalt(w, &z) == 700 && eb_geld_zugwert(w, &z) == 4400,
           "Neuer Zug: 700 Taler Unterhalt, Verkauf 4400");
    w->datum.jahr = 1853;
    pruefe(eb_geld_zugunterhalt(w, &z) == 1300 && eb_geld_zugwert(w, &z) == 400,
           "Nach 15 Jahren: Unterhalt der Lok verdoppelt, nur die Wagen sind noch etwas wert");
    w->datum.jahr = 1857;
    pruefe(eb_geld_zugunterhalt(w, &z) == 2500, "Vier Jahre darüber: das Vierfache");
    w->datum.jahr = 1914;
    pruefe(eb_geld_zugunterhalt(w, &z) == 6100, "Uralt: höchstens das Zehnfache");
}

static void test_unterhalt(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_firma *f = &w->firmen[0];
    eb_befehl b = {0};
    int32_t kasse;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 0;
    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    kasse = f->kasse;
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 10, 50, 2, 41);
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, 10, 50, 0, 0);
    b.art = EB_BEFEHL_ZUG_KAUFEN;
    b.x = 10;
    b.y = 50;
    eb_welt_befehl(w, &b);
    pruefe(f->dieses_jahr[EB_POSTEN_BAU] == -21400 && f->dieses_jahr[EB_POSTEN_FAHRZEUGE] == -8000
               && f->kasse == kasse - 29400,
           "Buchen: Bau und Fahrzeuge getrennt");
    ticks(w, 1440);
    /* 41 Gleise je 10 und ein Bahnhof zu 300 */
    pruefe(f->letztes_jahr[EB_POSTEN_STRECKE] == -710 && f->letztes_jahr[EB_POSTEN_ZUEGE] == -600
               && f->letztes_jahr[EB_POSTEN_BAU] == -21400 && summe(f->dieses_jahr) == 0
               && f->kasse == kasse - 30710,
           "Jahresabschluss: zwölf Monate ergeben genau den Jahresunterhalt");
    pruefe(w->zuege[0].gewinn_vorjahr == -600 && w->zuege[0].kosten == 0,
           "Zug: der Verlust steht im Vorjahr");

    f->kasse = -12000;
    ticks(w, 1440);
    pruefe(f->letztes_jahr[EB_POSTEN_ZINSEN] < -1200 && f->letztes_jahr[EB_POSTEN_ZINSEN] > -1400,
           "Schulden: zehn Prozent Zinsen im Jahr, mit Zinseszins");
    b.tick = w->tick;
    pruefe(eb_welt_befehl(w, &b) == EB_ZU_WENIG_GELD, "Schulden: nichts Neues zu kaufen");

    f->kasse = -1999999999;
    ticks(w, 2880);
    pruefe(f->kasse == -2000000000, "Schulden: laufen auch nach unten nicht über");
    f->kasse = 1999999999;
    eb_geld_buchen(f, EB_POSTEN_ERLOES, 20000);
    pruefe(f->kasse == 2000000000, "Reichtum: läuft nicht über");
}

static void test_pleite(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_firma *f = &w->firmen[1];
    eb_befehl b = {0};
    int32_t kosten;

    pruefnetz_befehl(w, 1, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    f->kasse = -1;
    ticks(w, 1439);
    pruefe(f->minusjahre == 0, "Pleite: Schulden unter dem Jahr zählen nicht");
    ticks(w, 1);
    pruefe(f->minusjahre == 1, "Pleite: der erste Abschluss im Minus ist eine Warnung");
    b.firma = 1;
    b.art = EB_BEFEHL_ZUG_VERKAUFEN;
    b.tick = w->tick;
    pruefe(eb_welt_befehl(w, &b) == EB_KEIN_ZUG, "Pleite: nach der Warnung geht noch alles");
    f->kasse = 0;
    ticks(w, 1440);
    pruefe(f->minusjahre == 0, "Pleite: ein Abschluss ohne Schulden löscht die Warnung");
    f->kasse = -500;
    ticks(w, 1440);
    pruefe(f->minusjahre == 1, "Pleite: danach zählt es von vorn");
    ticks(w, 1440);
    b.tick = w->tick;
    pruefe(f->minusjahre == EB_PLEITE_JAHRE && eb_welt_befehl(w, &b) == EB_PLEITE
               && eb_welt_vorschau(w, &b, &kosten) == EB_PLEITE && kosten == 0,
           "Pleite: beim zweiten Abschluss in Folge, Befehle werden abgelehnt");
    f->kasse = 1000000;
    ticks(w, 1440);
    pruefe(f->minusjahre == EB_PLEITE_JAHRE, "Pleite: ist endgültig");
    pruefe(w->firmen[0].minusjahre == 0, "Pleite: andere Firmen sind nicht betroffen");
}

/* Bei vollem Betrieb muss jeder Taler in einem Posten stehen */
static void test_bilanz(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    int gut = 1;
    int zuege = 1;
    int erloese = 1;
    int j, i;

    pruefe(pruefnetz_bauen(w, 0), "Bilanz: Prüfnetz gebaut");
    ticks(w, 1440);
    for (j = 0; j < 20; j++) {
        int32_t vorher[EB_MAX_FIRMEN];

        for (i = 0; i < EB_MAX_FIRMEN; i++) {
            /* Was im ersten Tick des Jahres schon gebucht ist, gehört zum neuen Jahr */
            vorher[i] = w->firmen[i].kasse - summe(w->firmen[i].dieses_jahr);
        }
        ticks(w, 1440);
        for (i = 0; i < EB_MAX_FIRMEN; i++) {
            const eb_firma *f = &w->firmen[i];
            int32_t gewinn = 0;
            int k;

            for (k = 0; k < EB_MAX_ZUEGE; k++) {
                gewinn += w->zuege[k].besitzer == i + 1 ? w->zuege[k].gewinn_vorjahr : 0;
            }
            gut = gut && f->kasse - summe(f->dieses_jahr) - vorher[i] == summe(f->letztes_jahr);
            zuege = zuege
                    && gewinn == f->letztes_jahr[EB_POSTEN_ERLOES] + f->letztes_jahr[EB_POSTEN_ZUEGE];
            erloese = erloese && f->letztes_jahr[EB_POSTEN_ERLOES] > 0;
        }
    }
    pruefe(gut, "Bilanz: Kasse ändert sich genau um die Summe der Posten (20 Jahre)");
    pruefe(zuege, "Bilanz: Gewinne der Züge ergeben Erlöse minus Zugunterhalt");
    pruefe(erloese, "Bilanz: jede Firma nimmt jedes Jahr etwas ein");
}

void test_geld(void)
{
    test_erloes();
    test_alterung();
    test_unterhalt();
    test_pleite();
    test_bilanz();
}
