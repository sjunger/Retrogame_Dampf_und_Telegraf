/* Tests für Telegrafenleitungen, Preise am Draht und dichtere Zugfolge */
#include <stdio.h>
#include <string.h>

#include "eb_karte.h"
#include "eb_kreuzung.h"
#include "eb_nachricht.h"
#include "eb_pruefdaten.h"
#include "eb_telegraf.h"
#include "pruefnetz.h"
#include "test_kern.h"

#define tue pruefnetz_befehl

static void ticks(eb_welt *w, int anzahl)
{
    for (; anzahl > 0; anzahl--) {
        eb_welt_tick(w);
    }
}

/* Ebene mit drei Städten A (20,50), B (60,50) und C (60,90) */
static eb_welt *ebene(void)
{
    static const uint8_t orte[3][2] = {{20, 50}, {60, 50}, {60, 90}};
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    uint8_t i;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 3;
    for (i = 0; i < 3; i++) {
        w->staedte[i].ort.x = orte[i][0];
        w->staedte[i].ort.y = orte[i][1];
    }
    tue(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    tue(w, 1, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    return w;
}

static int leitungen(const eb_welt *w)
{
    int n = 0;
    uint32_t i;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        n += eb_karte_leitung(&w->karte, (uint16_t)i);
    }
    return n;
}

static void test_bauen(void)
{
    eb_welt *w = ebene();
    const int32_t gleis = w->daten->leitung_gleis;
    const int32_t feld = w->daten->leitung_feld;
    eb_befehl b = {0};
    int32_t kasse, kosten;
    uint32_t vorher;

    tue(w, 0, EB_BEFEHL_GLEIS, 20, 50, 2, 10);
    kasse = w->firmen[0].kasse;
    vorher = eb_welt_pruefsumme(w);
    pruefe(tue(w, 0, EB_BEFEHL_LEITUNG, 20, 50, 2, 15) == EB_OK && leitungen(w) == 16
               && kasse - w->firmen[0].kasse == 11 * gleis + 5 * feld && gleis < feld,
           "Leitung: entlang der Gleise billig, querfeldein teurer");
    pruefe(eb_karte_besitzer(&w->karte, eb_karte_feld(35, 50)) == 1 && widerspruchsfrei(w),
           "Leitung: das Feld gehört der Firma");
    kasse = w->firmen[0].kasse;
    b.tick = w->tick;
    b.art = EB_BEFEHL_LEITUNG;
    b.x = 35;
    b.y = 50;
    b.richtung = 4;
    b.laenge = 2;
    b.nummer = 1;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten == 2 * feld
               && eb_welt_befehl(w, &b) == EB_OK && kasse - w->firmen[0].kasse == 2 * feld,
           "Leitung: die Ecke zwischen zwei Stücken zählt nur einmal");
    pruefe(tue(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_OK
               && eb_welt_pruefsumme(w) == vorher && leitungen(w) == 0,
           "Leitung: Rückgängig nimmt beide Stücke zurück");

    tue(w, 0, EB_BEFEHL_LEITUNG, 20, 50, 2, 15);
    pruefe(tue(w, 0, EB_BEFEHL_LEITUNG, 22, 50, 2, 5) == EB_NICHTS_ZU_TUN,
           "Leitung: doppelt gibt es nicht");
    pruefe(tue(w, 1, EB_BEFEHL_LEITUNG, 33, 45, 4, 5) == EB_FREMDER_BESITZ
               && tue(w, 1, EB_BEFEHL_GLEIS, 33, 45, 4, 5) == EB_FREMDER_BESITZ
               && tue(w, 1, EB_BEFEHL_LEITUNG_ABRISS, 33, 50, 2, 1) == EB_FREMDER_BESITZ,
           "Leitung: gehört nur der Firma, die sie gebaut hat");
    pruefe(tue(w, 0, EB_BEFEHL_LEITUNG, 250, 50, 2, 15) == EB_AUSSERHALB
               && tue(w, 0, EB_BEFEHL_LEITUNG, 20, 50, 9, 1) == EB_FALSCHER_WERT,
           "Leitung: Kartenrand und falsche Richtung");

    tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 20, 50, 2, 10);
    pruefe(eb_karte_besitzer(&w->karte, eb_karte_feld(25, 50)) == 1 && leitungen(w) == 16
               && widerspruchsfrei(w),
           "Leitung: bleibt stehen, wenn das Gleis verschwindet");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS, 20, 50, 2, 10) == EB_OK && widerspruchsfrei(w),
           "Leitung: Gleis darunter lässt sich bauen");
    kasse = w->firmen[0].kasse;
    pruefe(tue(w, 0, EB_BEFEHL_LEITUNG_ABRISS, 20, 50, 2, 15) == EB_OK && leitungen(w) == 0
               && w->firmen[0].kasse == kasse
               && eb_karte_besitzer(&w->karte, eb_karte_feld(25, 50)) == 1
               && eb_karte_besitzer(&w->karte, eb_karte_feld(33, 50)) == 0 && widerspruchsfrei(w),
           "Leitung: Abriss kostet nichts, das Gleis bleibt");
    w->firmen[0].kasse = feld - 1;
    pruefe(tue(w, 0, EB_BEFEHL_LEITUNG, 80, 80, 0, 0) == EB_ZU_WENIG_GELD,
           "Leitung: nicht ohne Geld");
    w->firmen[0].kasse = 100000;
    w->datum.jahr = (uint16_t)(w->daten->telegraf_ab - 1);
    pruefe(tue(w, 0, EB_BEFEHL_LEITUNG, 80, 80, 0, 0) == EB_NOCH_NICHT, "Leitung: nicht zu früh");
}

/* Was der nächste Tick als Erstes täte */
static void nachholen(eb_welt *w)
{
    if (w->draht_alt) {
        eb_telegraf_verbinden(w);
    }
}

static int draht(eb_welt *w, uint8_t stadt)
{
    nachholen(w);
    return w->draht_plan[0][stadt];
}

static void test_anschluss(void)
{
    eb_welt *w = ebene();
    uint16_t preis;
    uint32_t vorher;
    int i, gut;

    tue(w, 0, EB_BEFEHL_GLEIS, 20, 51, 2, 1);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 20, 51, 0, 0);
    tue(w, 0, EB_BEFEHL_LEITUNG, 20, 51, 2, 30);
    pruefe(!draht(w, 0) && !draht(w, 1), "Anschluss: der eigene Bahnhof der Stadt genügt nicht");
    tue(w, 0, EB_BEFEHL_LEITUNG, 51, 51, 2, 5);
    pruefe(!draht(w, 0) && !draht(w, 1), "Anschluss: vier Felder vor der Stadt ist zu kurz");
    tue(w, 0, EB_BEFEHL_LEITUNG, 57, 51, 2, 0);
    pruefe(draht(w, 1) && !draht(w, 0) && !w->draht_plan[1][1],
           "Anschluss: im Einzugsgebiet hängt die Stadt am Draht, nur für diese Firma");

    ticks(w, 40);
    pruefe(eb_nachricht_alter(w, 0, 1) == 0 && eb_nachricht_alter(w, 0, 2) > 5,
           "Am Draht: aktuell, die anderen Städte nicht");
    w->staedte[1].preis[0] = 12345;
    pruefe(eb_nachricht_preis(w, 0, 1, 0) == 12345 && eb_nachricht_preis(w, 1, 1, 0) != 12345,
           "Am Draht: der Preis gilt sofort, andere Firmen wissen ihn nicht");

    /* Lücke in der Mitte */
    vorher = eb_welt_pruefsumme(w);
    tue(w, 0, EB_BEFEHL_LEITUNG_ABRISS, 40, 51, 2, 0);
    gut = !draht(w, 1);
    tue(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0);
    pruefe(gut && draht(w, 1) && eb_welt_pruefsumme(w) == vorher,
           "Lücke: trennt, Rückgängig verbindet wieder");
    tue(w, 0, EB_BEFEHL_LEITUNG_ABRISS, 40, 51, 2, 0);
    preis = w->staedte[1].preis[0];
    ticks(w, 4);
    w->staedte[1].preis[0] = 999;
    ticks(w, 4 * 9);
    pruefe(eb_nachricht_alter(w, 0, 1) >= 9 && eb_nachricht_alter(w, 0, 1) <= 10
               && eb_nachricht_preis(w, 0, 1, 0) == preis,
           "Lücke: danach gilt das Wissen vom letzten Tag");
    tue(w, 0, EB_BEFEHL_LEITUNG, 39, 50, 0, 0);
    pruefe(!draht(w, 1), "Lücke: ein Mast daneben schließt sie noch nicht");
    tue(w, 0, EB_BEFEHL_LEITUNG, 40, 50, 0, 0);
    pruefe(draht(w, 1), "Lücke: schräg um die Ecke verbunden");

    /* Zweiter Bahnhof: jetzt sind beide Städte verbunden */
    tue(w, 0, EB_BEFEHL_GLEIS, 57, 51, 2, 2);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 58, 51, 0, 0);
    tue(w, 0, EB_BEFEHL_LEITUNG, 58, 51, 2, 0);
    pruefe(draht(w, 0) && draht(w, 1) && !draht(w, 2),
           "Anschluss: zwei Bahnhöfe an einer Leitung, beide Städte aktuell");
    tue(w, 0, EB_BEFEHL_LEITUNG, 58, 52, 4, 35);
    pruefe(draht(w, 2), "Anschluss: eine Stadt ohne Bahnhof kommt mit an den Draht");
    tue(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, 58, 51, 0, 0);
    pruefe(!draht(w, 0) && draht(w, 1) && draht(w, 2), "Anschluss: folgt den Bahnhöfen");

    /* Ein Kamm: viele Drähte, die sich erst in der letzten Zeile treffen */
    w = ebene();
    tue(w, 0, EB_BEFEHL_GLEIS, 20, 51, 2, 1);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 20, 51, 0, 0);
    w->firmen[0].kasse = 100000000;
    for (i = 20; i <= 60; i += 2) {
        tue(w, 0, EB_BEFEHL_LEITUNG, (uint8_t)i, 51, 4, 49);
    }
    gut = !draht(w, 1);
    tue(w, 0, EB_BEFEHL_LEITUNG, 20, 101, 2, 40);
    pruefe(gut && draht(w, 1) && draht(w, 2) && !draht(w, 0),
           "Anschluss: Leitungen, die sich erst ganz unten treffen");

    /* Reste im Arbeitsspeicher dürfen nicht stören, auch in der ersten Zeile */
    tue(w, 0, EB_BEFEHL_LEITUNG, 0, 0, 2, 200);
    memset(&w->drahtplan, 1, sizeof(w->drahtplan));
    memset(w->draht_plan, 0, sizeof(w->draht_plan));
    eb_telegraf_verbinden(w);
    pruefe(draht(w, 1) && draht(w, 2) && !draht(w, 0) && !w->draht_plan[1][1],
           "Anschluss: unabhängig von Resten früherer Suchen");
}

/* Vergleich mit einer einfachen Suche von Feld zu Feld */
static uint8_t gruppe[EB_KARTE_FELDER];
static uint16_t stapel[EB_KARTE_FELDER];

static int einfach_verbunden(const eb_welt *w, uint8_t firma, uint8_t stadt)
{
    const eb_ort o = w->staedte[stadt].ort;
    const int weit = w->daten->einzugsgebiet;
    int hoehe = 0;
    int x, y, i;
    uint8_t r;

    memset(gruppe, 0, sizeof(gruppe));
    for (y = o.y - weit; y <= o.y + weit; y++) {
        for (x = o.x - weit; x <= o.x + weit; x++) {
            if (x >= 0 && x < EB_KARTE_BREITE && y >= 0 && y < EB_KARTE_HOEHE) {
                const uint16_t f = eb_karte_feld((uint8_t)x, (uint8_t)y);

                if (eb_kreuzung_leitung(w, f, firma)) {
                    gruppe[f] = 1;
                    stapel[hoehe++] = f;
                }
            }
        }
    }
    while (hoehe > 0) {
        const uint16_t f = stapel[--hoehe];

        for (r = 0; r < 8; r++) {
            const uint16_t n = eb_karte_nachbar(f, r);

            if (n != EB_KEIN_FELD && !gruppe[n] && eb_kreuzung_leitung(w, n, firma)) {
                gruppe[n] = 1;
                stapel[hoehe++] = n;
            }
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (w->bahnhoefe[i].besitzer == firma + 1 && gruppe[w->bahnhoefe[i].feld]
            && w->bahnhoefe[i].stadt != stadt) {
            return 1;
        }
    }
    return 0;
}

static void test_zufall(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 7, &eb_pruefdaten);
    eb_zufall z;
    int gleich = 1, passt = 1;
    int verbunden = 0, getrennt = 0;
    int i;
    uint8_t f, s;

    eb_zufall_start(&z, 99);
    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        tue(w, f, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    }
    for (i = 0; i < 12000; i++) {
        const uint8_t von = (uint8_t)eb_zufall_bis(&z, w->anzahl_staedte);
        const uint8_t art = (uint8_t)eb_zufall_bis(&z, 12);
        const uint8_t x = (uint8_t)(w->staedte[von].ort.x + eb_zufall_bis(&z, 9) - 4);
        const uint8_t y = (uint8_t)(w->staedte[von].ort.y + eb_zufall_bis(&z, 9) - 4);
        const uint8_t r = (uint8_t)eb_zufall_bis(&z, 8);

        f = (uint8_t)(von % EB_MAX_FIRMEN);
        if (y >= EB_KARTE_HOEHE) {
            continue;
        }
        w->firmen[f].kasse = 1000000;
        if (art == 0) {
            tue(w, f, EB_BEFEHL_GLEIS, x, y, r, 3);
            tue(w, f, EB_BEFEHL_BAHNHOF, x, y, 0, 0);
        } else if (art == 1) {
            tue(w, f, EB_BEFEHL_LEITUNG_ABRISS, x, y, r, (uint8_t)eb_zufall_bis(&z, 6));
        } else if (art == 2) {
            tue(w, f, EB_BEFEHL_GLEIS_ABRISS, x, y, r, 2);
        } else {
            tue(w, f, EB_BEFEHL_LEITUNG, x, y, r, (uint8_t)(5 + eb_zufall_bis(&z, 30)));
        }
        if (i % 7 == 0) {
            tue(w, f, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0);
        }
        if (i % 200 == 199) {
            passt = passt && widerspruchsfrei(w);
            nachholen(w);
            for (f = 0; f < EB_MAX_FIRMEN; f++) {
                for (s = 0; s < w->anzahl_staedte; s++) {
                    const int soll = einfach_verbunden(w, f, s);

                    gleich = gleich && w->draht_plan[f][s] == soll;
                    verbunden += soll;
                    getrennt += !soll;
                }
            }
        }
    }
    pruefe(passt, "Zufallsbau: Karte und Firmen passen zusammen");
    pruefe(gleich && verbunden > 100 && getrennt > 100,
           "Zufallsbau: Anschlüsse gleichen einer einfachen Suche von Feld zu Feld");
    printf("   (%d verbunden, %d getrennt)\n", verbunden, getrennt);
}

/* Strecke von (10,50) nach (90,50), n Züge am Anfang mit demselben Fahrplan */
static eb_welt *strecke(uint8_t n, int mit_leitung)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_befehl b = {0};
    uint8_t i;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 0;
    tue(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    tue(w, 0, EB_BEFEHL_GLEIS, 10, 50, 2, 80);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 10, 50, 0, 0);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 90, 50, 0, 0);
    if (mit_leitung) {
        tue(w, 0, EB_BEFEHL_LEITUNG, 10, 50, 2, 80);
    }
    b.tick = w->tick;
    for (i = 0; i < n; i++) {
        b.art = EB_BEFEHL_ZUG_KAUFEN;
        b.x = 10;
        b.y = 50;
        b.wert = 0;
        eb_welt_befehl(w, &b);
        b.art = EB_BEFEHL_ZUG_FAHRPLAN;
        b.nummer = i;
        b.anzahl = 2;
        b.liste[0] = 1;
        b.liste[1] = 0;
        eb_welt_befehl(w, &b);
    }
    return w;
}

static int faehrt(const eb_welt *w, uint8_t nr)
{
    return w->zuege[nr].zustand == EB_ZUG_FAEHRT;
}

static void test_zugfolge(void)
{
    eb_welt *w = strecke(3, 0);
    const uint8_t mindestens = (uint8_t)w->daten->telegraf_abstand;
    int kleinster = 1000;
    int gut = 1;
    int i, ohne = 0, mit = 0, zugleich = 0;

    for (i = 0; i < 8000; i++) {
        eb_welt_tick(w);
        gut = gut && faehrt(w, 0) + faehrt(w, 1) + faehrt(w, 2) <= 1;
        ohne += w->zuege[0].warten == 1 || w->zuege[1].warten == 1 || w->zuege[2].warten == 1;
    }
    pruefe(gut && ohne > 0, "Zugfolge: ohne Leitung nur ein Zug im Abschnitt");

    w = strecke(3, 1);
    gut = 1;
    for (i = 0; i < 8000; i++) {
        uint8_t k;

        eb_welt_tick(w);
        gut = gut && belegung_stimmt(w);
        zugleich = faehrt(w, 0) + faehrt(w, 1) + faehrt(w, 2) > zugleich
                       ? faehrt(w, 0) + faehrt(w, 1) + faehrt(w, 2)
                       : zugleich;
        for (k = 0; k < 3; k++) {
            if (w->zuege[k].vorn != 0 && w->zuege[k].abstand < kleinster) {
                kleinster = w->zuege[k].abstand;
            }
            mit += w->zuege[k].warten == 1;
        }
    }
    pruefe(gut && zugleich == 3, "Zugfolge: mit Leitung alle drei hintereinander, kein Unfall");
    pruefe(kleinster >= mindestens && kleinster <= mindestens + 1,
           "Zugfolge: der Mindestabstand bleibt frei");
    pruefe(mit > ohne * 3 / 2, "Zugfolge: dadurch deutlich mehr Fahrten");
    printf("   (in fünfeinhalb Jahren %d statt %d Halte)\n", mit, ohne);

    /* Eine Lücke in der Leitung: wie früher */
    w = strecke(2, 1);
    tue(w, 0, EB_BEFEHL_LEITUNG_ABRISS, 60, 50, 2, 0);
    gut = 1;
    for (i = 0; i < 3000; i++) {
        eb_welt_tick(w);
        gut = gut && faehrt(w, 0) + faehrt(w, 1) <= 1;
    }
    pruefe(gut, "Zugfolge: eine Lücke in der Leitung genügt, dann fährt wieder nur einer");

    /* Abriss, während beide unterwegs sind */
    w = strecke(2, 1);
    while (!faehrt(w, 0) || !faehrt(w, 1)) {
        eb_welt_tick(w);
    }
    tue(w, 0, EB_BEFEHL_LEITUNG_ABRISS, 10, 50, 2, 80);
    for (i = 0; i < 3000; i++) {
        eb_welt_tick(w);
        gut = gut && belegung_stimmt(w);
    }
    pruefe(gut, "Zugfolge: Abriss der Leitung unterwegs, beide kommen heil an");
}

/* Die Suche nach Anschlüssen wartet bis zum nächsten Tick. Das darf am Spiel
   nichts ändern: Eine zweite Welt sucht nach jedem Befehl sofort. */
static void test_spaeter(void)
{
    static eb_welt zweite;
    eb_welt *w = ebene();
    eb_zufall z;
    int i, gleich = 1, gewartet = 0;

    memcpy(&zweite, w, sizeof(zweite));
    eb_zufall_start(&z, 47);
    for (i = 0; i < 1500; i++) {
        const uint8_t art = (uint8_t)eb_zufall_bis(&z, 6);
        const uint8_t x = (uint8_t)(20 + eb_zufall_bis(&z, 60));
        const uint8_t y = (uint8_t)(40 + eb_zufall_bis(&z, 30));
        const uint8_t r = (uint8_t)eb_zufall_bis(&z, 8);
        const uint8_t f = (uint8_t)eb_zufall_bis(&z, 2);
        const uint8_t befehl = art == 0 ? EB_BEFEHL_GLEIS
                               : art == 1 ? EB_BEFEHL_BAHNHOF
                               : art == 2 ? EB_BEFEHL_LEITUNG_ABRISS
                               : art == 3 && i % 3 == 0 ? EB_BEFEHL_RUECKGAENGIG
                                          : EB_BEFEHL_LEITUNG;
        const uint8_t laenge = (uint8_t)(befehl == EB_BEFEHL_BAHNHOF ? 0 : 8);

        w->firmen[f].kasse = 1000000;
        zweite.firmen[f].kasse = 1000000;
        gleich = gleich
                 && tue(w, f, befehl, x, y, r, laenge) == tue(&zweite, f, befehl, x, y, r, laenge);
        gewartet += w->draht_alt;
        eb_telegraf_verbinden(&zweite);
        if (i % 5 == 0) {
            ticks(w, 3);
            ticks(&zweite, 3);
            gleich = gleich && !w->draht_alt
                     && memcmp(w->draht_plan, zweite.draht_plan, sizeof(w->draht_plan)) == 0
                     && eb_welt_pruefsumme(w) == eb_welt_pruefsumme(&zweite);
        }
    }
    pruefe(gleich && gewartet > 300, "Anschluss: später suchen ändert nichts am Spiel");
}

void test_telegraf(void)
{
    test_bauen();
    test_anschluss();
    test_zufall();
    test_spaeter();
    test_zugfolge();
}
