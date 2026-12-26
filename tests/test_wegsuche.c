/* Tests für die Wegsuche der Gegner */
#include <stdio.h>
#include <string.h>

#include "eb_bau.h"
#include "eb_pruefdaten.h"
#include "eb_wegsuche.h"
#include "pruefnetz.h"
#include "strecke.h"
#include "test_kern.h"

static eb_wegsuche suche;

static uint16_t ort(const eb_welt *w, uint16_t stadt)
{
    return eb_karte_feld(w->staedte[stadt].ort.x, w->staedte[stadt].ort.y);
}

static int weit(int a, int b)
{
    return a > b ? a - b : b - a;
}

/* Kosten auf dem gefundenen Weg, -1 = der Weg endet nicht am Ziel */
static int32_t weg_kosten(const eb_welt *w, uint16_t feld, uint16_t ziel, int klein)
{
    int32_t summe = 0;
    int i;

    for (i = 0; i < 1000 && feld != ziel; i++) {
        const uint8_t r = klein ? eb_wegsuche_richtung(&suche, feld) : eb_strecke_weiter[feld];

        if (r > 7) {
            return -1;
        }
        if (((w->karte.gleise[feld] >> r) & 1) == 0) {
            summe += eb_bau_gleiskosten(w, feld, r);
        }
        feld = eb_karte_nachbar(feld, r);
    }
    return feld == ziel ? summe : -1;
}

/* Gegen die große Wegsuche der Werkzeuge, die immer den günstigsten Weg findet */
static void test_guete(void)
{
    int gefunden = 1, nah = 1, guenstig = 1, abgelegen = 0;
    uint32_t karte;

    for (karte = 1; karte <= 8; karte++) {
        eb_welt *w = eb_welt_anlegen(&speicher_a, (uint32_t)sizeof(speicher_a), karte, &eb_pruefdaten);
        uint16_t a, b;

        for (a = 0; a < w->anzahl_staedte; a++) {
            uint16_t naechste = a;
            int bester = 1000;
            int32_t klein, gross;

            for (b = 0; b < w->anzahl_staedte; b++) {
                const int dx = weit(w->staedte[a].ort.x, w->staedte[b].ort.x);
                const int dy = weit(w->staedte[a].ort.y, w->staedte[b].ort.y);
                const int d = dx > dy ? dx : dy;

                if (a != b && d < bester) {
                    bester = d;
                    naechste = b;
                }
            }
            if (!eb_wegsuche_start(&suche, w, 0, ort(w, a), ort(w, naechste))) {
                abgelegen++;
                continue;
            }
            gefunden = gefunden && eb_wegsuche_weiter(&suche, w, 65535) == EB_SUCHE_FERTIG;
            klein = weg_kosten(w, ort(w, a), ort(w, naechste), 1);
            eb_strecke_suchen(w, ort(w, a), ort(w, naechste));
            gross = weg_kosten(w, ort(w, a), ort(w, naechste), 0);
            nah = nah && klein > 0;
            guenstig = guenstig && klein <= gross + gross / 20;
        }
    }
    /* Auf 200 Karten sind es 11 von 8000 Städten, die lassen Gegner aus */
    pruefe(abgelegen <= 3, "Wegsuche: die nächste Stadt liegt fast immer im Suchfenster");
    pruefe(gefunden && nah, "Wegsuche: findet immer einen Weg zur nächsten Stadt");
    pruefe(guenstig, "Wegsuche: höchstens 5 Prozent teurer als der günstigste Weg");
}

/* In Portionen kommt dasselbe heraus wie am Stück */
static void test_portionen(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, (uint32_t)sizeof(speicher_a), 1838, &eb_pruefdaten);
    static eb_wegsuche ganz;
    uint32_t felder;

    pruefe(pruefnetz_wege(w, &suche, &felder) == PRUEFNETZ_WEGE && felder == PRUEFNETZ_WEGE_FELDER,
           "Wegsuche: bekannte Wege auf der freien Karte");
    memset(&ganz, 0, sizeof(ganz));
    memset(&suche, 0, sizeof(suche));
    eb_wegsuche_start(&ganz, w, 0, eb_karte_feld(100, 80), eb_karte_feld(140, 110));
    eb_wegsuche_start(&suche, w, 0, eb_karte_feld(100, 80), eb_karte_feld(140, 110));
    eb_wegsuche_weiter(&ganz, w, 65535);
    while (eb_wegsuche_weiter(&suche, w, 3) == EB_SUCHE_LAEUFT) {
    }
    pruefe(ganz.zustand == EB_SUCHE_FERTIG && memcmp(&ganz, &suche, sizeof(suche)) == 0,
           "Wegsuche: in kleinen Portionen dasselbe Ergebnis");
}

static void test_grenzen(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, (uint32_t)sizeof(speicher_a), 1838, &eb_pruefdaten);
    const uint16_t a = eb_karte_feld(1, 1);
    const uint16_t b = eb_karte_feld(20, 1);

    pruefe(!eb_wegsuche_start(&suche, w, 0, eb_karte_feld(10, 10), eb_karte_feld(63, 10))
               && eb_wegsuche_weiter(&suche, w, 10) == EB_SUCHE_OHNE_WEG
               && eb_wegsuche_richtung(&suche, eb_karte_feld(10, 10)) > 7,
           "Wegsuche: zu weit wird abgelehnt");
    pruefe(!eb_wegsuche_start(&suche, w, 0, EB_KEIN_FELD, EB_KEIN_FELD),
           "Wegsuche: ein Feld außerhalb der Karte wird abgelehnt");
    pruefe(eb_wegsuche_start(&suche, w, 0, a, b)
               && eb_wegsuche_weiter(&suche, w, 65535) == EB_SUCHE_FERTIG
               && weg_kosten(w, a, b, 1) > 0,
           "Wegsuche: geht auch dicht am Kartenrand");
    pruefe(eb_wegsuche_start(&suche, w, 0, a, a)
               && eb_wegsuche_weiter(&suche, w, 10) == EB_SUCHE_FERTIG
               && eb_wegsuche_richtung(&suche, a) > 7,
           "Wegsuche: Start und Ziel gleich");
}

/* Fremdes Gleis: gerade hinüber, aber nie darauf entlang und nicht durch Bahnhöfe */
static void test_fremdes_gleis(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, (uint32_t)sizeof(speicher_a), 1838, &eb_pruefdaten);
    uint16_t feld = eb_karte_feld(35, 50);
    const uint16_t ziel = eb_karte_feld(52, 90);
    int hinueber = 0, gut = 1, i;
    uint8_t r = 0;

    w->datum.jahr = 1900; /* sonst gibt es die Lok noch nicht */
    pruefe(pruefnetz_bauen(w, 4), "Wegsuche: Prüfnetz steht");
    pruefe(eb_wegsuche_start(&suche, w, 3, feld, ziel)
               && eb_wegsuche_weiter(&suche, w, 65535) == EB_SUCHE_FERTIG,
           "Wegsuche: kommt durch das Netz einer anderen Firma");
    for (i = 0; i < 200 && feld != ziel; i++) {
        const uint8_t besitzer = eb_karte_besitzer(&w->karte, feld);

        if (besitzer == 0 || besitzer == 4) {
            r = eb_wegsuche_richtung(&suche, feld);
        } else {
            /* Richtung beibehalten */
            hinueber++;
            gut = gut && !eb_karte_halteplatz(&w->karte, feld)
                  && ((w->karte.gleise[feld] >> r) & 1) == 0;
        }
        if (r > 7) {
            break;
        }
        feld = eb_karte_nachbar(feld, r);
    }
    pruefe(feld == ziel && gut && hinueber == 3, "Wegsuche: überquert drei Strecken gerade");
    pruefe(!eb_wegsuche_start(&suche, w, 3, eb_karte_feld(35, 58), ziel),
           "Wegsuche: beginnt nicht auf fremdem Gleis");
}

void test_wegsuche(void)
{
    test_guete();
    test_portionen();
    test_grenzen();
    test_fremdes_gleis();
}
