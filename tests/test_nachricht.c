/* Tests für den Kenntnisstand: Preise per Zug und Postkutsche */
#include <stdio.h>
#include <string.h>

#include "eb_geld.h"
#include "eb_nachricht.h"
#include "eb_pruefdaten.h"
#include "eb_stadt.h"
#include "pruefnetz.h"
#include "test_kern.h"

static void tage(eb_welt *w, int anzahl)
{
    for (anzahl *= EB_TICKS_PRO_TAG; anzahl > 0; anzahl--) {
        eb_welt_tick(w);
    }
}

/* Weiß die Firma genau, was an diesem Tag galt? */
static int gleich(const eb_welt *w, uint8_t firma, uint8_t stadt, const uint16_t *preis)
{
    uint8_t i;

    for (i = 0; i < w->daten->anzahl_waren; i++) {
        if (eb_nachricht_preis(w, firma, stadt, i) != preis[i]) {
            return 0;
        }
    }
    return 1;
}

static uint16_t weg(const eb_welt *w, uint8_t stadt, uint8_t bahnhof)
{
    eb_ort ort;

    ort.x = (uint8_t)(w->bahnhoefe[bahnhof].feld & 255);
    ort.y = (uint8_t)(w->bahnhoefe[bahnhof].feld >> 8);
    return eb_geld_entfernung(&w->staedte[stadt].ort, &ort);
}

/* Legt ein kurzes Gleis neben die Stadt und einen Bahnhof darauf */
static int bahnhof_bei(eb_welt *w, uint8_t stadt)
{
    const eb_ort o = w->staedte[stadt].ort;

    return pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, o.x, (uint8_t)(o.y + 1), 2, 1) == EB_OK
           && pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, o.x, (uint8_t)(o.y + 1), 0, 0) == EB_OK;
}

/* Innere Stadt, mit genug Abstand zum Rand */
static uint8_t stadt_ab(const eb_welt *w, uint8_t i)
{
    while (w->staedte[i].ort.x < 10 || w->staedte[i].ort.x > 240 || w->staedte[i].ort.y < 10
           || w->staedte[i].ort.y > 180) {
        i++;
    }
    return i;
}

static void test_kutsche(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    uint16_t preis[EB_MAX_WAREN];
    uint8_t a, b, i;
    uint16_t d;
    uint32_t summe;
    int gut = 1;
    int t;

    tage(w, 50);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    for (i = 0; i < w->anzahl_staedte; i++) {
        gut = gut && gleich(w, 0, i, w->staedte[i].preis) && eb_nachricht_alter(w, 0, i) == 0;
    }
    pruefe(gut, "Nachricht: zur Gründung sind alle Preise bekannt");
    tage(w, 70);
    pruefe(eb_nachricht_alter(w, 0, 0) == 70, "Nachricht: ohne Bahnhof kommt nichts Neues");

    a = stadt_ab(w, 0);
    b = stadt_ab(w, (uint8_t)(a + 1));
    w->firmen[0].kasse = 1000000;
    summe = eb_welt_pruefsumme(w);
    gut = bahnhof_bei(w, a);
    pruefe(gut && w->kutsche_tage[0][a] == weg(w, a, 0) && w->kutsche_tage[0][b] == weg(w, b, 0),
           "Postkutsche: ein Tag je Feld bis zum einzigen Bahnhof, auch aus derselben Stadt");
    pruefnetz_befehl(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0);
    pruefe(w->kutsche_tage[0][a] == 0 && w->kutsche_tage[0][b] == 0
               && eb_welt_pruefsumme(w) != summe,
           "Postkutsche: Rückgängig nimmt auch den Weg der Kutsche zurück");

    gut = pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, w->staedte[a].ort.x,
                           (uint8_t)(w->staedte[a].ort.y + 1), 0, 0) == EB_OK;
    d = w->kutsche_tage[0][b];
    while (!w->kutsche[0][b].unterwegs) {
        eb_welt_tick(w);
    }
    memcpy(preis, w->kutsche[0][b].nachricht.preis, sizeof(preis));
    pruefe(gut && memcmp(preis, w->staedte[b].preis, sizeof(preis)) == 0,
           "Postkutsche: nimmt die Preise bei der Abfahrt mit");
    t = eb_nachricht_alter(w, 0, b);
    tage(w, d - 1);
    gut = eb_nachricht_alter(w, 0, b) == t + d - 1;
    tage(w, 1);
    pruefe(gut && eb_nachricht_alter(w, 0, b) == d && gleich(w, 0, b, preis),
           "Postkutsche: kommt nach der Fahrzeit an, die Preise sind so alt wie die Fahrt");
    gut = 1;
    for (t = 0; t < 400; t++) {
        const uint16_t alt = eb_nachricht_alter(w, 0, b);

        gut = gut && alt >= d && alt < 2 * d;
        tage(w, 1);
    }
    pruefe(gut, "Postkutsche: danach zwischen einer und zwei Fahrzeiten alt");

    /* Zweiter Bahnhof: Der eigene Bahnhof der Stadt zählt nicht mehr */
    gut = bahnhof_bei(w, b);
    pruefe(gut && w->bahnhoefe[1].stadt == b && w->kutsche_tage[0][b] == weg(w, b, 0)
               && w->kutsche_tage[0][a] == weg(w, a, 1),
           "Postkutsche: mit zwei Bahnhöfen zählt der in der anderen Stadt");
    pruefe(w->kutsche_tage[1][a] == 0 && !w->kutsche[1][a].unterwegs,
           "Postkutsche: andere Firmen haben nichts davon");
    gut = 1;
    for (i = 0; i < w->anzahl_staedte; i++) {
        const uint16_t eins = weg(w, i, 0), zwei = weg(w, i, 1);

        gut = gut && (i == a || i == b || w->kutsche_tage[0][i] == (eins < zwei ? eins : zwei));
    }
    pruefe(gut, "Postkutsche: sonst der nächste Bahnhof");

    /* Eine Stadt weit weg bekommt einen nahen Bahnhof: nicht erst auf die
       alte Kutsche warten */
    tage(w, 1);
    gut = 1;
    for (i = 0; i < w->anzahl_staedte; i++) {
        gut = gut && w->kutsche[0][i].unterwegs
              && (uint16_t)(w->ankunft[0][i] - eb_welt_heute(w)) <= w->kutsche_tage[0][i];
    }
    pruefe(gut, "Postkutsche: ein näherer Bahnhof beschleunigt sofort");
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, w->staedte[a].ort.x,
                     (uint8_t)(w->staedte[a].ort.y + 1), 0, 0);
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, w->staedte[b].ort.x,
                     (uint8_t)(w->staedte[b].ort.y + 1), 0, 0);
    tage(w, 600);
    pruefe(eb_nachricht_alter(w, 0, b) >= 600 && !w->kutsche[0][b].unterwegs,
           "Postkutsche: ohne Bahnhof kommt die letzte noch an, dann ist Schluss");
}

static void test_zugnachricht(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    eb_zug zug;
    eb_zug *z = &zug;
    uint16_t preis[EB_MAX_WAREN];

    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    tage(w, 100);
    *z = w->zuege[0];
    z->besitzer = 1;
    eb_nachricht_abliefern(w, z, 1);
    pruefe(eb_nachricht_alter(w, 0, 0) == 100, "Zug: ohne Nachricht an Bord ändert sich nichts");
    eb_nachricht_mitnehmen(w, z, 0);
    memcpy(preis, w->staedte[0].preis, sizeof(preis));
    tage(w, 9);
    eb_nachricht_abliefern(w, z, 0);
    pruefe(eb_nachricht_alter(w, 0, 0) == 109 && z->nachricht_stadt == 0,
           "Zug: in derselben Stadt bleibt die Nachricht an Bord");
    tage(w, 1);
    w->staedte[0].preis[0] = (uint16_t)(preis[0] + 1);
    eb_nachricht_abliefern(w, z, 1);
    pruefe(eb_nachricht_alter(w, 0, 0) == 10 && gleich(w, 0, 0, preis)
               && z->nachricht_stadt == EB_KEINE_STADT,
           "Zug: bringt die Preise vom Tag der Abfahrt in die nächste Stadt");
    eb_nachricht_mitnehmen(w, z, 0);
    z->nachricht.tag = (uint16_t)(eb_welt_heute(w) - 11);
    z->nachricht.preis[0] = 9999;
    eb_nachricht_abliefern(w, z, EB_KEINE_STADT);
    pruefe(eb_nachricht_alter(w, 0, 0) == 10 && gleich(w, 0, 0, preis),
           "Zug: eine ältere Nachricht ersetzt keine neuere");
}

/* Im vollen Betrieb: Züge halten die Preise frischer als die Kutsche allein */
static void test_betrieb(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    uint8_t f, i;
    long summe = 0;
    int staedte = 0, alt = 0, besser = 0;

    pruefnetz_bauen(w, 0);
    tage(w, 1000);
    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        for (i = 0; i < w->anzahl_staedte; i++) {
            const uint16_t a = eb_nachricht_alter(w, f, i);

            staedte++;
            summe += a;
            alt += a > 2 * w->kutsche_tage[f][i];
            besser += a < w->kutsche_tage[f][i];
        }
    }
    pruefe(alt == 0 && besser > 0, "Betrieb: nie älter als zwei Kutschfahrten, mit Zügen jünger");
    printf("   (im Mittel %ld Tage alt, %d von %d per Zug)\n", summe / staedte, besser, staedte);
}

void test_nachricht(void)
{
    test_kutsche();
    test_zugnachricht();
    test_betrieb();
}
