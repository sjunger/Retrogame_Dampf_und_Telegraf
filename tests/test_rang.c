/* Tests für die Rangliste, den Verlauf der Firmenwerte und den Zieltag */
#include <stdio.h>
#include <string.h>

#include "eb_pruefdaten.h"
#include "eb_rang.h"
#include "eb_stand.h"
#include "pruefnetz.h"
#include "test_kern.h"

static uint8_t datei[200000];
static uint32_t laenge, stelle;

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t n)
{
    (void)wo;
    memcpy(datei + laenge, daten, n);
    laenge += n;
    return 1;
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t n)
{
    (void)wo;
    n = n > laenge - stelle ? (uint16_t)(laenge - stelle) : n;
    memcpy(daten, datei + stelle, n);
    stelle += n;
    return n;
}

/* Drei Firmen ohne Computer, sie tun nichts. Firma 3 gibt es nicht. */
static eb_welt *drei(eb_welt *speicher)
{
    eb_welt *w = eb_welt_anlegen(speicher, (uint32_t)sizeof(*speicher), 7, &eb_pruefdaten);
    eb_befehl b = {0};

    b.art = EB_BEFEHL_GRUENDEN;
    for (b.firma = 0; b.firma < 3; b.firma++) {
        (void)eb_welt_befehl(w, &b);
    }
    return w;
}

static void bis_neujahr(eb_welt *w, uint16_t jahr)
{
    while (w->datum.jahr < jahr) {
        eb_welt_tick(w);
    }
}

void test_rang(void)
{
    static eb_welt speicher, zweite;
    const uint16_t start = eb_pruefdaten.startjahr;
    const uint16_t ziel = eb_pruefdaten.zieljahr;
    const uint16_t dauer = (uint16_t)(ziel - start);
    eb_welt *w = drei(&speicher);
    uint32_t summe;
    int i;

    pruefe(w->verlauf[0][0] == eb_pruefdaten.startkapital / 1000 && w->verlauf[3][0] == 0
               && eb_rang_jahre(w) == 1,
           "Rang: der Verlauf beginnt mit dem Startkapital");
    pruefe(eb_rang_anzahl(w) == 3 && eb_rang_platz(w, 0) == 1 && eb_rang_platz(w, 2) == 1
               && eb_rang_platz(w, 3) == 0,
           "Rang: gleicher Wert, gleicher Platz, ohne Firma kein Platz");
    w->firmen[0].kasse = 500000;
    w->firmen[1].kasse = 900000;
    w->firmen[2].kasse = 700000;
    bis_neujahr(w, (uint16_t)(start + 1));
    pruefe(eb_rang_platz(w, 1) == 1 && eb_rang_platz(w, 2) == 2 && eb_rang_platz(w, 0) == 3,
           "Rang: Plätze nach dem Firmenwert");
    pruefe(w->verlauf[0][1] == 500 && w->verlauf[1][1] == 900 && w->verlauf[2][1] == 700,
           "Rang: Neujahr trägt die Werte ein");
    pruefe(w->firmen[1].platz == 0, "Rang: vor dem Zieljahr steht nichts fest");

    bis_neujahr(w, (uint16_t)(ziel - 1));
    i = 1;
    w->firmen[0].kasse = 2000000;
    w->firmen[2].kasse = -40000;
    while (w->datum.jahr < ziel) {
        i = w->firmen[0].platz;
        eb_welt_tick(w);
    }
    pruefe(i == 0 && w->firmen[0].platz == 1 && w->firmen[1].platz == 2 && w->firmen[2].platz == 3
               && w->firmen[3].platz == 0,
           "Rang: am 1. Januar des Zieljahrs steht das Ergebnis fest");
    pruefe(w->verlauf[2][dauer] < 0, "Rang: Schulden stehen im Verlauf");

    laenge = stelle = 0;
    memset(&zweite, 0xAA, sizeof(zweite));
    summe = eb_welt_pruefsumme(w);
    pruefe(eb_stand_speichern(w, schreiben, NULL) == EB_STAND_OK
               && eb_stand_laden(&zweite, &eb_pruefdaten, lesen, NULL) == EB_STAND_OK
               && eb_welt_pruefsumme(&zweite) == summe
               && memcmp(zweite.verlauf, w->verlauf, sizeof(w->verlauf)) == 0
               && zweite.firmen[2].platz == 3,
           "Rang: Speichern behält Verlauf und Ergebnis");
    w->firmen[1].platz = 0;
    pruefe(eb_welt_pruefsumme(w) != summe, "Rang: das Ergebnis gehört zur Prüfsumme");
    w->firmen[1].platz = 2;
    w->verlauf[1][3]++;
    pruefe(eb_welt_pruefsumme(w) != summe, "Rang: der Verlauf auch");

    w->firmen[1].kasse = 100000000;
    bis_neujahr(w, (uint16_t)(ziel + 1));
    pruefe(eb_rang_platz(w, 1) == 1 && w->firmen[1].platz == 2 && w->firmen[0].platz == 1,
           "Rang: danach geht es weiter, das Ergebnis bleibt");
    pruefe(w->verlauf[1][dauer + 1] == 32000, "Rang: sehr hohe Werte sind begrenzt");

    /* Länger, als der Verlauf reicht */
    w = drei(&speicher);
    w->datum.jahr = (uint16_t)(start + EB_MAX_VERLAUF - 2);
    for (i = 0; i < 3 * (int)EB_TICKS_PRO_JAHR; i++) {
        eb_welt_tick(w);
    }
    pruefe(w->verlauf[0][EB_MAX_VERLAUF - 1] > 0 && w->verlauf[3][0] == 0
               && eb_rang_jahre(w) == EB_MAX_VERLAUF,
           "Rang: nach 80 Jahren wird nichts mehr eingetragen");
}
