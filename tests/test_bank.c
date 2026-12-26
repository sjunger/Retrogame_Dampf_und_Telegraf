/* Tests für Konjunktur, Anleihen und Firmenwert */
#include <stdio.h>
#include <string.h>

#include "eb_bank.h"
#include "eb_geld.h"
#include "eb_pruefdaten.h"
#include "pruefnetz.h"
#include "test_kern.h"

static uint8_t anleihe(eb_welt *w, uint8_t art, uint8_t nummer)
{
    eb_befehl b = {0};

    b.tick = w->tick;
    b.art = art;
    b.nummer = nummer;
    return eb_welt_befehl(w, &b);
}

static void test_konjunktur(void)
{
    int jahre[EB_KONJUNKTUR_STUFEN] = {0};
    int schritte = 1, drehungen = 0;
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    int karte, jahr, i;

    pruefe(w->konjunktur == EB_KONJUNKTUR_NORMAL && eb_bank_preise(w) == 100
               && eb_bank_zins(w) == eb_pruefdaten.anleihe_zins,
           "Konjunktur: beginnt normal, mit üblichen Preisen und Zinsen");
    for (karte = 1; karte <= 20; karte++) {
        w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), (uint32_t)karte, &eb_pruefdaten);
        for (jahr = 0; jahr < 76; jahr++) {
            const int davor = w->konjunktur;
            const uint8_t trend = w->aufwaerts;

            eb_bank_jahreswechsel(w);
            schritte = schritte && w->konjunktur < EB_KONJUNKTUR_STUFEN
                       && w->konjunktur - davor <= 1 && davor - w->konjunktur <= 1;
            drehungen += trend != w->aufwaerts;
            jahre[w->konjunktur]++;
        }
    }
    pruefe(schritte, "Konjunktur: höchstens eine Stufe im Jahr");
    for (i = 0; i < EB_KONJUNKTUR_STUFEN; i++) {
        schritte = schritte && jahre[i] > 100;
    }
    pruefe(schritte, "Konjunktur: jede Stufe kommt oft genug vor");
    printf("   (von 1520 Jahren: Krise %d, Flaute %d, normal %d, Aufschwung %d, hoch %d, "
           "%d Wenden)\n", jahre[0], jahre[1], jahre[2], jahre[3], jahre[4], drehungen);
    w->konjunktur = 0;
    pruefe(eb_bank_preise(w) == 80 && eb_bank_zins(w) == 8, "Krise: Preise 80 Prozent, Zins 8");
    w->konjunktur = EB_KONJUNKTUR_STUFEN - 1;
    pruefe(eb_bank_preise(w) == 120 && eb_bank_zins(w) == 4,
           "Hochkonjunktur: Preise 120 Prozent, Zins 4");
}

/* Zwei gleiche Welten, nur die Lage ist anders */
static void test_preise(void)
{
    eb_welt *a = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 3, &eb_pruefdaten);
    eb_welt *b = eb_welt_anlegen(&speicher_b, sizeof(speicher_b), 3, &eb_pruefdaten);
    int gut = 1, verglichen = 0;
    int i, k;

    a->konjunktur = 0;
    b->konjunktur = 4;
    eb_bank_grundpreise(a);
    eb_bank_grundpreise(b);
    for (i = 0; i < 120; i++) {
        eb_welt_tick(a);
        eb_welt_tick(b);
    }
    for (i = 0; i < a->anzahl_staedte; i++) {
        for (k = 0; k < eb_pruefdaten.anzahl_waren; k++) {
            const int krise = a->staedte[i].preis[k];
            const int hoch = b->staedte[i].preis[k];

            if (krise > 0) {
                verglichen++;
                gut = gut && krise * 120 - hoch * 80 <= 120 && hoch * 80 - krise * 120 <= 120;
            }
        }
    }
    pruefe(gut && verglichen > 100, "Konjunktur: wirkt auf alle Preise in allen Städten gleich");
}

static void test_wert(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_firma *f = &w->firmen[0];
    eb_firmenwert wert;
    eb_befehl b = {0};

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 0;
    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    eb_bank_wert(w, 0, &wert);
    pruefe(wert.summe == f->kasse && f->wert_neujahr == f->kasse,
           "Firmenwert: zu Beginn das Startkapital");
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 10, 50, 2, 40);
    pruefnetz_befehl(w, 0, EB_BEFEHL_BAHNHOF, 10, 50, 0, 0);
    b.art = EB_BEFEHL_ZUG_KAUFEN;
    b.x = 10;
    b.y = 50;
    eb_welt_befehl(w, &b);
    f->letztes_jahr[EB_POSTEN_ERLOES] = 5000;
    f->letztes_jahr[EB_POSTEN_ZUEGE] = -2000;
    f->letztes_jahr[EB_POSTEN_BAU] = -90000;
    eb_bank_wert(w, 0, &wert);
    /* 40 Gleise zu 400 und ein Bahnhof zu 5000, davon die Hälfte. Lok 8000 */
    pruefe(wert.strecke == 10500 && wert.zuege == 4000 && wert.ertrag == 15000
               && wert.anleihen == 0 && wert.summe == f->kasse + 29500,
           "Firmenwert: Strecke, Züge und fünfmal der Gewinn ohne Bau");
    f->letztes_jahr[EB_POSTEN_ZUEGE] = -9000;
    eb_bank_wert(w, 0, &wert);
    pruefe(wert.ertrag == 0, "Firmenwert: ein Verlust zählt nicht mehrfach");
    f->letztes_jahr[EB_POSTEN_ERLOES] = 2000000000;
    f->kasse = 2000000000;
    eb_bank_wert(w, 0, &wert);
    pruefe(wert.summe == 2000000000, "Firmenwert: läuft nicht über");
}

static void test_anleihen(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    eb_firma *f = &w->firmen[0];
    eb_firmenwert davor, danach;
    int32_t kosten;
    eb_befehl b = {0};
    int anzahl = 0;
    int i;

    pruefe(anleihe(w, EB_BEFEHL_ANLEIHE, 0) == EB_FALSCHE_FIRMA, "Anleihe: nur nach der Gründung");
    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    f->kasse = 100000;
    eb_bank_wert(w, 0, &davor);
    b.art = EB_BEFEHL_ANLEIHE;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten == -25000
               && eb_bank_noch_moeglich(w, 0) == 2,
           "Anleihe: 25000 Taler, bei 100000 Firmenwert sind zwei möglich");
    while (anzahl < 30 && anleihe(w, EB_BEFEHL_ANLEIHE, 0) == EB_OK) {
        anzahl++;
    }
    eb_bank_wert(w, 0, &danach);
    pruefe(anzahl == 2 && anleihe(w, EB_BEFEHL_ANLEIHE, 0) == EB_KEIN_KREDIT,
           "Anleihe: Geliehenes erhöht den Rahmen nicht, nach zweien ist Schluss");
    pruefe(davor.summe == danach.summe, "Anleihe: Leihen macht nicht reicher");
    pruefe(f->dieses_jahr[EB_POSTEN_ANLEIHEN] == 50000 && f->kasse == 150000,
           "Anleihe: hat einen eigenen Posten");
    f->anleihen[1] = 4;
    pruefe(eb_bank_jahreszins(w, f) == 2500, "Anleihe: jede behält ihren Zins");
    w->anzahl_staedte = 0;
    for (i = 0; i < 1440; i++) {
        eb_welt_tick(w);
    }
    pruefe(f->letztes_jahr[EB_POSTEN_ZINSEN] == -2500 && f->kasse == 147500,
           "Anleihe: zwölf Monate ergeben genau den Jahreszins");
    pruefe(anleihe(w, EB_BEFEHL_ANLEIHE_ZURUECK, 2) == EB_KEINE_ANLEIHE,
           "Anleihe: eine unbekannte lässt sich nicht tilgen");
    pruefe(anleihe(w, EB_BEFEHL_ANLEIHE_ZURUECK, 0) == EB_OK && f->anzahl_anleihen == 1
               && f->anleihen[0] == 4 && f->anleihen[1] == 0
               && f->kasse == 122500,
           "Anleihe: Tilgen kostet den Betrag, die anderen rücken auf");
    f->kasse = 24999;
    pruefe(anleihe(w, EB_BEFEHL_ANLEIHE_ZURUECK, 0) == EB_ZU_WENIG_GELD,
           "Anleihe: Tilgen geht nur mit genug Geld");
    f->kasse = 1000000000;
    while (anleihe(w, EB_BEFEHL_ANLEIHE, 0) == EB_OK) {
    }
    pruefe(f->anzahl_anleihen == EB_MAX_ANLEIHEN, "Anleihe: höchstens zwanzig");

    /* Rückgängig setzt die Kasse zurück und darf Geliehenes nicht verschlucken */
    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 10, 50, 2, 3);
    (void)anleihe(w, EB_BEFEHL_ANLEIHE_ZURUECK, 0);
    pruefe(pruefnetz_befehl(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_NICHTS_ZU_TUN,
           "Anleihe: Rückgängig reicht nicht hinter eine Anleihe zurück");
}

void test_bank(void)
{
    test_konjunktur();
    test_preise();
    test_wert();
    test_anleihen();
}
