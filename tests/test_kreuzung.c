/* Tests für mehrere Firmen: Kreuzungen, gemeinsame Städte, Aufteilung der Züge */
#include <stdio.h>
#include <string.h>

#include "eb_karte.h"
#include "eb_kreuzung.h"
#include "eb_pruefdaten.h"
#include "eb_stand.h"
#include "eb_telegraf.h"
#include "eb_wegsuche.h"
#include "eb_zug.h"
#include "pruefnetz.h"
#include "test_kern.h"

#define tue pruefnetz_befehl

/* Ebene mit drei Städten A (20,50), B (60,50) und C (40,20). Firma 0 hat eine
   Strecke von A nach B, Kreuzungspunkt der Tests ist (40,50). */
static eb_welt *ebene(void)
{
    static const uint8_t orte[3][2] = {{20, 50}, {60, 50}, {40, 20}};
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    uint8_t i;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 3;
    for (i = 0; i < 3; i++) {
        w->staedte[i].ort.x = orte[i][0];
        w->staedte[i].ort.y = orte[i][1];
        tue(w, i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
        w->firmen[i].kasse = 5000000;
    }
    tue(w, 0, EB_BEFEHL_GLEIS, 20, 50, 2, 40);
    return w;
}

static uint8_t besitzer(const eb_welt *w, uint8_t x, uint8_t y)
{
    return eb_karte_besitzer(&w->karte, eb_karte_feld(x, y));
}

static uint8_t kreuz_gleise(const eb_welt *w, uint8_t firma)
{
    return eb_kreuzung_gleise(w, eb_karte_feld(40, 50), firma);
}

static uint8_t zugbefehl(eb_welt *w, uint8_t firma, uint8_t art, uint8_t nummer, uint8_t anzahl,
                         uint8_t a, uint8_t b)
{
    eb_befehl z = {0};

    z.tick = w->tick;
    z.firma = firma;
    z.art = art;
    z.nummer = nummer;
    z.anzahl = anzahl;
    z.liste[0] = a;
    z.liste[1] = b;
    return eb_welt_befehl(w, &z);
}

static void test_bauen(void)
{
    eb_welt *w = ebene();
    const int32_t kasse = w->firmen[1].kasse;
    uint32_t vorher;

    pruefe(tue(w, 1, EB_BEFEHL_GLEIS, 40, 40, 4, 20) == EB_OK && w->anzahl_kreuzungen == 1
               && besitzer(w, 40, 50) == EB_KREUZUNG && kreuz_gleise(w, 0) == 0x44
               && kreuz_gleise(w, 1) == 0x11 && kreuz_gleise(w, 2) == 0,
           "Kreuzung: gerade über fremdes Gleis");
    pruefe(kasse - w->firmen[1].kasse == 20 * (int32_t)w->daten->gleis[EB_EBENE]
               && w->firmen[1].gleise == 20 && w->firmen[0].gleise == 40 && widerspruchsfrei(w),
           "Kreuzung: kostet wie gewöhnliches Gleis, jeder zählt nur seins");
    pruefe(eb_kreuzung_besitzer(w, eb_karte_feld(40, 50), 0) == 2
               && eb_kreuzung_besitzer(w, eb_karte_feld(40, 50), 2) == 1
               && eb_kreuzung_besitzer(w, eb_karte_feld(40, 50), 1) == 0,
           "Kreuzung: jedes Gleisstück hat einen Besitzer");
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS, 45, 45, 3, 10) == EB_OK
               && tue(w, 2, EB_BEFEHL_GLEIS, 58, 47, 5, 4) == EB_OK && w->anzahl_kreuzungen == 3
               && widerspruchsfrei(w),
           "Kreuzung: schräg geht auch");

    vorher = eb_welt_pruefsumme(w);
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS, 30, 45, 4, 5) == EB_FREMDER_BESITZ
               && tue(w, 1, EB_BEFEHL_GLEIS, 30, 50, 4, 5) == EB_FREMDER_BESITZ,
           "Kreuzung: beginnt und endet nicht auf fremdem Gleis");
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS, 15, 50, 2, 50) == EB_NUR_QUER
               && tue(w, 1, EB_BEFEHL_GLEIS, 20, 45, 4, 10) == EB_NUR_QUER,
           "Kreuzung: nicht darauf entlang und nicht am Gleisende");
    pruefe(tue(w, 2, EB_BEFEHL_GLEIS, 36, 46, 3, 8) == EB_NUR_QUER,
           "Kreuzung: keine dritte Firma auf demselben Feld");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS, 40, 50, 0, 3) == EB_FREMDER_BESITZ
               && tue(w, 0, EB_BEFEHL_GLEIS, 40, 50, 1, 3) == EB_FREMDER_BESITZ
               && tue(w, 0, EB_BEFEHL_GLEIS, 43, 47, 5, 6) == EB_NUR_QUER
               && tue(w, 0, EB_BEFEHL_BAHNHOF, 40, 50, 0, 0) == EB_FREMDER_BESITZ
               && tue(w, 1, EB_BEFEHL_AUSWEICHE, 40, 50, 0, 0) == EB_FREMDER_BESITZ,
           "Kreuzung: dort keine Weiche und kein Halteplatz");
    pruefe(eb_welt_pruefsumme(w) == vorher, "Kreuzung: Ablehnungen ändern nichts");

    tue(w, 0, EB_BEFEHL_BAHNHOF, 25, 50, 0, 0);
    eb_karte_ausweichstelle_setzen(&w->karte, eb_karte_feld(28, 50), 1);
    eb_netz_feld_geaendert(&w->netz, &w->karte, eb_karte_feld(28, 50));
    tue(w, 0, EB_BEFEHL_GLEIS, 32, 50, 1, 4);
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS, 25, 45, 4, 10) == EB_NUR_QUER
               && tue(w, 1, EB_BEFEHL_GLEIS, 28, 45, 4, 10) == EB_NUR_QUER
               && tue(w, 1, EB_BEFEHL_GLEIS, 32, 45, 4, 10) == EB_NUR_QUER,
           "Kreuzung: nicht durch Bahnhof, Ausweichstelle und Weiche");
}

static void test_abriss(void)
{
    eb_welt *w = ebene();
    uint32_t vorher, danach;
    int32_t kasse;

    vorher = eb_welt_pruefsumme(w);
    tue(w, 1, EB_BEFEHL_GLEIS, 40, 40, 4, 20);
    danach = eb_welt_pruefsumme(w);
    pruefe(tue(w, 1, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_OK
               && eb_welt_pruefsumme(w) == vorher && w->anzahl_kreuzungen == 0,
           "Kreuzung: Rückgängig nimmt sie zurück");
    tue(w, 1, EB_BEFEHL_GLEIS, 40, 40, 4, 20);
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 40, 45, 4, 10) == EB_FREMDER_BESITZ
               && eb_welt_pruefsumme(w) == danach,
           "Kreuzung: fremdes Gleis lässt sich nicht abreißen");

    kasse = w->firmen[1].kasse;
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS_ABRISS, 40, 45, 4, 5) == EB_OK
               && kasse - w->firmen[1].kasse == 6 * (int32_t)w->daten->gleis_abriss
               && w->anzahl_kreuzungen == 0 && besitzer(w, 40, 50) == 1
               && w->karte.gleise[eb_karte_feld(40, 50)] == 0x44 && widerspruchsfrei(w),
           "Kreuzung: Abriss bis dorthin nimmt die andere Seite mit");
    tue(w, 1, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0);
    pruefe(eb_welt_pruefsumme(w) == danach, "Kreuzung: auch das lässt sich zurücknehmen");
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS_ABRISS, 40, 50, 4, 5) == EB_OK && w->firmen[1].gleise == 14
               && w->anzahl_kreuzungen == 0 && widerspruchsfrei(w),
           "Kreuzung: Abriss von dort an ebenso");
    tue(w, 1, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0);
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 20, 50, 2, 40) == EB_OK
               && besitzer(w, 40, 50) == 2 && w->firmen[0].gleise == 0
               && w->karte.gleise[eb_karte_feld(40, 50)] == 0x11 && widerspruchsfrei(w),
           "Kreuzung: Baut der erste Besitzer ab, gehört das Feld dem zweiten");
}

static void test_leitungen(void)
{
    eb_welt *w = ebene();

    tue(w, 0, EB_BEFEHL_LEITUNG, 20, 50, 2, 40);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 20, 50, 0, 0);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 60, 50, 0, 0);
    pruefe(tue(w, 1, EB_BEFEHL_LEITUNG, 40, 20, 4, 60) == EB_OK && w->anzahl_kreuzungen == 1
               && eb_kreuzung_leitung(w, eb_karte_feld(40, 50), 0)
               && eb_kreuzung_leitung(w, eb_karte_feld(40, 50), 1) && widerspruchsfrei(w),
           "Kreuzung: Leitung über Gleis mit Leitung");
    eb_welt_tick(w);
    pruefe(w->draht_plan[0][0] && w->draht_plan[0][1] && !w->draht_plan[0][2]
               && !w->draht_plan[1][0] && !w->draht_plan[1][1],
           "Kreuzung: Die Leitungen bleiben getrennt");
    tue(w, 1, EB_BEFEHL_GLEIS, 40, 20, 4, 60);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 20, 0, 0);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 80, 0, 0);
    eb_telegraf_verbinden(w);
    pruefe(w->draht_plan[1][2] && !w->draht_plan[1][0] && !w->draht_plan[0][2],
           "Kreuzung: Jede Firma hört nur ihren eigenen Draht");
    pruefe(tue(w, 1, EB_BEFEHL_LEITUNG_ABRISS, 40, 50, 0, 0) == EB_OK
               && eb_kreuzung_leitung(w, eb_karte_feld(40, 50), 0)
               && !eb_kreuzung_leitung(w, eb_karte_feld(40, 50), 1)
               && tue(w, 1, EB_BEFEHL_LEITUNG_ABRISS, 41, 50, 0, 0) == EB_FREMDER_BESITZ,
           "Kreuzung: Jede reißt nur ihre Leitung ab");
}

/* Zwei Firmen fahren über dieselbe Kreuzung. Bahnhöfe: 0 und 1 von Firma 0,
   2 und 3 von Firma 1 */
static eb_welt *verkehr(void)
{
    eb_welt *w = ebene();

    tue(w, 1, EB_BEFEHL_GLEIS, 40, 20, 4, 60);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 20, 50, 0, 0);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 60, 50, 0, 0);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 20, 0, 0);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 80, 0, 0);
    tue(w, 0, EB_BEFEHL_ZUG_KAUFEN, 20, 50, 0, 0);
    tue(w, 1, EB_BEFEHL_ZUG_KAUFEN, 40, 20, 0, 0);
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0) == EB_OK
               && zugbefehl(w, 1, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 3, 2) == EB_OK,
           "Kreuzung: zwei Züge zweier Firmen");
    return w;
}

static void test_fahren(void)
{
    eb_welt *w = verkehr();
    const uint16_t kreuz = eb_karte_feld(40, 50);
    int halte[2] = {0, 0}, drueber[2] = {0, 0};
    int gut = 1, gewartet = 0, gesperrt = 0;
    uint16_t davor[2] = {0, 0};
    int i, z;

    for (i = 0; i < 6000; i++) {
        eb_welt_tick(w);
        gut = gut && belegung_stimmt(w);
        for (z = 0; z < 2; z++) {
            const eb_zug *zug = &w->zuege[z];

            gut = gut && (z == 0 ? (zug->feld >> 8) == 50 : (zug->feld & 255) == 40);
            gewartet += zug->zustand == EB_ZUG_WARTET;
            drueber[z] += zug->feld == kreuz && davor[z] != kreuz;
            halte[z] += zug->feld != davor[z] && eb_karte_bahnhof(&w->karte, zug->feld);
            davor[z] = zug->feld;
        }
        if (eb_karte_belegt(&w->karte, kreuz) && !gesperrt) {
            eb_welt *b = &speicher_b;

            *b = *w;
            gesperrt = tue(b, 0, EB_BEFEHL_GLEIS_ABRISS, 39, 50, 2, 2) == EB_ZUG_IM_WEG
                       && tue(b, 1, EB_BEFEHL_GLEIS_ABRISS, 40, 49, 4, 2) == EB_ZUG_IM_WEG;
            gut = gut && gesperrt;
        }
    }
    pruefe(gut, "Kreuzung: kein Zusammenstoß, niemand biegt auf fremdes Gleis ab");
    pruefe(halte[0] > 5 && halte[1] > 5 && drueber[0] > 5 && drueber[1] > 5,
           "Kreuzung: beide Züge kommen hinüber und an");
    pruefe(gewartet > 0, "Kreuzung: einer wartet, bis der andere durch ist");
    pruefe(gesperrt, "Kreuzung: unter einem Zug lässt sie sich nicht abreißen");
}

/* --- Speichern --- */

static uint8_t puffer[200000];
static uint32_t laenge, stelle;

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t anzahl)
{
    (void)wo;
    if (laenge + anzahl > sizeof(puffer)) {
        return 0;
    }
    memcpy(puffer + laenge, daten, anzahl);
    laenge += anzahl;
    return 1;
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t anzahl)
{
    (void)wo;
    if (anzahl > laenge - stelle) {
        anzahl = (uint16_t)(laenge - stelle);
    }
    memcpy(daten, puffer + stelle, anzahl);
    stelle += anzahl;
    return anzahl;
}

static uint8_t hin_und_her(const eb_welt *w)
{
    laenge = stelle = 0;
    if (eb_stand_speichern(w, schreiben, NULL) != EB_STAND_OK) {
        return 255;
    }
    return eb_stand_laden(&speicher_b, &eb_pruefdaten, lesen, NULL);
}

static void test_speichern(void)
{
    eb_welt *w = verkehr();
    eb_kreuzung heil;
    int i, abgelehnt = 0;

    for (i = 0; i < 400; i++) {
        eb_welt_tick(w);
    }
    pruefe(hin_und_her(w) == EB_STAND_OK && eb_welt_pruefsumme(&speicher_b) == eb_welt_pruefsumme(w),
           "Kreuzung: steht im Spielstand");
    for (i = 0; i < 2000; i++) {
        eb_welt_tick(w);
        eb_welt_tick(&speicher_b);
    }
    pruefe(eb_welt_pruefsumme(&speicher_b) == eb_welt_pruefsumme(w),
           "Kreuzung: Nach dem Laden geht es genauso weiter");
    heil = w->kreuzungen[0];
    for (i = 0; i < 7; i++) {
        eb_kreuzung *k = &w->kreuzungen[0];

        switch (i) {
        case 0: k->feld++; break;
        case 1: k->firma[1] = k->firma[0]; break;
        case 2: k->firma[1] = 9; break;
        case 3: k->gleise[1] = 0x44; break;
        case 4: k->gleise[1] = 0; break;
        case 5: k->leitung[0] = 1; break;
        default: w->anzahl_kreuzungen = 200; break;
        }
        abgelehnt += hin_und_her(w) != EB_STAND_OK;
        *k = heil;
        w->anzahl_kreuzungen = 1;
    }
    w->anzahl_kreuzungen = 0;
    abgelehnt += hin_und_her(w) != EB_STAND_OK;
    pruefe(abgelehnt == 8, "Kreuzung: falsche Angaben im Spielstand werden erkannt");
}

static void test_grenze(void)
{
    eb_welt *w = ebene();
    int gebaut = 0;
    uint8_t x, y;

    for (y = 60; y < 100; y = (uint8_t)(y + 4)) {
        tue(w, 0, EB_BEFEHL_GLEIS, 20, y, 2, 40);
    }
    for (x = 22; x < 50; x = (uint8_t)(x + 2)) {
        gebaut += tue(w, 1, EB_BEFEHL_GLEIS, x, 58, 4, 40) == EB_OK;
    }
    pruefe(gebaut == 12 && w->anzahl_kreuzungen == 120
               && tue(w, 1, EB_BEFEHL_GLEIS, 48, 58, 4, 40) == EB_ZU_VIELE_KREUZUNGEN
               && tue(w, 1, EB_BEFEHL_GLEIS, 48, 58, 4, 32) == EB_OK
               && w->anzahl_kreuzungen == EB_MAX_KREUZUNGEN && widerspruchsfrei(w),
           "Kreuzung: Bei zu vielen ist Schluss");
}

/* Was die Wegsuche der Gegner findet, muss sich auch bauen lassen */
static void test_wegsuche_baut(void)
{
    static eb_wegsuche suche;
    eb_welt *w = ebene();
    uint16_t feld = eb_karte_feld(35, 40);
    const uint16_t ziel = eb_karte_feld(47, 62);
    int gut, i;
    eb_befehl b = {0};

    tue(w, 0, EB_BEFEHL_LEITUNG, 20, 45, 2, 40);
    tue(w, 2, EB_BEFEHL_GLEIS, 20, 55, 2, 40);
    gut = eb_wegsuche_start(&suche, w, 1, feld, ziel)
          && eb_wegsuche_weiter(&suche, w, 65535) == EB_SUCHE_FERTIG;
    b.firma = 1;
    b.art = EB_BEFEHL_GLEIS;
    for (i = 0; gut && feld != ziel && i < 100; i++) {
        b.x = (uint8_t)(feld & 255);
        b.y = (uint8_t)(feld >> 8);
        b.richtung = eb_wegsuche_richtung(&suche, feld);
        b.laenge = 0;
        do {
            feld = eb_karte_nachbar(feld, b.richtung);
            b.laenge++;
        } while (eb_kreuzung_fremd(w, feld, 1));
        gut = eb_welt_befehl(w, &b) == EB_OK;
    }
    pruefe(gut && feld == ziel && w->anzahl_kreuzungen == 3 && widerspruchsfrei(w),
           "Kreuzung: Der Weg eines Gegners lässt sich bauen");
    /* Über eine eigene Kreuzung führt die Suche geradeaus */
    pruefe(eb_wegsuche_start(&suche, w, 1, eb_karte_feld(35, 40), ziel)
               && eb_wegsuche_weiter(&suche, w, 65535) == EB_SUCHE_FERTIG,
           "Kreuzung: Die Suche folgt dem eigenen Gleis hinüber");
    feld = eb_karte_feld(35, 40);
    gut = 1;
    for (i = 0; gut && feld != ziel && i < 100; i++) {
        if (besitzer(w, (uint8_t)(feld & 255), (uint8_t)(feld >> 8)) != EB_KREUZUNG) {
            b.richtung = eb_wegsuche_richtung(&suche, feld);
        }
        gut = b.richtung < 8 && eb_kreuzung_besitzer(w, feld, b.richtung) == 2;
        feld = eb_karte_nachbar(feld, b.richtung);
    }
    pruefe(gut && feld == ziel, "Kreuzung: und bleibt darauf");
}

/* --- Gemeinsame Städte und Aufteilung der Züge --- */

static void test_gemeinsame_stadt(void)
{
    eb_welt *w = ebene();
    const uint8_t ware = 0;
    uint16_t geladen[2];
    int i;

    /* Beide Firmen fahren von A nach B, die Züge laden sofort */
    w->staedte[0].angebot[ware] = 150;
    tue(w, 1, EB_BEFEHL_GLEIS, 20, 52, 2, 40);
    for (i = 0; i < 2; i++) {
        const uint8_t y = (uint8_t)(50 + 2 * i);

        tue(w, (uint8_t)i, EB_BEFEHL_BAHNHOF, 20, y, 0, 0);
        tue(w, (uint8_t)i, EB_BEFEHL_BAHNHOF, 60, y, 0, 0);
        tue(w, (uint8_t)i, EB_BEFEHL_ZUG_KAUFEN, 20, y, 0, 0);
        zugbefehl(w, (uint8_t)i, EB_BEFEHL_ZUG_WAGEN, (uint8_t)i, 1, ware, 0);
        zugbefehl(w, (uint8_t)i, EB_BEFEHL_ZUG_FAHRPLAN, (uint8_t)i, 2, (uint8_t)(2 * i + 1),
                  (uint8_t)(2 * i));
    }
    pruefe(w->bahnhoefe[0].stadt == 0 && w->bahnhoefe[2].stadt == 0 && w->bahnhoefe[1].stadt == 1
               && w->bahnhoefe[3].stadt == 1,
           "Gemeinsame Stadt: Zwei Firmen haben dort Bahnhöfe");
    geladen[0] = w->zuege[0].ladung[0];
    geladen[1] = w->zuege[1].ladung[0];
    pruefe(geladen[0] == 100 && geladen[1] == 50 && w->staedte[0].angebot[ware] == 0,
           "Gemeinsame Stadt: Wer zuerst lädt, nimmt dem anderen etwas weg");
}

static int kaeufe(eb_welt *w, uint8_t firma, uint8_t x, uint8_t y)
{
    int anzahl = 0;

    while (tue(w, firma, EB_BEFEHL_ZUG_KAUFEN, x, y, 0, 0) == EB_OK) {
        anzahl++;
    }
    return anzahl;
}

static void test_aufteilung(void)
{
    static eb_spieldaten daten;
    eb_welt *w;
    uint8_t i;

    w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    tue(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    pruefe(eb_zug_hoechstens(w, 0) == 64, "Züge: Allein darf der Spieler alle 64 haben");

    memcpy(&daten, &eb_pruefdaten, sizeof(daten));
    daten.stufen[EB_STUFE_SCHWER].zuege = 12;
    w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &daten);
    for (i = 0; i < 4; i++) {
        tue(w, i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
        w->firmen[i].kasse = 50000000;
        tue(w, i, EB_BEFEHL_GLEIS, 10, (uint8_t)(10 + 10 * i), 2, 5);
        tue(w, i, EB_BEFEHL_BAHNHOF, 10, (uint8_t)(10 + 10 * i), 0, 0);
    }
    pruefe(kaeufe(w, 0, 10, 10) == 28 && kaeufe(w, 1, 10, 20) == 12 && kaeufe(w, 2, 10, 30) == 12
               && kaeufe(w, 3, 10, 40) == 12
               && tue(w, 0, EB_BEFEHL_ZUG_KAUFEN, 10, 10, 0, 0) == EB_ZU_VIELE_ZUEGE,
           "Züge: 28 für den Spieler, 12 für jeden von drei Gegnern");
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_VERKAUFEN, 0, 0, 0, 0) == EB_OK
               && tue(w, 1, EB_BEFEHL_ZUG_KAUFEN, 10, 20, 0, 0) == EB_ZU_VIELE_ZUEGE
               && tue(w, 0, EB_BEFEHL_ZUG_KAUFEN, 10, 10, 0, 0) == EB_OK,
           "Züge: Ein frei gewordener Platz bleibt bei seiner Firma");
}

void test_kreuzung(void)
{
    test_bauen();
    test_abriss();
    test_leitungen();
    test_fahren();
    test_speichern();
    test_grenze();
    test_wegsuche_baut();
    test_gemeinsame_stadt();
    test_aufteilung();
}
