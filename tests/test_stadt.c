/* Tests für Städte, Waren, Betriebe und Ladung */
#include <stdio.h>
#include <string.h>

#include "eb_pruefdaten.h"
#include "eb_bank.h"
#include "eb_stadt.h"
#include "eb_zug.h"
#include "pruefnetz.h"
#include "test_kern.h"

/* Nummern in tests/daten */
#define POST 0
#define KOHLE 2
#define EISENERZ 3
#define STAHL 4
#define ZECHE 0
#define HUETTE 4

static void jahre(eb_welt *w, int anzahl)
{
    uint32_t t;

    for (t = 0; t < (uint32_t)anzahl * EB_TICKS_PRO_JAHR; t++) {
        eb_welt_tick(w);
    }
}

/* Eine Stadt mit festen Werten, ohne Fuhrwerke wäre sie leer */
static void stadt_setzen(eb_stadt *s, uint8_t x, int32_t einwohner, uint16_t betriebe)
{
    memset(s, 0, sizeof(*s));
    s->ort.x = x;
    s->ort.y = 50;
    s->einwohner = einwohner;
    s->betriebe = betriebe;
}

static void test_preis(void)
{
    int gut = 1;
    uint32_t v;
    uint16_t davor = 60000;

    pruefe(eb_stadt_preis(250, 100, 100) == 250 && eb_stadt_preis(250, 0, 100) == 500
               && eb_stadt_preis(250, 300, 100) == 125 && eb_stadt_preis(250, 60000, 100) == 63
               && eb_stadt_preis(250, 50, 0) == 0,
           "Preis: ausgeglichen, leer, voll, übervoll, kein Bedarf");
    for (v = 0; v <= 60000; v += 7) {
        const uint16_t p = eb_stadt_preis(10000, (uint16_t)v, 60000);

        gut = gut && p <= davor && p >= 2500 && p <= 20000;
        davor = p;
    }
    pruefe(gut, "Preis: sinkt mit dem Vorrat, auch bei den größten Zahlen");
}

static void test_ohne_bahn(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    int je_art[EB_MAX_BETRIEBSARTEN] = {0};
    int wenigste = 1000;
    int schrumpft = 0;
    int gut = 1;
    uint16_t kleinster = 60000, groesster = 0;
    int32_t anfang[EB_MAX_STAEDTE];
    int i, k;

    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        anfang[i] = w->staedte[i].einwohner;
        for (k = 0; k < eb_pruefdaten.anzahl_betriebsarten; k++) {
            je_art[k] += (w->staedte[i].betriebe >> k) & 1;
        }
    }
    for (k = 0; k < eb_pruefdaten.anzahl_betriebsarten; k++) {
        wenigste = je_art[k] < wenigste ? je_art[k] : wenigste;
    }
    pruefe(wenigste >= 5, "Betriebe: jede Art mindestens fünfmal auf der Karte");

    jahre(w, 20);
    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        const eb_stadt *s = &w->staedte[i];
        const uint16_t p = s->preis[KOHLE];

        schrumpft += s->einwohner < anfang[i];
        gut = gut && s->einwohner > anfang[i] / 2;
        kleinster = p < kleinster ? p : kleinster;
        groesster = p > groesster ? p : groesster;
    }
    pruefe(schrumpft == EB_MAX_STAEDTE && gut, "Ohne Bahn: alle Städte schrumpfen langsam");
    pruefe(groesster > kleinster + 100, "Ohne Bahn: Kohle ist nicht überall gleich teuer");
}

static void test_ketten(void)
{
    static eb_spieldaten ohne_fuhrwerke;
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_stadt *s = &w->staedte[0];
    uint16_t stahl;
    int i;

    w->anzahl_staedte = 1;
    stadt_setzen(s, 10, 10000, 1U << HUETTE);
    /* Der erste Monat legt den Bedarf fest: 400 für die Hütte, 400 für 10000 Einwohner */
    for (i = 0; i < 120; i++) {
        eb_welt_tick(w);
    }
    pruefe(s->bedarf[KOHLE] == 800 && s->bedarf[EISENERZ] == 400 && s->bedarf[STAHL] == 0
               && s->angebot[POST] == 600,
           "Bedarf: Einwohner und Hütte zusammen, Post wartet auf den Zug");
    pruefe(eb_stadt_liefern(w, 0, STAHL, 100) == 0 && s->vorrat[STAHL] == 0,
           "Liefern: was niemand braucht, bleibt im Zug");

    s->vorrat[KOHLE] = 800;
    s->vorrat[EISENERZ] = 200;
    s->angebot[STAHL] = 0;
    for (i = 0; i < 120; i++) {
        eb_welt_tick(w);
    }
    stahl = s->angebot[STAHL];
    pruefe(stahl == 200, "Hütte: halbes Erz ergibt halbe Leistung, zwei Ladungen Stahl");
    s->vorrat[KOHLE] = 0;
    s->vorrat[EISENERZ] = 400;
    for (i = 0; i < 120; i++) {
        eb_welt_tick(w);
    }
    pruefe(s->angebot[STAHL] == stahl, "Hütte: ohne Kohle kein Stahl");

    /* Eine Zeche in derselben Stadt versorgt die Hütte ohne Bahn */
    stadt_setzen(s, 10, 10000, (1U << HUETTE) | (1U << ZECHE));
    /* Fuhrwerke brächten zufällig mehr oder weniger dazu */
    ohne_fuhrwerke = eb_pruefdaten;
    ohne_fuhrwerke.fuhrwerke = 0;
    w->daten = &ohne_fuhrwerke;
    s->vorrat[EISENERZ] = 10000;
    jahre(w, 1);
    w->daten = &eb_pruefdaten;
    pruefe(s->angebot[KOHLE] == 600 && s->angebot[STAHL] > 0,
           "Eigene Kohle: die Stadt verbraucht sie, es sammelt sich nichts an");
    stadt_setzen(s, 10, 1000, 1U << ZECHE);
    jahre(w, 5);
    /* Ein Viertel von 250 Talern, je nach Konjunktur */
    pruefe(s->preis[KOHLE] == (250 * eb_bank_preise(w) / 100 + 3) / 4,
           "Zeche: volles Lager macht Kohle hier billig");
    pruefe(s->angebot[KOHLE] >= 1800 - 100 && s->angebot[KOHLE] <= 2400,
           "Zeche: bei vollem Lager ruht die Arbeit");
}

/* Zeche in Stadt 0, Hütte in Stadt 1, dazwischen 40 Felder */
static void test_ladung(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_befehl b = {0};
    eb_zug *zug = &w->zuege[0];
    uint16_t angebot, vorrat, preis;
    int32_t gross;
    int i;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 2;
    stadt_setzen(&w->staedte[0], 10, 5000, 1U << ZECHE);
    stadt_setzen(&w->staedte[1], 50, 5000, 1U << HUETTE);
    for (i = 0; i < 240; i++) {
        eb_welt_tick(w);
    }
    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 6, 50, 2, 46);
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, 13, 50, 0, 0);
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, 50, 50, 0, 0);
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, 6, 50, 0, 0);
    pruefe(w->bahnhoefe[0].stadt == 0 && w->bahnhoefe[1].stadt == 1
               && w->bahnhoefe[2].stadt == EB_KEINE_STADT,
           "Einzugsgebiet: drei Felder Abstand zählen, vier nicht mehr");

    b.tick = w->tick;
    b.x = 13;
    b.y = 50;
    b.art = EB_BEFEHL_ZUG_KAUFEN;
    eb_welt_befehl(w, &b);
    b.art = EB_BEFEHL_ZUG_WAGEN;
    b.anzahl = 3;
    b.liste[0] = KOHLE;
    b.liste[1] = KOHLE;
    b.liste[2] = POST;
    eb_welt_befehl(w, &b);
    angebot = w->staedte[0].angebot[KOHLE];
    b.art = EB_BEFEHL_ZUG_FAHRPLAN;
    b.anzahl = 2;
    b.liste[0] = 1;
    b.liste[1] = 0;
    eb_welt_befehl(w, &b);
    pruefe(zug->ladung[0] == 100 && zug->ladung[1] == 100 && zug->ladung[2] == 100
               && zug->last == 38 && w->staedte[0].angebot[KOHLE] == angebot - 200,
           "Laden: zwei Wagen Kohle, ein Wagen Post, 38 Tonnen");

    vorrat = preis = 0;
    for (i = 0; i < 400 && zug->zustand != EB_ZUG_HAELT; i++) {
        vorrat = w->staedte[1].vorrat[KOHLE];
        preis = w->staedte[1].preis[KOHLE];
        eb_welt_tick(w);
    }
    pruefe(zug->ladung[0] == 0 && zug->ladung[2] == 0 && w->staedte[1].vorrat[KOHLE] == vorrat + 200
               && w->staedte[1].preis[KOHLE] < preis,
           "Liefern: Kohle ist im Vorrat, der Preis sinkt");
    for (i = 0; i < 20 && zug->zustand == EB_ZUG_HAELT; i++) {
        eb_welt_tick(w);
    }
    pruefe(zug->ladung[0] == 0 && zug->ladung[2] == 100 && zug->herkunft[2] == 1,
           "Rückweg: keine Kohle, aber Post aus der anderen Stadt");

    gross = w->staedte[1].einwohner;
    jahre(w, 10);
    pruefe(w->staedte[1].angebot[STAHL] > 0 && w->staedte[1].ohne_zug < 12
               && w->staedte[1].einwohner >= gross,
           "Angebunden: die Stadt schrumpft nicht, die Hütte stellt Stahl her");
}

static void test_wachstum(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_stadt *s = &w->staedte[0];
    int32_t t;
    uint8_t i;

    w->anzahl_staedte = 1;
    stadt_setzen(s, 10, 10000, 0);
    for (t = 0; t < 14400; t++) {
        if (t % 120 == 0) {
            for (i = 0; i < EB_MAX_WAREN; i++) {
                s->vorrat[i] = 60000;
            }
        }
        eb_welt_tick(w);
    }
    /* 0,25 Prozent im Monat über 120 Monate: 1,0025 hoch 120 = 1,349 */
    pruefe(s->einwohner > 13350 && s->einwohner < 13600 && s->versorgung == 100,
           "Wachstum: voll versorgt in zehn Jahren um gut ein Drittel");

    /* Größte Stadt mit allen Betrieben: Zahlen bleiben im Rahmen */
    stadt_setzen(s, 10, 499990, 0xFF);
    for (t = 0; t < 1440; t++) {
        for (i = 0; i < EB_MAX_WAREN; i++) {
            s->vorrat[i] = 60000;
        }
        eb_welt_tick(w);
    }
    pruefe(s->einwohner == 500000 && s->bedarf[POST] == 30000 && s->angebot[1] == 60000,
           "Wachstum: bei 500000 Einwohnern ist Schluss, Lager laufen nicht über");
}

void test_stadt(void)
{
    test_preis();
    test_ohne_bahn();
    test_ketten();
    test_ladung();
    test_wachstum();
}
