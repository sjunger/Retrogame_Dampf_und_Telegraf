/* Tests für Aktien, Kurse, Dividenden und die Übernahme laufender Firmen */
#include <stdio.h>
#include <string.h>

#include "eb_bank.h"
#include "eb_boerse.h"
#include "eb_geld.h"
#include "eb_kreuzung.h"
#include "eb_pruefdaten.h"
#include "eb_stand.h"
#include "eb_standarddaten.h"
#include "eb_uebernahme.h"
#include "eb_zug.h"
#include "pruefnetz.h"
#include "test_kern.h"

#define tue pruefnetz_befehl
#define JAHR ((uint32_t)EB_TICKS_PRO_JAHR)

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

static int umladen(const eb_welt *von, eb_welt *nach)
{
    laenge = stelle = 0;
    memset(nach, 0xAA, sizeof(*nach));
    return eb_stand_speichern(von, schreiben, NULL) == EB_STAND_OK
           && eb_stand_laden(nach, von->daten, lesen, NULL) == EB_STAND_OK
           && eb_welt_pruefsumme(von) == eb_welt_pruefsumme(nach);
}

static int32_t preis; /* des letzten Geschäfts */

static uint8_t handeln(eb_welt *w, uint8_t wer, uint8_t art, uint8_t firma, uint8_t anzahl)
{
    const int32_t davor = w->firmen[wer].kasse;
    eb_befehl b = {0};
    uint8_t ergebnis;

    b.tick = w->tick;
    b.firma = wer;
    b.art = art;
    b.nummer = firma;
    b.anzahl = anzahl;
    ergebnis = eb_welt_vorschau(w, &b, &preis);
    if (eb_welt_befehl(w, &b) != ergebnis) {
        return 255;
    }
    if (ergebnis == EB_OK && art != EB_BEFEHL_UEBERNEHMEN && w->firmen[wer].kasse != davor - preis) {
        return 254;
    }
    return ergebnis;
}

#define KAUF EB_BEFEHL_AKTIEN_KAUFEN
#define VERKAUF EB_BEFEHL_AKTIEN_VERKAUFEN

static eb_welt *drei_firmen(eb_welt *speicher)
{
    eb_welt *w = eb_welt_anlegen(speicher, sizeof(*speicher), 1838, &eb_pruefdaten);
    uint8_t i;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    for (i = 0; i < 3; i++) {
        tue(w, i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
        w->firmen[i].kasse = 100000;
        eb_boerse_kurs(w, i);
    }
    return w;
}

static void test_handel(void)
{
    eb_welt *w = drei_firmen(&speicher_a);
    int32_t gezahlt;

    pruefe(w->firmen[1].kurs == 1000 && eb_boerse_frei(w, 1) == 100 && eb_boerse_preis(w, 1) == 1000,
           "Börse: 100 Aktien zu je einem Hundertstel des Firmenwerts");
    /* 1000 + 1010 + ... + 1090 = 10450, dazu 5 Prozent */
    pruefe(handeln(w, 0, KAUF, 1, 10) == EB_OK && preis == 10970 && w->firmen[1].aktien[0] == 10
               && eb_boerse_preis(w, 1) == 1100,
           "Börse: Jede gekaufte Aktie macht die nächste teurer");
    gezahlt = preis;
    pruefe(handeln(w, 0, VERKAUF, 1, 10) == EB_OK && preis == -(10450 - 520) && -preis < gezahlt
               && eb_boerse_frei(w, 1) == 100,
           "Börse: Hin und zurück kostet nur die Spesen");
    pruefe(handeln(w, 0, VERKAUF, 1, 1) == EB_KEINE_AKTIEN
               && handeln(w, 0, KAUF, 3, 1) == EB_FALSCHE_FIRMA
               && handeln(w, 0, KAUF, 9, 1) == EB_FALSCHE_FIRMA
               && handeln(w, 3, KAUF, 1, 1) == EB_FALSCHE_FIRMA
               && handeln(w, 0, KAUF, 1, 0) == EB_FALSCHER_WERT
               && handeln(w, 0, KAUF, 1, 101) == EB_FALSCHER_WERT,
           "Börse: Unmögliches wird abgelehnt");
    pruefe(handeln(w, 0, KAUF, 1, 10) == EB_OK && handeln(w, 0, KAUF, 1, 1) == EB_JAHRESGRENZE
               && handeln(w, 2, KAUF, 1, 20) == EB_OK,
           "Börse: 20 im Jahr, Verkaufen macht nichts rückgängig, jede Firma zählt für sich");
    w->firmen[0].kasse = 100;
    pruefe(handeln(w, 0, KAUF, 2, 1) == EB_ZU_WENIG_GELD, "Börse: nicht auf Pump");

    w->firmen[0].kasse = 500000;
    pruefe(handeln(w, 0, KAUF, 0, 20) == EB_OK, "Börse: eigene Aktien");
    eb_boerse_neujahr(w);
    pruefe(handeln(w, 0, KAUF, 0, 20) == EB_OK, "Börse: im neuen Jahr geht es weiter");
    eb_boerse_neujahr(w);
    pruefe(handeln(w, 0, KAUF, 0, 11) == EB_EIGENE_GENUG && handeln(w, 0, KAUF, 0, 10) == EB_OK,
           "Börse: höchstens die Hälfte der eigenen");
    pruefe(umladen(w, &speicher_b), "Börse: Aktien stehen im Spielstand");
    w->firmen[0].aktien[1] = 60;
    pruefe(!umladen(w, &speicher_b), "Börse: Mehr als 100 Aktien fallen beim Laden auf");
}

static void test_kurs(void)
{
    eb_welt *w = drei_firmen(&speicher_a);
    eb_firmenwert davor, danach;

    eb_bank_wert(w, 0, &davor);
    handeln(w, 0, KAUF, 1, 10);
    eb_bank_wert(w, 0, &danach);
    pruefe(danach.aktien == 10000 && danach.summe == davor.summe - 970,
           "Kurs: Fremde Aktien zählen zum Firmenwert, Aufschlag und Spesen nicht");
    handeln(w, 0, KAUF, 0, 10);
    eb_bank_wert(w, 0, &danach);
    pruefe(danach.aktien == 10000, "Kurs: Eigene Aktien zählen nicht zum Firmenwert");
    w->firmen[1].kasse = 300000;
    w->firmen[2].kasse = -300000;
    while (w->tick < EB_TAGE_PRO_MONAT * EB_TICKS_PRO_TAG + 20) {
        eb_welt_tick(w);
    }
    eb_bank_wert(w, 0, &danach);
    pruefe(w->firmen[1].kurs == 3000 && w->firmen[2].kurs == 10
               && w->firmen[0].kurs <= danach.summe / 90 + 1 && w->firmen[0].kurs > 900,
           "Kurs: folgt jeden Monat dem Firmenwert, mindestens 10 Taler");
    w->firmen[1].kasse = 2000000000;
    eb_boerse_kurs(w, 1);
    w->firmen[1].aktien[1] = 50;
    eb_boerse_kurs(w, 1);
    w->firmen[1].gekauft[0] = 0;
    w->firmen[0].kasse = 2000000000;
    pruefe(w->firmen[1].kurs == 40000000 && handeln(w, 0, KAUF, 1, 10) == EB_OK
               && preis > 600000000 && eb_boerse_mal(40000000, 100) == EB_BETRAG_MAX,
           "Kurs: läuft auch bei größten Beträgen nicht über");
}

static void test_dividende(void)
{
    eb_welt *w = drei_firmen(&speicher_a);
    int32_t kasse[3];
    int i;

    w->firmen[1].aktien[0] = 20;
    w->firmen[1].aktien[1] = 30;
    w->firmen[1].aktien[2] = 5;
    w->firmen[1].letztes_jahr[EB_POSTEN_ERLOES] = 60000;
    w->firmen[1].letztes_jahr[EB_POSTEN_ZUEGE] = -10000;
    w->firmen[1].letztes_jahr[EB_POSTEN_BAU] = -90000;
    for (i = 0; i < 3; i++) {
        kasse[i] = w->firmen[i].kasse;
    }
    eb_boerse_neujahr(w);
    /* 50000 Gewinn, 10 Prozent davon auf 100 Aktien: 50 je Stück */
    pruefe(w->firmen[1].kasse == kasse[1] - 70 * 50 && w->firmen[0].kasse == kasse[0] + 20 * 50
               && w->firmen[2].kasse == kasse[2] + 5 * 50
               && w->firmen[0].dieses_jahr[EB_POSTEN_DIVIDENDEN] == 1000,
           "Dividende: 10 Prozent des Betriebsgewinns, auf eigene Aktien nichts");
    w->firmen[1].kasse = 100;
    eb_boerse_neujahr(w);
    pruefe(w->firmen[1].kasse == 100, "Dividende: nur, wenn das Geld da ist");
    w->firmen[1].kasse = 100000;
    w->firmen[1].letztes_jahr[EB_POSTEN_ERLOES] = 0;
    eb_boerse_neujahr(w);
    pruefe(w->firmen[1].kasse == 100000, "Dividende: nicht bei Verlust");
}

static void test_fusion(void)
{
    eb_welt *w = drei_firmen(&speicher_a);
    eb_firma *a = &w->firmen[0];
    eb_firma *b = &w->firmen[1];
    int32_t kasse_a, kasse_b, kasse_c;
    int i;

    tue(w, 0, EB_BEFEHL_GLEIS, 30, 50, 2, 20);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 30, 50, 0, 0);
    tue(w, 1, EB_BEFEHL_GLEIS, 40, 40, 4, 20);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 40, 0, 0);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 60, 0, 0);
    {
        eb_befehl z = {0};

        z.firma = 1;
        z.art = EB_BEFEHL_ZUG_KAUFEN;
        z.x = 40;
        z.y = 40;
        eb_welt_befehl(w, &z);
        z.art = EB_BEFEHL_ZUG_FAHRPLAN;
        z.anzahl = 2;
        z.liste[0] = eb_welt_bahnhof(w, eb_karte_feld(40, 40));
        z.liste[1] = eb_welt_bahnhof(w, eb_karte_feld(40, 60));
        eb_welt_befehl(w, &z);
    }
    /* Der Zug soll unterwegs sein, wenn es passiert */
    while (w->zuege[0].zustand != EB_ZUG_FAEHRT || w->zuege[0].weg == 0) {
        eb_welt_tick(w);
    }
    a->kasse = 1000000;
    b->aktien[0] = 50;
    pruefe(handeln(w, 0, EB_BEFEHL_UEBERNEHMEN, 1, 0) == EB_KEINE_MEHRHEIT
               && handeln(w, 0, EB_BEFEHL_UEBERNEHMEN, 0, 0) == EB_NICHTS_ZU_TUN,
           "Übernahme: Die Hälfte reicht nicht");
    b->aktien[0] = 51;
    b->aktien[1] = 9;
    b->aktien[2] = 10;
    a->aktien[1] = 5;
    a->aktien[0] = 48;
    w->firmen[2].aktien[1] = 7;
    a->anzahl_anleihen = 18;
    memset(a->anleihen, 5, 18);
    b->anzahl_anleihen = 4;
    memset(b->anleihen, 7, 4);
    b->kurs = 1000;
    b->kasse = 30000;
    b->letztes_jahr[EB_POSTEN_ERLOES] = 4000;
    b->dieses_jahr[EB_POSTEN_ERLOES] = 900;
    kasse_a = a->kasse;
    kasse_b = b->kasse;
    kasse_c = w->firmen[2].kasse;
    /* 40 Aktien zu 1700 (70 vergeben) und zwei Anleihen zu viel */
    pruefe(handeln(w, 0, EB_BEFEHL_UEBERNEHMEN, 1, 0) == EB_OK && preis == 40 * 1700 + 2 * 25000
               && a->kasse == kasse_a - preis + kasse_b,
           "Übernahme: Aktionäre auszahlen, dafür kommt die Kasse mit");
    pruefe(w->firmen[2].kasse == kasse_c + 10 * 1700, "Übernahme: Auch andere Firmen werden ausgezahlt");
    pruefe(a->anzahl_anleihen == 20 && a->anleihen[19] == 7 && b->anzahl_anleihen == 0,
           "Übernahme: Anleihen gehen über, soweit Platz ist");
    pruefe(a->aktien[0] == 50 && a->aktien[1] == 0 && w->firmen[2].aktien[0] == 7
               && w->firmen[2].aktien[1] == 0 && eb_boerse_frei(w, 1) == 100,
           "Übernahme: Ihre Aktien gehen über, eigene höchstens bis zur Hälfte");
    pruefe(a->letztes_jahr[EB_POSTEN_ERLOES] == 4000 && a->dieses_jahr[EB_POSTEN_ERLOES] == 900,
           "Übernahme: Die Bücher werden zusammengelegt");
    pruefe(!b->aktiv && b->uebernommen == 1 && b->gleise == 0 && w->zuege[0].besitzer == 1
               && w->anzahl_kreuzungen == 0 && widerspruchsfrei(w) && belegung_stimmt(w)
               && umladen(w, &speicher_b),
           "Übernahme: Züge und Strecken gehören dem Käufer, die Welt bleibt gültig");
    {
        int hin = 0, her = 0;

        for (i = 0; i < 3000; i++) {
            eb_welt_tick(w);
            hin = hin || w->zuege[0].feld == eb_karte_feld(40, 60);
            her = her || (hin && w->zuege[0].feld == eb_karte_feld(40, 40));
        }
        pruefe(hin && her, "Übernahme: Der Zug fährt seinen Fahrplan weiter");
    }
    pruefe(tue(w, 1, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0) == EB_SCHON_GEGRUENDET
               && handeln(w, 0, EB_BEFEHL_UEBERNEHMEN, 1, 0) == EB_NICHTS_ZU_TUN,
           "Übernahme: Die alte Firma ist weg");

    /* Schulden der anderen Firma muss der Käufer gleich bezahlen */
    w->firmen[2].aktien[0] = 60;
    w->firmen[2].kasse = -40000;
    w->firmen[2].kurs = 10;
    a->anzahl_anleihen = 0;
    memset(a->anleihen, 0, sizeof(a->anleihen));
    a->kasse = 40639;
    pruefe(handeln(w, 0, EB_BEFEHL_UEBERNEHMEN, 2, 0) == EB_ZU_WENIG_GELD && preis == 40640,
           "Übernahme: Schulden kosten extra");
    a->kasse++;
    pruefe(handeln(w, 0, EB_BEFEHL_UEBERNEHMEN, 2, 0) == EB_OK && a->kasse == 0,
           "Übernahme: Danach sind sie bezahlt");
}

/* Viele zufällige Geschäfte: Vorschau und Buch stimmen, nichts verschwindet */
static void test_zufall(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 3, &eb_pruefdaten);
    int gezaehlt[EB_ERGEBNISSE] = {0};
    int gut = 1;
    eb_zufall z;
    int i, k;

    eb_zufall_start(&z, 5);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        tue(w, (uint8_t)i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    }
    for (i = 0; i < 20000; i++) {
        const uint8_t art = (uint8_t)(EB_BEFEHL_UEBERNEHMEN + eb_zufall_bis(&z, 3));
        const uint8_t ergebnis =
            handeln(w, (uint8_t)eb_zufall_bis(&z, 4),
                    i % 20 != 0 && art == EB_BEFEHL_UEBERNEHMEN ? (uint8_t)KAUF : art,
                    (uint8_t)eb_zufall_bis(&z, 5), (uint8_t)eb_zufall_bis(&z, 12));

        if (gut && ergebnis >= EB_ERGEBNISSE) {
            printf("   (Geschäft %d: %u)\n", i, (unsigned)ergebnis);
        }
        gut = gut && ergebnis < EB_ERGEBNISSE;
        if (gut) {
            gezaehlt[ergebnis]++;
        }
        if (i % 50 == 0) {
            eb_boerse_neujahr(w);
            for (k = 0; k < EB_MAX_FIRMEN; k++) {
                if (w->firmen[k].aktiv) {
                    w->firmen[k].kasse = (int32_t)eb_zufall_bis(&z, 60000) * 10 - 50000;
                    eb_boerse_kurs(w, (uint8_t)k);
                }
            }
            if (gut && !umladen(w, &speicher_b)) {
                printf("   (nach Geschäft %d ungültig)\n", i);
                gut = 0;
            }
        }
    }
    printf("   (gelungen %d, nicht zu haben %d, Jahresgrenze %d, kein Geld %d)\n", gezaehlt[EB_OK],
           gezaehlt[EB_KEINE_AKTIEN], gezaehlt[EB_JAHRESGRENZE], gezaehlt[EB_ZU_WENIG_GELD]);
    pruefe(gut && gezaehlt[EB_OK] > 500 && gezaehlt[EB_KEINE_AKTIEN] > 100
               && gezaehlt[EB_JAHRESGRENZE] > 50 && gezaehlt[EB_ZU_WENIG_GELD] > 20,
           "Börse: 20000 zufällige Geschäfte, die Welt bleibt gültig");
}

static const eb_spieldaten *zufallskarte(eb_spieldaten *daten)
{
    daten->karte = NULL;
    return daten;
}

/* Der Spieler tut nichts. Brinkmann hat Geld und kauft ihn auf. */
static void test_gegner_uebernimmt(void)
{
    eb_spieldaten daten = eb_standarddaten;
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, zufallskarte(&daten));
    eb_firma *ich = &w->firmen[0];
    eb_befehl b = {0};
    uint32_t zuerst = 0, mehrheit = 0;
    int gleich = 1;

    b.art = EB_BEFEHL_GRUENDEN;
    eb_welt_befehl(w, &b);
    b.firma = 1;
    b.wert = 3;
    eb_welt_befehl(w, &b);
    while (ich->aktiv && w->tick < 40 * JAHR) {
        eb_welt_tick(w);
        if (zuerst == 0 && ich->aktien[1] >= 10) {
            zuerst = w->tick;
        }
        if (mehrheit == 0 && ich->aktien[1] > 50) {
            mehrheit = w->tick;
            gleich = umladen(w, &speicher_b);
        }
    }
    printf("   (erste Aktien nach %lu Jahren, Übernahme nach %lu)\n", (unsigned long)(zuerst / JAHR),
           (unsigned long)(w->tick / JAHR));
    pruefe(!ich->aktiv && ich->uebernommen == 2 && gleich,
           "Gegner: übernimmt einen Spieler, der nichts tut");
    pruefe(zuerst > 0 && mehrheit - zuerst > JAHR, "Gegner: Dazwischen ist über ein Jahr Zeit");

    /* Dasselbe Spiel, aber der Spieler kauft nach der ersten Meldung mit */
    w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &daten);
    b.firma = 0;
    b.wert = 0;
    eb_welt_befehl(w, &b);
    b.firma = 1;
    b.wert = 3;
    eb_welt_befehl(w, &b);
    while (ich->aktiv && w->tick < 40 * JAHR) {
        eb_welt_tick(w);
        if (ich->aktien[1] >= 20 && ich->aktien[0] < 50) {
            (void)handeln(w, 0, KAUF, 0, 10);
        }
    }
    pruefe(ich->aktiv && ich->aktien[1] <= 50 && ich->aktien[0] > 0,
           "Gegner: Wer rechtzeitig eigene Aktien kauft, bleibt selbstständig");
}

void test_boerse(void)
{
    test_handel();
    test_kurs();
    test_dividende();
    test_fusion();
    test_zufall();
    test_gegner_uebernimmt();
}
