/* Tests für das Szenario: Aufgaben, Etappen und Ereignisse */
#include <string.h>

#include "eb_bank.h"
#include "eb_pruefdaten.h"
#include "eb_rang.h"
#include "eb_stand.h"
#include "eb_szenario.h"
#include "eb_standarddaten.h"
#include "test_kern.h"

#define AUFGABEN 5

/* Kurze Etappen, eine Aufgabe von jeder Art */
static const eb_aufgabe aufgaben[AUFGABEN] = {
    {1, EB_AUFGABE_VERBINDEN, 0, 10, 0, 1}, {2, EB_AUFGABE_STAEDTE, 0, 5, 0, 0},
    {2, EB_AUFGABE_TELEGRAF, 1, 7, 0, 0},   {3000000, EB_AUFGABE_WERT, 1, 8, 0, 0},
    {1, EB_AUFGABE_ERSTER, 2, 20, 0, 0},
};
static const eb_ereignis ereignisse[3] = {
    {1839, 1841, 4, 255, 0}, {1840, 1840, EB_KEINE_VORGABE, 2, 0}, {1842, 1845, 0, 255, 0},
};
static const eb_szenario kurz = {aufgaben, ereignisse, {1840, 1842, 1844}, AUFGABEN, 3};
static eb_spieldaten daten;
static eb_welt speicher, zweite;
static uint8_t datei[200000];
static uint32_t laenge, stelle;

static uint8_t schreiben(void *wo, const uint8_t *d, uint16_t n)
{
    (void)wo;
    memcpy(datei + laenge, d, n);
    laenge += n;
    return 1;
}

static uint16_t lesen(void *wo, uint8_t *d, uint16_t n)
{
    (void)wo;
    n = n > laenge - stelle ? (uint16_t)(laenge - stelle) : n;
    memcpy(d, datei + stelle, n);
    stelle += n;
    return n;
}

static uint8_t tue(eb_welt *w, uint8_t art, uint8_t firma, uint16_t feld, uint8_t richtung,
                   uint8_t stuecke)
{
    eb_befehl b = {0};

    b.tick = w->tick;
    b.art = art;
    b.firma = firma;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    b.richtung = richtung;
    b.laenge = stuecke;
    return eb_welt_befehl(w, &b);
}

/* Ebene mit den Städten 0 und 1 zwanzig Felder nebeneinander, zwei Firmen */
static eb_welt *beginnen(uint8_t szenario)
{
    eb_welt *w = eb_welt_anlegen(&speicher, sizeof(speicher), 5, &daten);
    uint8_t i;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    for (i = 0; i < w->anzahl_staedte; i++) {
        w->staedte[i].ort.x = (uint8_t)(10 + 20 * (i % 10));
        w->staedte[i].ort.y = (uint8_t)(20 + 30 * (i / 10));
    }
    (void)tue(w, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    (void)tue(w, EB_BEFEHL_GRUENDEN, 1, 0, 0, 0);
    if (szenario) {
        pruefe(tue(w, EB_BEFEHL_SZENARIO, 0, 0, 0, 0) == EB_OK, "Szenario: beginnt");
    }
    return w;
}

static void bis(eb_welt *w, uint16_t jahr)
{
    while (w->datum.jahr < jahr) {
        eb_welt_tick(w);
    }
}

static void monat(eb_welt *w)
{
    int i;

    for (i = 0; i < EB_TAGE_PRO_MONAT * EB_TICKS_PRO_TAG; i++) {
        eb_welt_tick(w);
    }
}

static void test_aufgaben(void)
{
    eb_welt *w = beginnen(1);
    const uint16_t a = eb_karte_feld(10, 21), b = eb_karte_feld(30, 21);
    uint32_t summe;

    pruefe(tue(w, EB_BEFEHL_SZENARIO, 0, 0, 0, 0) == EB_NICHTS_ZU_TUN, "Szenario: nur einmal");
    pruefe(eb_szenario_zieljahr(w) == 1844 && eb_szenario_punkte_alle(&kurz) == 50,
           "Szenario: Zieltag und Punkte");
    w->firmen[0].kasse = 200000;
    w->firmen[1].kasse = 250000;
    (void)tue(w, EB_BEFEHL_GLEIS, 0, a, 2, 9);
    (void)tue(w, EB_BEFEHL_GLEIS, 0, eb_karte_feld(20, 21), 2, 10);
    (void)tue(w, EB_BEFEHL_BAHNHOF, 0, a, 0, 0);
    pruefe(tue(w, EB_BEFEHL_BAHNHOF, 0, b, 0, 0) == EB_OK, "Szenario: zwei Bahnhöfe");
    pruefe(eb_szenario_stand(w, 0) == 0 && eb_szenario_stand(w, 1) == 2,
           "Szenario: eine Lücke im Gleis verbindet nicht");
    monat(w);
    pruefe(w->aufgaben[0] == EB_AUFGABE_OFFEN && w->aufgaben[1] == EB_AUFGABE_ERLEDIGT,
           "Szenario: die Städte sind angeschlossen");
    pruefe(tue(w, EB_BEFEHL_GLEIS, 0, eb_karte_feld(19, 21), 2, 1) == EB_OK
               && eb_szenario_stand(w, 0) == 1 && eb_szenario_punkte(w) == 5,
           "Szenario: Lücke geschlossen, gezählt wird erst im nächsten Monat");
    monat(w);
    pruefe(eb_szenario_punkte(w) == 15, "Szenario: verbunden");
    (void)tue(w, EB_BEFEHL_BAHNHOF_ABRISS, 0, b, 0, 0);
    monat(w);
    pruefe(eb_szenario_punkte(w) == 15, "Szenario: Erledigt bleibt erledigt");
    pruefe(w->aufgaben[4] == EB_AUFGABE_OFFEN && eb_szenario_etappenende(w) == 0,
           "Szenario: Der Erste steht erst am Ende fest");

    bis(w, 1842);
    pruefe(eb_szenario_etappenende(w) && w->aufgaben[2] == EB_AUFGABE_VERPASST
               && w->aufgaben[3] == EB_AUFGABE_VERPASST && w->aufgaben[4] == EB_AUFGABE_OFFEN,
           "Szenario: Was am Ende der Etappe fehlt, ist verpasst");
    w->firmen[0].kasse = 9000000;
    monat(w);
    bis(w, 1843);
    pruefe(w->aufgaben[3] == EB_AUFGABE_VERPASST, "Szenario: später zählt es nicht mehr");

    laenge = stelle = 0;
    memset(&zweite, 0xAA, sizeof(zweite));
    summe = eb_welt_pruefsumme(w);
    pruefe(eb_stand_speichern(w, schreiben, NULL) == EB_STAND_OK
               && eb_stand_laden(&zweite, &daten, lesen, NULL) == EB_STAND_OK
               && eb_welt_pruefsumme(&zweite) == summe && eb_szenario_punkte(&zweite) == 15,
           "Szenario: Speichern behält Aufgaben und Punkte");
    w->aufgaben[3] = EB_AUFGABE_ERLEDIGT;
    pruefe(eb_welt_pruefsumme(w) != summe, "Szenario: gehört zur Prüfsumme");
    w->aufgaben[3] = 3;
    pruefe(!eb_szenario_gueltig(w), "Szenario: unmögliche Werte lädt es nicht");
    w->aufgaben[3] = EB_AUFGABE_VERPASST;

    bis(w, 1844);
    pruefe(w->aufgaben[4] == EB_AUFGABE_ERLEDIGT && eb_szenario_punkte(w) == 35
               && w->firmen[0].platz == 1 && w->firmen[1].platz == 2,
           "Szenario: Am letzten Tag stehen Punkte und Plätze fest");
    bis(w, 1845);
    pruefe(eb_szenario_punkte(w) == 35, "Szenario: Danach geht es weiter");
}

static void test_telegraf_aufgabe(void)
{
    eb_welt *w = beginnen(1);
    const uint16_t a = eb_karte_feld(10, 21);

    w->firmen[0].kasse = 500000;
    w->datum.jahr = daten.telegraf_ab;
    (void)tue(w, EB_BEFEHL_GLEIS, 0, a, 2, 20);
    (void)tue(w, EB_BEFEHL_BAHNHOF, 0, a, 0, 0);
    (void)tue(w, EB_BEFEHL_BAHNHOF, 0, eb_karte_feld(30, 21), 0, 0);
    pruefe(eb_szenario_stand(w, 2) == 0, "Szenario: ohne Leitung meldet niemand");
    pruefe(tue(w, EB_BEFEHL_LEITUNG, 0, a, 2, 20) == EB_OK, "Szenario: Leitung");
    monat(w);
    pruefe(eb_szenario_stand(w, 2) == 2, "Szenario: beide Städte melden per Telegraf");
}

static void test_ereignisse(void)
{
    eb_welt *w = beginnen(1);
    const uint16_t vorher = w->staedte[2].betriebe & 0xFFFE;
    uint8_t stufe = w->konjunktur;
    uint16_t jahr;
    int sprung = 0;

    w->staedte[2].betriebe = vorher;
    w->firmen[0].kasse = w->firmen[1].kasse = 1000000;
    for (jahr = 1839; jahr <= 1845; jahr++) {
        bis(w, jahr);
        sprung = sprung || w->konjunktur > stufe + 1 || w->konjunktur + 1 < stufe;
        stufe = w->konjunktur;
        if (jahr == 1839) {
            pruefe(eb_szenario_ereignis(w) == 0 && w->staedte[2].betriebe == vorher,
                   "Ereignis: steht im richtigen Jahr");
        } else if (jahr == 1840) {
            pruefe(w->konjunktur == 4 && !w->aufwaerts
                       && w->staedte[2].betriebe == (vorher | 1),
                   "Ereignis: Hochkonjunktur und ein neuer Betrieb");
        } else if (jahr == 1841) {
            pruefe(w->konjunktur == 4 && eb_szenario_ereignis(w) == EB_KEIN_EREIGNIS,
                   "Ereignis: Die Vorgabe gilt weiter");
        }
    }
    pruefe(w->konjunktur == 0 && w->aufwaerts, "Ereignis: vier Jahre später die Krise");
    pruefe(!sprung, "Ereignis: nie mehr als eine Stufe im Jahr");
}

static void test_frei(void)
{
    eb_welt *w = beginnen(0);
    const uint16_t vorher = w->staedte[2].betriebe;

    pruefe(eb_szenario_zieljahr(w) == daten.zieljahr, "Freies Spiel: eigener Zieltag");
    bis(w, 1844);
    pruefe(eb_szenario_punkte(w) == 0 && !eb_szenario_etappenende(w)
               && eb_szenario_ereignis(w) == EB_KEIN_EREIGNIS && w->staedte[2].betriebe == vorher
               && w->firmen[0].platz == 0,
           "Freies Spiel: keine Aufgaben und Ereignisse");
    pruefe(tue(w, EB_BEFEHL_SZENARIO, 0, 0, 0, 0) == EB_FALSCHER_TICK,
           "Szenario: beginnt nur im ersten Tick");
    daten.szenario = NULL;
    w = beginnen(0);
    pruefe(tue(w, EB_BEFEHL_SZENARIO, 0, 0, 0, 0) == EB_NICHTS_ZU_TUN,
           "Szenario: ohne Daten geht es nicht");
    daten.szenario = &kurz;
}

/* Das echte: Verändert jede Angabe die Kennung? */
static void test_kennung(void)
{
    static eb_aufgabe a[AUFGABEN];
    static eb_ereignis e[3];
    eb_szenario z = kurz;
    const uint32_t kennung = eb_spieldaten_kennung(&daten);

    memcpy(a, aufgaben, sizeof(a));
    memcpy(e, ereignisse, sizeof(e));
    z.aufgaben = a;
    z.ereignisse = e;
    daten.szenario = &z;
    pruefe(eb_spieldaten_kennung(&daten) == kennung, "Szenario: gleiche Daten, gleiche Kennung");
    a[4].punkte++;
    pruefe(eb_spieldaten_kennung(&daten) != kennung, "Szenario: Aufgaben zählen zur Kennung");
    a[4].punkte--;
    e[2].bis++;
    pruefe(eb_spieldaten_kennung(&daten) != kennung, "Szenario: Ereignisse auch");
    daten.szenario = &kurz;
    pruefe(eb_szenario_punkte_alle(eb_standarddaten.szenario) == 100
               && eb_standarddaten.szenario->ende[EB_ETAPPEN - 1] == eb_standarddaten.endjahr,
           "Szenario Rhein und Ruhr: 100 Punkte, endet mit dem Spiel");
}

void test_szenario(void)
{
    daten = eb_pruefdaten;
    daten.szenario = &kurz;
    test_aufgaben();
    test_telegraf_aufgabe();
    test_ereignisse();
    test_frei();
    test_kennung();
}
