/* Tests für den Spielkern. Rückgabe 0 bedeutet: alles in Ordnung. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_crc32.h"
#include "eb_karte.h"
#include "eb_kreuzung.h"
#include "eb_kern.h"
#include "eb_pruefdaten.h"
#include "eb_standarddaten.h"
#include "eb_welt.h"
#include "eb_zufall.h"
#include "pruefnetz.h"
#include "test_kern.h"

static int fehler = 0;
eb_welt speicher_a;
eb_welt speicher_b;

void pruefe(int bedingung, const char *beschreibung)
{
    if (!bedingung) {
        fehler++;
    }
    printf("%s: %s\n", bedingung ? "ok" : "FEHLER", beschreibung);
}

static void test_zufall(void)
{
    eb_zufall z;
    int im_bereich = 1;
    int gesehen[6] = {0};
    int i;

    /* Veröffentlichte Folge von xorshift32 (13, 17, 5) mit Startwert 1 */
    eb_zufall_start(&z, 1);
    pruefe(eb_zufall_naechste(&z) == 270369U && eb_zufall_naechste(&z) == 67634689U
               && eb_zufall_naechste(&z) == 2647435461U && eb_zufall_naechste(&z) == 307599695U,
           "Zufall: bekannte Folge");

    eb_zufall_start(&z, 0);
    pruefe(eb_zufall_naechste(&z) != 0, "Zufall: Startwert 0 bleibt nicht bei 0 stehen");

    for (i = 0; i < 6000; i++) {
        const uint16_t w = eb_zufall_bis(&z, 6);

        if (w < 6) {
            gesehen[w]++;
        } else {
            im_bereich = 0;
        }
    }
    for (i = 0; i < 6; i++) {
        im_bereich = im_bereich && gesehen[i] > 800 && gesehen[i] < 1200;
    }
    pruefe(im_bereich, "Zufall: Bereich eingehalten und gleichmäßig verteilt");
    pruefe(eb_zufall_bis(&z, 0) == 0, "Zufall: Anzahl 0 ergibt 0");
}

static void test_crc32(void)
{
    static const uint8_t folge[4] = {0x12, 0x34, 0x56, 0x78};
    const uint32_t soll = eb_crc32_bytes(EB_CRC32_START, folge, 4);

    pruefe(eb_crc32_ende(eb_crc32_bytes(EB_CRC32_START, (const uint8_t *)"123456789", 9))
               == 0xCBF43926U,
           "CRC32: genormter Prüfwert");
    pruefe(eb_crc32_u32(EB_CRC32_START, 0x12345678U) == soll, "CRC32: 32 Bit als Big Endian");
    pruefe(eb_crc32_u16(eb_crc32_u16(EB_CRC32_START, 0x1234), 0x5678) == soll,
           "CRC32: 16 Bit als Big Endian");
    pruefe(eb_crc32_i32(EB_CRC32_START, -2) == eb_crc32_u32(EB_CRC32_START, 0xFFFFFFFEU),
           "CRC32: negative Zahl");
}

static void test_karte(void)
{
    uint32_t startwert;
    int arten_gueltig = 1;
    int alle_arten = 1;
    int staedte_passen = 1;
    int ebenen_leer = 1;

    for (startwert = 1; startwert <= 50; startwert++) {
        const eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), startwert,
                                            &eb_pruefdaten);
        uint32_t anzahl[8] = {0};
        uint32_t i;

        for (i = 0; i < EB_KARTE_FELDER; i++) {
            anzahl[eb_karte_art(&w->karte, (uint16_t)i)]++;
            if (w->karte.gleise[i] != 0 || w->karte.besitz[i] != 0) {
                ebenen_leer = 0;
            }
        }
        if (anzahl[6] != 0 || anzahl[7] != 0) {
            arten_gueltig = 0;
        }
        for (i = 0; i < EB_GELAENDE_ARTEN; i++) {
            if (anzahl[i] == 0) {
                alle_arten = 0;
            }
        }
        if (anzahl[EB_STADT] != w->anzahl_staedte || w->anzahl_staedte != EB_MAX_STAEDTE) {
            staedte_passen = 0;
        }
    }
    pruefe(arten_gueltig, "Karte: nur gültige Geländearten (50 Karten)");
    pruefe(alle_arten, "Karte: jede Geländeart kommt vor (50 Karten)");
    pruefe(staedte_passen, "Karte: 40 Städte auf der Karte und in der Liste (50 Karten)");
    pruefe(ebenen_leer, "Karte: Gleise und Besitz anfangs leer (50 Karten)");
}

static void test_kalender(void)
{
    eb_datum d;
    uint32_t tage = 0, monate = 0, jahre = 0;
    uint32_t i;
    int gueltig = 1;

    eb_kalender_start(&d, 1838);
    pruefe(d.tag == 1 && d.monat == 1 && d.jahr == 1838 && d.viertel == 0,
           "Kalender: beginnt am 1. Januar");
    pruefe(eb_kalender_weiter(&d) == 0 && eb_kalender_weiter(&d) == 0
               && eb_kalender_weiter(&d) == 0 && d.tag == 1,
           "Kalender: drei Ticks bleiben im selben Tag");
    pruefe(eb_kalender_weiter(&d) == EB_NEUER_TAG && d.tag == 2 && d.viertel == 0,
           "Kalender: der vierte Tick beginnt den 2. Januar");

    /* 76 Jahre, 1838 bis 1914: gegen die einfache Rechnung mit Division prüfen */
    eb_kalender_start(&d, 1838);
    for (i = 1; i <= EB_TICKS_PRO_JAHR * 76; i++) {
        const uint8_t neu = eb_kalender_weiter(&d);

        tage += (neu & EB_NEUER_TAG) != 0;
        monate += (neu & EB_NEUER_MONAT) != 0;
        jahre += (neu & EB_NEUES_JAHR) != 0;
        if (d.viertel != i % 4 || d.tag != i / 4 % 30 + 1 || d.monat != i / 120 % 12 + 1
            || d.jahr != 1838 + i / 1440) {
            gueltig = 0;
        }
    }
    pruefe(gueltig, "Kalender: jeder Tick von 1838 bis 1914 hat das richtige Datum");
    pruefe(tage == 27360 && monate == 912 && jahre == 76,
           "Kalender: Tages-, Monats- und Jahreswechsel vollzählig");
}

static void test_startkarte(void)
{
    const eb_startkarte *vorlage = eb_standarddaten.karte;
    static uint8_t gelaende[EB_KARTE_FELDER];
    eb_spieldaten daten = eb_standarddaten;
    eb_startkarte probe = *vorlage;
    eb_startstadt staedte[EB_MAX_STAEDTE];
    const eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &daten);
    uint32_t anzahl[8] = {0};
    int gleich = 1, betriebe = 0, leer = 1;
    uint32_t i;

    pruefe(vorlage->kennung == eb_startkarte_kennung(vorlage), "Startkarte: Kennung stimmt");
    for (i = 0; i < EB_KARTE_FELDER; i++) {
        anzahl[eb_karte_art(&w->karte, (uint16_t)i)]++;
        leer = leer && w->karte.gleise[i] == 0 && w->karte.besitz[i] == 0
               && !eb_karte_ausweichstelle(&w->karte, (uint16_t)i);
    }
    for (i = 0; i < w->anzahl_staedte; i++) {
        const eb_stadt *s = &w->staedte[i];

        gleich = gleich && s->ort.x == vorlage->staedte[i].ort.x
                 && s->ort.y == vorlage->staedte[i].ort.y
                 && s->betriebe == vorlage->staedte[i].betriebe
                 && labs((long)(s->einwohner - vorlage->staedte[i].einwohner)) < 500
                 && eb_karte_art(&w->karte, eb_karte_feld(s->ort.x, s->ort.y)) == EB_STADT;
        betriebe |= s->betriebe;
    }
    pruefe(gleich && w->anzahl_staedte == 40 && anzahl[EB_STADT] == 40,
           "Startkarte: 40 Städte an ihrem Ort, mit Einwohnern und Betrieben");
    pruefe(betriebe == (1 << daten.anzahl_betriebsarten) - 1, "Startkarte: jeder Betrieb kommt vor");
    pruefe(leer && anzahl[EB_FLUSS] > 1000 && anzahl[EB_BERG] > 1000 && anzahl[6] == 0 && anzahl[7] == 0,
           "Startkarte: gültiges Gelände, keine Gleise");

    /* Andere Karte, andere Kennung: Der Spielstand passt nicht mehr */
    memcpy(staedte, vorlage->staedte, sizeof(staedte));
    staedte[3].einwohner++;
    probe.staedte = staedte;
    probe.kennung = eb_startkarte_kennung(&probe);
    daten.karte = &probe;
    gleich = eb_spieldaten_kennung(&daten) != eb_spieldaten_kennung(&eb_standarddaten);
    daten.karte = NULL;
    pruefe(gleich && eb_spieldaten_kennung(&daten) != eb_spieldaten_kennung(&eb_standarddaten),
           "Startkarte: gehört zur Kennung der Spieldaten");

    /* Zu kurz, zu lang oder mitten in einer Wiederholung zu Ende */
    memcpy(gelaende, vorlage->gelaende, vorlage->groesse);
    probe = *vorlage;
    probe.gelaende = gelaende;
    daten.karte = &probe;
    probe.groesse--;
    gleich = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &daten) == NULL;
    probe.groesse = (uint16_t)(vorlage->groesse + 1);
    gelaende[vorlage->groesse] = EB_EBENE;
    gleich = gleich && eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &daten) == NULL;
    gelaende[vorlage->groesse] = EB_EBENE | EB_BIT_WIEDERHOLUNG;
    gleich = gleich && eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &daten) == NULL;
    probe = *vorlage;
    probe.anzahl_staedte = EB_MAX_STAEDTE + 1;
    pruefe(gleich && eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &daten) == NULL,
           "Startkarte: eine beschädigte wird abgelehnt");
}

static void test_spieldaten(void)
{
    const eb_spieldaten *d = &eb_pruefdaten;
    const uint32_t kennung = eb_spieldaten_kennung(d);
    eb_spieldaten kopie = *d;

    pruefe(d->startjahr == 1838 && d->startkapital == 2000000 && d->gleis[EB_BERG] == 2000
               && d->bahnhof == 5000 && d->tempo_massstab == 4,
           "Spieldaten: Einzelwerte wie in werte.txt");
    pruefe(d->anzahl_waren == 10 && d->waren[2].preis == 250 && d->waren[2].gewicht == 15
               && d->waren[0].verlust == 20 && d->waren[0].wagenpreis == 600,
           "Spieldaten: Waren wie in waren.txt");
    pruefe(d->anzahl_betriebsarten == 8 && d->betriebsarten[0].eingang[0].menge == 0
               && d->betriebsarten[4].eingang[0].ware == 2
               && d->betriebsarten[4].eingang[1].ware == 3
               && d->betriebsarten[4].ausgang.ware == 4 && d->betriebsarten[4].ausgang.menge == 4,
           "Spieldaten: Betriebe wie in betriebe.txt");
    pruefe(d->anzahl_lokarten == 5 && d->lokarten[0].bis_jahr == 1860
               && d->lokarten[4].bis_jahr == EB_KEIN_ENDE && d->lokarten[4].tempo == 100
               && d->lokarten[4].preis == 27000 && d->lokarten[4].zugkraft == 220,
           "Spieldaten: Loks wie in loks.txt");

    kopie.lokarten[4].lebensdauer++;
    pruefe(eb_spieldaten_kennung(&kopie) != kennung, "Spieldaten: Kennung erkennt andere Lok");
    kopie = *d;
    kopie.betriebsarten[7].ausgang.menge++;
    pruefe(eb_spieldaten_kennung(&kopie) != kennung,
           "Spieldaten: Kennung erkennt anderen Betrieb");
    kopie = *d;
    kopie.startkapital++;
    pruefe(eb_spieldaten_kennung(&kopie) != kennung, "Spieldaten: Kennung erkennt anderen Wert");
}

static void test_welt(void)
{
    eb_welt *a;
    eb_welt *b;
    eb_befehl befehl = {0};
    uint32_t vorher;
    int i;

    pruefe(eb_welt_anlegen(NULL, sizeof(speicher_a), 1, &eb_pruefdaten) == NULL,
           "Speicher: fehlender Block wird abgelehnt");
    pruefe(eb_welt_anlegen(&speicher_a, eb_welt_groesse() - 1, 1, &eb_pruefdaten) == NULL,
           "Speicher: zu kleiner Block wird abgelehnt");
    pruefe(eb_welt_anlegen((uint8_t *)&speicher_a + 1, eb_welt_groesse(), 1, &eb_pruefdaten) == NULL,
           "Speicher: ungerade Adresse wird abgelehnt");

    pruefe(eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, NULL) == NULL,
           "Speicher: fehlende Spieldaten werden abgelehnt");

    befehl.art = EB_BEFEHL_GRUENDEN;

    /* Unterschiedlicher Restinhalt darf keine Rolle spielen */
    memset(&speicher_a, 0x00, sizeof(speicher_a));
    memset(&speicher_b, 0xFF, sizeof(speicher_b));
    a = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    b = eb_welt_anlegen(&speicher_b, sizeof(speicher_b), 1838, &eb_pruefdaten);
    for (i = 0; i < 2000; i++) {
        eb_welt_tick(a);
        eb_welt_tick(b);
    }
    pruefe(eb_welt_pruefsumme(a) == eb_welt_pruefsumme(b),
           "Welt: gleicher Startwert, gleicher Zustand");
    pruefe(a->tick == 2000 && a->datum.jahr == 1839 && a->datum.monat == 5 && a->datum.tag == 21,
           "Welt: nach 2.000 Ticks ist der 21. Mai 1839");

    b->zufall.zustand ^= 1;
    pruefe(eb_welt_pruefsumme(a) != eb_welt_pruefsumme(b),
           "Prüfsumme: erkennt ein einzelnes geändertes Bit");

    vorher = eb_welt_pruefsumme(a);
    pruefe(eb_welt_befehl(a, &befehl) == EB_FALSCHER_TICK, "Befehl: falscher Tick wird abgelehnt");
    befehl.tick = a->tick;
    befehl.firma = EB_MAX_FIRMEN;
    pruefe(eb_welt_befehl(a, &befehl) == EB_FALSCHE_FIRMA,
           "Befehl: ungültige Firmennummer wird abgelehnt");
    befehl.firma = 1;
    befehl.art = 99;
    pruefe(eb_welt_befehl(a, &befehl) == EB_FALSCHE_FIRMA,
           "Befehl: nicht gegründete Firma darf nichts tun");
    pruefe(eb_welt_pruefsumme(a) == vorher, "Befehl: Ablehnung ändert nichts");

    befehl.art = EB_BEFEHL_GRUENDEN;
    pruefe(eb_welt_befehl(a, &befehl) == EB_OK && a->firmen[1].aktiv
               && a->firmen[1].kasse == eb_pruefdaten.startkapital && !a->firmen[0].aktiv,
           "Befehl: Gründen legt genau diese Firma mit Startkapital an");
    a->firmen[1].kasse = -5;
    vorher = eb_welt_pruefsumme(a);
    pruefe(eb_welt_befehl(a, &befehl) == EB_SCHON_GEGRUENDET,
           "Befehl: zweimal gründen wird abgelehnt");
    befehl.art = 99;
    pruefe(eb_welt_befehl(a, &befehl) == EB_UNBEKANNTER_BEFEHL,
           "Befehl: unbekannte Art wird abgelehnt");
    pruefe(eb_welt_pruefsumme(a) == vorher, "Befehl: auch diese Ablehnungen ändern nichts");
}

#define tue pruefnetz_befehl

/* Leere Ebene mit zwei gegründeten Firmen */
static eb_welt *bauplatz(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    tue(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    tue(w, 1, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    return w;
}

static void test_nachbarn(void)
{
    static const int dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    int richtig = 1;
    int x, y, r;

    for (y = 0; y < EB_KARTE_HOEHE; y++) {
        for (x = 0; x < EB_KARTE_BREITE; x++) {
            for (r = 0; r < 8; r++) {
                const int nx = x + dx[r];
                const int ny = y + dy[r];
                const int drin = nx >= 0 && ny >= 0 && nx < EB_KARTE_BREITE && ny < EB_KARTE_HOEHE;
                const uint16_t soll = drin ? (uint16_t)(ny * 256 + nx) : EB_KEIN_FELD;

                richtig = richtig
                          && eb_karte_nachbar(eb_karte_feld((uint8_t)x, (uint8_t)y), (uint8_t)r)
                                 == soll;
            }
        }
    }
    pruefe(richtig, "Karte: alle Nachbarfelder in allen Richtungen, auch am Rand");
}

static void test_bauen(void)
{
    eb_welt *w = bauplatz();
    const int32_t start = w->firmen[0].kasse;
    eb_befehl b = {0};
    int32_t kosten;
    int i;

    b.art = EB_BEFEHL_GLEIS;
    b.x = 10;
    b.y = 10;
    b.richtung = 2;
    b.laenge = 5;
    /* Preise laut tests/daten/werte.txt: Ebene 400, Berg 2000 */
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten == 2000
               && w->firmen[0].kasse == start && w->karte.gleise[eb_karte_feld(10, 10)] == 0,
           "Vorschau: 5 Felder Ebene kosten 2.000 Taler, nichts wird gebaut");
    pruefe(eb_welt_befehl(w, &b) == EB_OK && w->firmen[0].kasse == start - 2000
               && w->firmen[0].gleise == 5,
           "Gleis: gebaut und bezahlt");
    pruefe(w->karte.gleise[eb_karte_feld(10, 10)] == 4 && w->karte.gleise[eb_karte_feld(11, 10)] == 68
               && w->karte.gleise[eb_karte_feld(15, 10)] == 64
               && eb_karte_besitzer(&w->karte, eb_karte_feld(15, 10)) == 1,
           "Gleis: beide Enden verbunden, Felder gehören der Firma");
    pruefe(eb_welt_befehl(w, &b) == EB_NICHTS_ZU_TUN && w->firmen[0].kasse == start - 2000,
           "Gleis: zweimal bauen kostet nichts und wird abgelehnt");
    b.laenge = 7;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten == 800,
           "Gleis: beim Verlängern zählen nur die neuen Stücke");

    b.richtung = 3;
    b.laenge = 1;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten == 560,
           "Gleis: schräg kostet das 1,4-fache");
    w->karte.gelaende[eb_karte_feld(10, 11)] = EB_BERG;
    b.richtung = 4;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten == 1200,
           "Gleis: von der Ebene in den Berg zählt der Mittelwert");

    pruefe(tue(w, 1, EB_BEFEHL_GLEIS, 12, 8, 4, 2) == EB_FREMDER_BESITZ
               && w->karte.gleise[eb_karte_feld(12, 8)] == 0,
           "Gleis: fremdes Feld wird abgelehnt, auch der Anfang bleibt leer");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS, 250, 20, 2, 6) == EB_AUSSERHALB
               && tue(w, 0, EB_BEFEHL_GLEIS, 250, 20, 2, 5) == EB_OK,
           "Gleis: bis zum Kartenrand, aber nicht darüber");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS, 5, 5, 8, 1) == EB_FALSCHER_WERT
               && tue(w, 0, EB_BEFEHL_GLEIS, 5, 5, 0, 0) == EB_FALSCHER_WERT
               && tue(w, 0, EB_BEFEHL_GLEIS, 5, 192, 0, 1) == EB_AUSSERHALB,
           "Gleis: unsinnige Angaben werden abgelehnt");

    pruefe(tue(w, 0, EB_BEFEHL_GLEIS, 30, 30, 3, 1) == EB_OK
               && tue(w, 0, EB_BEFEHL_GLEIS, 31, 30, 5, 1) == EB_GLEIS_KREUZT
               && tue(w, 1, EB_BEFEHL_GLEIS, 30, 31, 1, 1) == EB_GLEIS_KREUZT,
           "Gleis: schräge Kreuzung zwischen Feldern wird abgelehnt");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS, 30, 30, 2, 1) == EB_OK
               && tue(w, 0, EB_BEFEHL_GLEIS, 30, 28, 4, 4) == EB_OK,
           "Gleis: Abzweigung und Kreuzung auf einem Feld sind erlaubt");

    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF, 50, 50, 0, 0) == EB_KEIN_GLEIS,
           "Bahnhof: braucht ein Gleis");
    pruefe(tue(w, 1, EB_BEFEHL_BAHNHOF, 10, 10, 0, 0) == EB_FREMDER_BESITZ,
           "Bahnhof: nicht auf fremdem Gleis");
    i = (int)w->firmen[0].kasse;
    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF, 10, 10, 0, 0) == EB_OK && w->firmen[0].kasse == i - 5000
               && eb_welt_bahnhof(w, eb_karte_feld(10, 10)) == 0
               && eb_welt_bahnhof(w, eb_karte_feld(11, 10)) == EB_MAX_BAHNHOEFE,
           "Bahnhof: gebaut und bezahlt");
    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF, 10, 10, 0, 0) == EB_NICHTS_ZU_TUN,
           "Bahnhof: höchstens einer je Feld");
    tue(w, 0, EB_BEFEHL_BAHNHOF, 12, 10, 0, 0);

    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 10, 10, 2, 1) == EB_BAHNHOF_IM_WEG,
           "Abriss: das letzte Gleis am Bahnhof bleibt");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 11, 10, 2, 2) == EB_BAHNHOF_IM_WEG
               && tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 11, 10, 2, 1) == EB_OK,
           "Abriss: Bahnhof mitten in der Strecke darf nicht frei stehen");
    pruefe(tue(w, 1, EB_BEFEHL_GLEIS_ABRISS, 12, 10, 2, 3) == EB_FREMDER_BESITZ
               && tue(w, 1, EB_BEFEHL_BAHNHOF_ABRISS, 12, 10, 0, 0) == EB_FREMDER_BESITZ,
           "Abriss: fremdes Eigentum ist geschützt");
    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, 10, 10, 0, 0) == EB_OK
               && tue(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, 10, 10, 0, 0) == EB_NICHTS_ZU_TUN
               && eb_welt_bahnhof(w, eb_karte_feld(12, 10)) == 1,
           "Abriss: Bahnhof weg, der andere behält seine Nummer");
    i = (int)w->firmen[0].kasse;
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 9, 10, 2, 2) == EB_OK && w->firmen[0].kasse == i - 50
               && eb_karte_besitzer(&w->karte, eb_karte_feld(10, 10)) == 0
               && tue(w, 1, EB_BEFEHL_GLEIS, 10, 8, 4, 2) == EB_OK,
           "Abriss: Lücken sind erlaubt, freie Felder darf jeder bebauen");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 100, 100, 2, 9) == EB_NICHTS_ZU_TUN,
           "Abriss: wo nichts ist, wird abgelehnt");

    w->firmen[0].kasse = 399;
    b.x = 60;
    b.y = 60;
    b.richtung = 2;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_ZU_WENIG_GELD && kosten == 400
               && eb_welt_befehl(w, &b) == EB_ZU_WENIG_GELD && w->firmen[0].kasse == 399,
           "Geld: ein Taler zu wenig, die Vorschau nennt trotzdem den Preis");
    w->firmen[0].kasse = 400;
    pruefe(eb_welt_befehl(w, &b) == EB_OK && w->firmen[0].kasse == 0, "Geld: es reicht genau");

    w = bauplatz();
    tue(w, 0, EB_BEFEHL_GLEIS, 0, 50, 2, 200);
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        tue(w, 0, EB_BEFEHL_BAHNHOF, (uint8_t)(i * 2), 50, 0, 0);
    }
    pruefe(w->bahnhoefe[EB_MAX_BAHNHOEFE - 1].besitzer == 1
               && tue(w, 0, EB_BEFEHL_BAHNHOF, 199, 50, 0, 0) == EB_ZU_VIELE_BAHNHOEFE,
           "Bahnhof: nach 96 ist Schluss");
    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, 14, 50, 0, 0) == EB_OK
               && tue(w, 0, EB_BEFEHL_BAHNHOF, 199, 50, 0, 0) == EB_OK
               && eb_welt_bahnhof(w, eb_karte_feld(199, 50)) == 7,
           "Bahnhof: ein freier Platz wird wieder benutzt");
}

/* Prüft, ob Karte, Bahnhofsliste und Firmen zusammenpassen */
int widerspruchsfrei(const eb_welt *w)
{
    uint32_t gleise[EB_MAX_FIRMEN + 1] = {0};
    int bahnhoefe = 0;
    int gut = 1;
    uint32_t i;
    uint8_t r;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        const uint16_t feld = (uint16_t)i;
        const uint8_t besitzer = eb_karte_besitzer(&w->karte, feld);

        gut = gut && besitzer <= EB_KREUZUNG &&
              (besitzer != 0)
                  == (w->karte.gleise[i] != 0 || eb_karte_leitung(&w->karte, feld));
        for (r = 0; r < 4; r++) { /* jedes Stück nur von einer Seite zählen */
            const uint16_t n = eb_karte_nachbar(feld, r);
            const int hier = (w->karte.gleise[i] >> r) & 1;

            if (n == EB_KEIN_FELD) {
                gut = gut && !hier;
                continue;
            }
            gut = gut && hier == ((w->karte.gleise[n] >> (r + 4)) & 1);
            if (hier) {
                const uint8_t firma = eb_kreuzung_besitzer(w, feld, r);

                gleise[firma]++;
                gut = gut && eb_kreuzung_besitzer(w, n, (uint8_t)(r + 4)) == firma;
            }
            if (hier && r == 1) { /* Nordost gegen Südost vom Feld darüber */
                gut = gut && ((w->karte.gleise[eb_karte_nachbar(feld, 0)] >> 3) & 1) == 0;
            }
        }
        if (eb_karte_bahnhof(&w->karte, feld)) {
            const uint8_t nr = eb_welt_bahnhof(w, feld);

            bahnhoefe++;
            gut = gut && nr < EB_MAX_BAHNHOEFE && w->bahnhoefe[nr].besitzer == besitzer
                  && besitzer != 0;
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        bahnhoefe -= w->bahnhoefe[i].besitzer != 0;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        gut = gut && gleise[i + 1] == w->firmen[i].gleise && w->firmen[i].kasse >= 0;
    }
    return gut && bahnhoefe == 0 && eb_kreuzung_gueltig(w);
}

/* Viele zufällige Befehle auf engem Raum, damit sich alles in die Quere kommt */
static void test_bauen_zufall(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 7, &eb_pruefdaten);
    int gezaehlt[EB_ERGEBNISSE] = {0};
    int kreuzungen = 0; /* so oft kam eine dazu */
    int gut = 1;
    int preis_stimmt = 1;
    int ablehnung_ohne_folgen = 1;
    eb_zufall z;
    int i;

    eb_zufall_start(&z, 99);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        tue(w, (uint8_t)i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    }
    for (i = 0; i < 20000; i++) {
        const uint8_t firma = (uint8_t)eb_zufall_bis(&z, EB_MAX_FIRMEN);
        const int32_t vorher = w->firmen[firma].kasse;
        const int genau = i % 50 == 0;
        int32_t kosten;
        uint8_t vorschau, ergebnis, davor;
        eb_befehl b = {0};

        b.tick = w->tick;
        b.firma = firma;
        b.art = (uint8_t)(EB_BEFEHL_GLEIS + eb_zufall_bis(&z, 6));
        b.x = (uint8_t)eb_zufall_bis(&z, 24);
        b.y = (uint8_t)eb_zufall_bis(&z, 24);
        b.richtung = (uint8_t)eb_zufall_bis(&z, 8);
        b.laenge = (uint8_t)(1 + eb_zufall_bis(&z, 6));

        if (genau) {
            speicher_b = *w;
        }
        davor = w->anzahl_kreuzungen;
        vorschau = eb_welt_vorschau(w, &b, &kosten);
        ergebnis = eb_welt_befehl(w, &b);
        gezaehlt[ergebnis]++;
        kreuzungen += w->anzahl_kreuzungen > davor;
        preis_stimmt = preis_stimmt && vorschau == ergebnis
                       && w->firmen[firma].kasse == vorher - (ergebnis == EB_OK ? kosten : 0);
        if (genau) {
            gut = gut && widerspruchsfrei(w);
            if (ergebnis != EB_OK) {
                ablehnung_ohne_folgen = ablehnung_ohne_folgen
                                        && eb_welt_pruefsumme(w) == eb_welt_pruefsumme(&speicher_b);
            }
        }
    }
    pruefe(gut && widerspruchsfrei(w), "Zufallsbau: Karte, Listen und Firmen passen zusammen");
    pruefe(preis_stimmt, "Zufallsbau: Vorschau und Abrechnung stimmen immer überein");
    pruefe(ablehnung_ohne_folgen, "Zufallsbau: Ablehnungen ändern nichts");
    pruefe(gezaehlt[EB_OK] > 500 && gezaehlt[EB_FREMDER_BESITZ] > 100
               && gezaehlt[EB_GLEIS_KREUZT] > 10 && gezaehlt[EB_BAHNHOF_IM_WEG] > 10
               && gezaehlt[EB_AUSSERHALB] > 100
               && gezaehlt[EB_ZU_DICHT] > 10 && gezaehlt[EB_NUR_QUER] > 100
               && kreuzungen > 20,
           "Zufallsbau: Erfolge und alle wichtigen Ablehnungen kommen vor");
}

/* Nach "Rückgängig" muss die Welt genau dieselbe sein wie vor dem Auftrag */
static void test_rueckgaengig(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 11, &eb_pruefdaten);
    eb_zufall z;
    eb_befehl b;
    int arten[EB_BEFEHL_AUSWEICHE_ABRISS + 1] = {0};
    int gleich = 1, netz_gleich = 1, bleibt = 1;
    int doppelt = 0;
    int32_t kosten;
    uint32_t vorher, knoten;
    int i;

    eb_zufall_start(&z, 5);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        pruefnetz_befehl(w, (uint8_t)i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    }
    for (i = 0; i < 2000; i++) {
        uint8_t ergebnis;

        memset(&b, 0, sizeof(b));
        b.firma = (uint8_t)eb_zufall_bis(&z, 4);
        b.art = (uint8_t)(EB_BEFEHL_GLEIS + eb_zufall_bis(&z, 6));
        b.x = (uint8_t)(20 + 40 * b.firma + eb_zufall_bis(&z, 9)); /* jede Firma für sich */
        b.y = (uint8_t)(60 + eb_zufall_bis(&z, 9));
        b.richtung = (uint8_t)eb_zufall_bis(&z, 8);
        b.laenge = (uint8_t)(1 + eb_zufall_bis(&z, 5));
        b.tick = w->tick;
        vorher = eb_welt_pruefsumme(w);
        knoten = w->netz.anzahl;
        ergebnis = eb_welt_befehl(w, &b);
        if (ergebnis == EB_OK) {
            const uint8_t art = b.art;

            /* Manchmal ein zweites Stück, das zum selben Auftrag gehört */
            if (art <= EB_BEFEHL_GLEIS_ABRISS && (i & 1) != 0) {
                b.nummer = 1;
                b.richtung = (uint8_t)eb_zufall_bis(&z, 8);
                doppelt += eb_welt_befehl(w, &b) == EB_OK;
            }
            if (i % 3 == 0) {
                continue; /* bleibt stehen, damit sich das Netz verändert */
            }
            b.art = EB_BEFEHL_RUECKGAENGIG;
            gleich = gleich && eb_welt_befehl(w, &b) == EB_OK && eb_welt_pruefsumme(w) == vorher;
            netz_gleich = netz_gleich && w->netz.anzahl == knoten && widerspruchsfrei(w);
            arten[art]++;
            bleibt = bleibt && eb_welt_befehl(w, &b) == EB_NICHTS_ZU_TUN;
        }
        if (i % 20 == 0) {
            eb_welt_tick(w);
        }
    }
    pruefe(gleich, "Rückgängig: Welt ist genau wie vorher");
    pruefe(netz_gleich, "Rückgängig: Streckennetz passt wieder zur Karte");
    pruefe(bleibt, "Rückgängig: geht nur einmal");
    pruefe(arten[EB_BEFEHL_GLEIS] > 50 && arten[EB_BEFEHL_GLEIS_ABRISS] > 20 && doppelt > 20,
           "Rückgängig: Bau, Abriss und zweiteilige Aufträge kamen vor");
    printf("   (%d Bauten, %d Abrisse, %d zweiteilig)\n", arten[EB_BEFEHL_GLEIS],
           arten[EB_BEFEHL_GLEIS_ABRISS], doppelt);

    /* Nur im selben Tick, nur für die eigene Firma */
    w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    pruefnetz_befehl(w, 1, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    pruefe(pruefnetz_befehl(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_NICHTS_ZU_TUN,
           "Rückgängig: ohne Bauauftrag nichts zu tun");
    pruefe(pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 0, 100, 2, 255) == EB_OK,
           "Rückgängig: Gleis über die ganze Karte");
    pruefe(pruefnetz_befehl(w, 1, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_NICHTS_ZU_TUN,
           "Rückgängig: nicht für fremde Aufträge");
    memset(&b, 0, sizeof(b));
    b.tick = w->tick;
    b.art = EB_BEFEHL_RUECKGAENGIG;
    pruefe(eb_welt_vorschau(w, &b, &kosten) == EB_OK && kosten < 0
               && eb_welt_befehl(w, &b) == EB_OK && w->firmen[0].gleise == 0
               && w->firmen[0].kasse == eb_pruefdaten.startkapital,
           "Rückgängig: Geld ist vollständig zurück");
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 10, 100, 2, 5);
    /* Jeden Bau an Halteplätzen zurücknehmen und dann wirklich ausführen */
    gleich = 1;
    /* Gleis und zweites Gleis von (12, 100) nach (16, 100) */
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 10, 100, 2, 10);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 12, 100, 1, 1);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 13, 99, 2, 2);
    pruefnetz_befehl(w, 0, EB_BEFEHL_GLEIS, 15, 99, 3, 1);
    for (i = EB_BEFEHL_BAHNHOF; i <= EB_BEFEHL_AUSWEICHE_ABRISS; i++) {
        vorher = eb_welt_pruefsumme(w);
        gleich = gleich && pruefnetz_befehl(w, 0, (uint8_t)i, 12, 100, 0, 0) == EB_OK
                 && eb_welt_pruefsumme(w) != vorher
                 && pruefnetz_befehl(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_OK
                 && eb_welt_pruefsumme(w) == vorher && widerspruchsfrei(w)
                 && pruefnetz_befehl(w, 0, (uint8_t)i, 12, 100, 0, 0) == EB_OK;
    }
    pruefe(gleich, "Rückgängig: Bahnhof und Ausweichstelle, Bau und Abriss");
    eb_welt_tick(w);
    pruefe(pruefnetz_befehl(w, 0, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0) == EB_NICHTS_ZU_TUN,
           "Rückgängig: nicht mehr, wenn die Zeit weiterläuft");
}

/* Die langsamen Teile hängen nicht voneinander ab. Mit einer Gruppennummer
   läuft nur diese, dann lassen sich mehrere gleichzeitig starten. */
static const struct {
    int gruppe;
    void (*test)(void);
} tests[] = {
    {1, test_zufall},     {1, test_crc32},         {1, test_karte},        {1, test_kalender},
    {1, test_spieldaten}, {1, test_startkarte},
    {1, test_welt},          {1, test_nachbarn},     {1, test_bauen},
    {1, test_bauen_zufall}, {1, test_rueckgaengig}, {1, test_zug},         {1, test_stadt},
    {1, test_geld},       {1, test_nachricht},     {1, test_kreuzung},     {2, test_gegner},
    {3, test_telegraf},   {3, test_bank},          {2, test_boerse},       {4, test_stand},
    {5, test_wegsuche},     {5, test_rang},          {5, test_szenario},
};

int main(int argc, char *argv[])
{
    const int gruppe = argc > 1 ? atoi(argv[1]) : 0; /* 0 = alle */
    size_t i;

    pruefe(eb_kern_regelstand() == EB_REGELSTAND, "Kern und Header haben denselben Regelstand");
    pruefe(gruppe >= 0 && gruppe <= 5, "Diese Testgruppe gibt es");
    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        if (gruppe == 0 || tests[i].gruppe == gruppe) {
            tests[i].test();
        }
    }
    return fehler == 0 ? 0 : 1;
}
