/* Spielt das Kapitel "Die erste Strecke" aus dem Handbuch durch, mit Maus und
   Tasten wie ein Spieler. Dabei entstehen die Bilder für beide Sprachen und
   die Datei werte.json mit allen Zahlen, die das Kapitel nennt.

     handbuchbilder Ordner

   Geht ein Schritt nicht wie beschrieben, endet das Programm mit einem Fehler:
   Dann passt die Anleitung nicht mehr zum Spiel. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_auslastung.h"
#include "eb_bild.h"
#include "eb_fenster.h"
#include "eb_geld.h"
#include "eb_kacheln.h"
#include "eb_lokbild.h"
#include "eb_menue.h"
#include "eb_nachricht.h"
#include "eb_overlay.h"
#include "eb_spiel.h"
#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "eb_szene.h"
#include "eb_zugfenster.h"
#include "png.h"

/* Diese beiden Städte verbindet das Kapitel, start liegt im ersten Bild */
#define START 6
#define ZIEL 3 /* Düsseldorf und Elberfeld-Barmen, siehe daten/karte/staedte.txt */
/* Wagen für den ersten Zug: Ware und Anzahl, hier Post und Passagiere */
#define WAREN 2
static const uint8_t wagen[WAREN][2] = {{0, 3}, {1, 3}};

static eb_welt w;
static eb_spiel s;
static eb_auslastung auslastung;
static const char *ordner;
static const char *sprache;

static void muss(int bedingung, const char *schritt)
{
    if (!bedingung) {
        fprintf(stderr, "Handbuch, Kapitel 3, stimmt nicht mehr: %s\n", schritt);
        exit(1);
    }
}

/* --- Bilder --- */

static void schreiben(const char *name, const uint8_t *punkte, int breite, int hoehe)
{
    static uint8_t farben[EB_BILD_FARBEN][3];
    char pfad[1024];
    int i, k;

    for (i = 0; i < EB_BILD_FARBEN; i++) {
        for (k = 0; k < 3; k++) {
            farben[i][k] = eb_bild_farbe((uint8_t)i)[k];
        }
    }
    muss(snprintf(pfad, sizeof(pfad), "%s/%s.png", ordner, name) < (int)sizeof(pfad),
         "Name des Ordners ist zu lang");
    if (png_schreiben(pfad, punkte, EB_BILD_BREITE, breite, hoehe,
                      (const uint8_t (*)[3])farben, EB_BILD_FARBEN, NULL) != 0) {
        exit(1);
    }
}

static void ausschnitt(const char *name, int x, int y, int breite, int hoehe, uint8_t mit_zeiger)
{
    char lang[64];

    muss(snprintf(lang, sizeof(lang), "%s-%s", name, sprache) < (int)sizeof(lang),
         "Name eines Bildes ist zu lang");
    eb_bild_zeichnen(&s, mit_zeiger);
    schreiben(lang, &eb_bild[y][x], breite, hoehe);
}

/* Titelseite und Loks. Darin steht kein Text, sie gelten für beide Sprachen. */
static void gemeinsame_bilder(void)
{
    const eb_flaeche f = {&eb_bild[0][0], EB_BILD_BREITE, 0, EB_BILD_HOEHE};
    char name[16];
    int i, breite;

    eb_szene_titelbild(&eb_bild[0][0]);
    schreiben("titel", &eb_bild[0][0], EB_TITELBILD_BREITE, EB_TITELBILD_HOEHE);
    for (i = 0; i < EB_LOKBILDER; i++) {
        memset(eb_bild, EB_FARBE_PAPIER, (size_t)EB_BILD_BREITE * EB_BILD_HOEHE);
        breite = eb_lokbild_lok(&f, 196, 40, (uint8_t)i);
        muss(breite > 0 && breite < 190, "Ein Lokbild ist zu breit");
        snprintf(name, sizeof(name), "lok-%d", i);
        schreiben(name, &eb_bild[2][198 - breite - 4], breite + 6, 40);
    }
}

static void fensterbild(const char *name)
{
    int x = eb_fenster_x(&s), y = eb_fenster_y(&s);
    int breite = EB_FENSTER_BREITE, hoehe = eb_fenster_hoehe(&s);

    if (s.fenster == EB_FENSTER_ZEITUNG) { /* die ganze Seite, mit Kopf und Bild */
        x -= 6;
        y -= EB_ZEITUNG_OBEN;
        breite += 12;
        hoehe += EB_ZEITUNG_OBEN + EB_ZEITUNG_UNTEN;
    } else if (s.fenster == EB_FENSTER_ZUG || s.fenster == EB_FENSTER_KAUF) {
        hoehe += EB_BILD_ABSTAND + EB_BILDHOEHE; /* darunter steht der Zug */
    }
    ausschnitt(name, x, y, breite, hoehe, 0);
}

/* --- Bedienung --- */

static void druecken(void)
{
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
}

static void im_fenster(int x, int y)
{
    eb_spiel_maus(&s, (int16_t)(eb_fenster_x(&s) + x), (int16_t)(eb_fenster_y(&s) + y));
    druecken();
}

static void auf_stadt(uint8_t stadt)
{
    const eb_ort *ort = &w.staedte[stadt].ort;
    const int halb = 1 << (s.ansicht.stufe - 1);
    const int x = (ort->x << s.ansicht.stufe) + halb - s.ansicht.karte_x;
    const int y = (ort->y << s.ansicht.stufe) + halb - s.ansicht.karte_y + EB_LEISTE_HOEHE;

    muss(x > 30 && x < EB_BILD_BREITE - 10 && y > EB_LEISTE_HOEHE + 5
             && y < EB_BILD_HOEHE - EB_LEISTE_HOEHE - EB_FAHRPLAN_HOEHE - 5,
         "Eine der beiden Städte liegt nicht im Bild");
    eb_spiel_maus(&s, (int16_t)x, (int16_t)y);
}

/* Einen Tick weiter, mit denselben Aufrufen wie im Spiel */
static void tick(void)
{
    const uint32_t vorher = w.tick;
    int i;

    for (i = 0; i < 100 && w.tick == vorher; i++) {
        eb_spiel_zeit(&s, 5);
    }
    muss(w.tick != vorher || s.fenster == EB_FENSTER_ZEITUNG, "Die Zeit läuft nicht");
}

/* Bei einem frühen Zieljahr folgt auf die Zeitung noch die Auswertung */
static void zeitung_weglegen(void)
{
    while (s.fenster >= EB_FENSTER_ZEITUNG) {
        eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    }
}

/* Für Kapitel 10: Das bringt ein voller Wagen zum Grundpreis, je Ware für drei
   Entfernungen, erst mit einer langsamen, dann mit einer schnellen Lok */
static void ertrag_schreiben(FILE *werte)
{
    static const uint8_t felder[3] = {25, 50, 100};
    static eb_welt probe;
    const eb_spieldaten *d = w.daten;
    const uint16_t tempo[2] = {d->lokarten[0].tempo, d->lokarten[4].tempo};
    int i, k;

    probe = w;
    probe.staedte[0].ort.x = 10;
    probe.staedte[0].ort.y = probe.staedte[1].ort.y = 10;
    fprintf(werte, "  \"ertrag_tempo\": [%u, %u],\n  \"ertrag_felder\": [%u, %u, %u],\n  \"ertrag\": [",
            (unsigned)tempo[0], (unsigned)tempo[1], (unsigned)felder[0], (unsigned)felder[1],
            (unsigned)felder[2]);
    for (i = 0; i < d->anzahl_waren; i++) {
        fprintf(werte, "%s", i == 0 ? "[" : ", [");
        for (k = 0; k < 6; k++) {
            const uint32_t je_tag = (uint32_t)tempo[k / 3] * d->tempo_massstab * EB_TICKS_PRO_TAG;
            const uint32_t tage = ((uint32_t)felder[k % 3] * 256 + je_tag / 2) / je_tag;

            probe.staedte[1].ort.x = (uint8_t)(10 + felder[k % 3]);
            fprintf(werte, "%s%ld", k == 0 ? "" : ", ",
                    (long)eb_geld_erloes(&probe, (uint8_t)i, 100, 0, 1, (uint16_t)tage,
                                         d->waren[i].preis));
        }
        fprintf(werte, "]");
    }
    fprintf(werte, "],\n");
}

/* Zeile "Ergebnis" im letzten Jahresabschluss, gerechnet wie in der Zeitung */
static int32_t jahresergebnis(void)
{
    const int32_t *posten = w.firmen[0].letztes_jahr;
    int32_t summe = posten[EB_POSTEN_DIVIDENDEN];
    int i;

    for (i = 0; i < EB_POSTEN_ANLEIHEN; i++) {
        summe += posten[i];
    }
    return summe;
}

/* --- Das Kapitel --- */

static void spielen(FILE *werte)
{
    const eb_firma *f = &w.firmen[0];
    const eb_zug *zug = &w.zuege[0];
    const eb_stadt *a = &w.staedte[START];
    const eb_stadt *b = &w.staedte[ZIEL];
    int32_t vorher, gleis, bahnhoefe, kauf, umbau, ankunft_erloes;
    uint32_t abfahrt, reise;
    uint16_t tonnen = 0;
    uint8_t unterwegs = 0; /* 1 = Bild auf halbem Weg ist fertig */
    int i, k;

    /* Neues Spiel */
    muss(eb_spielstand_neue_welt(&w, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER), "Die Spielwelt entsteht nicht");
    s.auslastung = &auslastung;
    muss(eb_spiel_start(&s, &w, 0, EB_BILD_BREITE, EB_BILD_HOEHE), "Die Texte sind fehlerhaft");
    eb_spiel_sprache(&s, sprache[0] == 'e');
    s.mit_ton = 1;
    s.lautstaerke = 3;
    eb_menue_start(&s);
    s.stufe = EB_STUFE_LEICHT;
    s.gegner = 1; /* so sieht es im Spiel aus, gespielt wird hier ohne */
    fensterbild("menue");
    ausschnitt("startbild", 0, 0, EB_BILD_BREITE, EB_BILD_HOEHE, 0); /* für die Projektseite */
    s.gegner = 0;
    im_fenster(150, 66);
    muss(s.fenster == EB_FENSTER_ETAPPE && !s.kein_spiel, "Neues Spiel beginnen");
    fensterbild("aufgaben");
    im_fenster(240, 156);
    muss(s.fenster == EB_FENSTER_KEINES, "Aufgaben schließen");
    if (werte != NULL) {
        fprintf(werte, "{\n  \"start\": %d,\n  \"ziel\": %d,\n  \"kasse_anfang\": %ld,\n", START, ZIEL,
                (long)f->kasse);
        /* Grenzen, die nicht in daten/ stehen */
        fprintf(werte, "  \"max_wagen\": %d,\n  \"max_halte\": %d,\n  \"max_zuege\": %d,\n", EB_MAX_WAGEN,
                EB_MAX_HALTE, EB_MAX_ZUEGE);
        fprintf(werte, "  \"anleihen_max\": %d,\n", EB_MAX_ANLEIHEN);
        fprintf(werte, "  \"aktien\": %d,\n", EB_AKTIEN);
        ertrag_schreiben(werte);
        fprintf(werte, "  \"plaetze_hand\": %d,\n  \"plaetze_auto\": %d,\n  \"pleite_jahre\": %d,\n",
                EB_PLAETZE_HAND, EB_PLAETZE - EB_PLAETZE_HAND, EB_PLEITE_JAHRE);
        fprintf(werte, "  \"einwohner_start\": %ld,\n  \"einwohner_ziel\": %ld,\n",
                (long)a->einwohner, (long)b->einwohner);
        fprintf(werte, "  \"betriebe_start\": %u,\n  \"betriebe_ziel\": %u,\n", a->betriebe,
                b->betriebe);
    }

    /* Umsehen: Stadt anklicken, eine Stufe weiter weg */
    auf_stadt(START);
    ausschnitt("start", 0, 0, EB_BILD_BREITE, EB_BILD_HOEHE, 1);
    druecken();
    muss(s.fenster == EB_FENSTER_STADT && s.fenster_stadt == START, "Klick auf die Stadt");
    fensterbild("stadt");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_taste(&s, EB_TASTE_WEITER);

    /* Gleis von Stadt zu Stadt */
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS);
    muss(s.werkzeug == EB_WERKZEUG_GLEIS, "Taste für das Gleis");
    vorher = f->kasse;
    auf_stadt(START);
    eb_spiel_klick(&s, 1);
    auf_stadt(ZIEL);
    ausschnitt("gleis", 175, 100, 460, 200, 1);
    eb_spiel_klick(&s, 0);
    gleis = vorher - f->kasse;
    muss(gleis > 0, "Gleis in einem Zug von Stadt zu Stadt bauen");

    /* An jedem Ende ein Bahnhof */
    vorher = f->kasse;
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_BAHNHOF);
    auf_stadt(START);
    druecken();
    auf_stadt(ZIEL);
    ausschnitt("bahnhof", 340, 100, 300, 170, 1);
    druecken();
    bahnhoefe = vorher - f->kasse;
    muss(w.bahnhoefe[0].stadt == START && w.bahnhoefe[1].stadt == ZIEL
             && bahnhoefe == 2 * (int32_t)w.daten->bahnhof,
         "Zwei Bahnhöfe bauen");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    muss(s.werkzeug == EB_WERKZEUG_HAND && s.fenster == EB_FENSTER_KEINES, "Werkzeug weglegen");

    /* Was lohnt sich? */
    auf_stadt(START);
    druecken();
    if (s.fenster != EB_FENSTER_BAHNHOF) {
        im_fenster(250, 5);
    }
    muss(s.fenster == EB_FENSTER_BAHNHOF && s.fenster_bahnhof == 0, "Reiter Bahnhof");
    fensterbild("bahnhof-fenster");
    for (i = 0; i < WAREN; i++) {
        muss((a->angebot[wagen[i][0]] > 0 && b->bedarf[wagen[i][0]] > 0),
             "Eine der Waren lohnt sich hier nicht");
    }
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);

    /* Lok kaufen */
    vorher = f->kasse;
    eb_spiel_taste(&s, EB_TASTE_ZUEGE);
    muss(s.fenster == EB_FENSTER_ZUEGE, "Taste für die Züge");
    im_fenster(40, 155);
    muss(s.fenster == EB_FENSTER_KAUF && s.fenster_bahnhof == 0, "Zug kaufen");
    fensterbild("kauf");
    im_fenster(270, 50);
    muss(s.fenster == EB_FENSTER_ZUG && zug->besitzer == 1, "Lok kaufen");
    kauf = vorher - f->kasse;

    /* Wagen: + in der linken Spalte, je Ware eine Zeile */
    vorher = f->kasse;
    for (i = 0; i < WAREN; i++) {
        for (k = 0; k < wagen[i][1]; k++) {
            im_fenster(125, 70 + 11 * wagen[i][0]);
        }
        tonnen = (uint16_t)(tonnen + wagen[i][1] * w.daten->waren[wagen[i][0]].gewicht);
    }
    fensterbild("wagen");
    muss(tonnen <= w.daten->lokarten[zug->lokart].zugkraft, "Der Zug ist zu schwer");
    im_fenster(40, 155);
    umbau = vorher - f->kasse;
    muss(zug->anzahl_wagen == wagen[0][1] + wagen[1][1] && umbau > 0,
         "Wagen anhängen");

    /* Fahrplan */
    im_fenster(150, 155);
    auf_stadt(START);
    druecken();
    auf_stadt(ZIEL);
    druecken();
    muss(s.anzahl_halte == 2, "Bahnhöfe für den Fahrplan anklicken");
    ausschnitt("fahrplan", 90, 118, 440, 229, 1);
    im_fenster(40, 47);
    muss(zug->anzahl_halte == 2 && s.fenster == EB_FENSTER_ZUG, "Fahrplan fertigstellen");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    muss(s.fenster == EB_FENSTER_KEINES, "Zugfenster schließen");
    if (werte != NULL) {
        fprintf(werte, "  \"gleis\": %ld,\n  \"bahnhoefe\": %ld,\n  \"lok\": %u,\n", (long)gleis,
                (long)bahnhoefe, zug->lokart);
        fprintf(werte, "  \"lokpreis\": %ld,\n  \"wagenpreis\": %ld,\n  \"tonnen\": %u,\n",
                (long)kauf, (long)umbau, tonnen);
        fprintf(werte, "  \"wagen\": [[%u, %u], [%u, %u]],\n", wagen[0][0], wagen[0][1],
                wagen[1][0], wagen[1][1]);
        fprintf(werte, "  \"kasse_abfahrt\": %ld,\n", (long)f->kasse);
    }

    /* Zeit laufen lassen */
    eb_spiel_taste(&s, EB_TASTE_PAUSE);
    muss(eb_spiel_laeuft(&s), "Leertaste lässt die Zeit laufen");
    while (zug->zustand != EB_ZUG_FAEHRT) {
        tick();
    }
    abfahrt = w.tick;
    while (zug->zustand == EB_ZUG_FAEHRT) {
        tick();
        if (!unterwegs && (zug->feld & 255) == (uint8_t)((a->ort.x + b->ort.x) / 2)) {
            unterwegs = 1;
            eb_spiel_maus(&s, 300, 60);
            eb_ansicht_zentrieren(&s.ansicht, (uint8_t)(zug->feld & 255), (uint8_t)(zug->feld >> 8));
            eb_spiel_taste(&s, EB_TASTE_NAEHER);
            eb_ansicht_zentrieren(&s.ansicht, (uint8_t)(zug->feld & 255), (uint8_t)(zug->feld >> 8));
            ausschnitt("fahrt", 170, 95, 300, 170, 0);
            eb_spiel_taste(&s, EB_TASTE_WEITER);
        }
    }
    reise = (w.tick - abfahrt + EB_TICKS_PRO_TAG / 2) / EB_TICKS_PRO_TAG;
    ankunft_erloes = zug->einnahmen;
    muss(unterwegs && zug->zustand == EB_ZUG_HAELT && ankunft_erloes > 0, "Der Zug kommt an und verdient Geld");
    if (werte != NULL) {
        fprintf(werte, "  \"ankunft_tag\": %u,\n  \"ankunft_monat\": %u,\n", w.datum.tag,
                w.datum.monat);
        fprintf(werte, "  \"reise_tage\": %lu,\n  \"ankunft_erloes\": %ld,\n", (unsigned long)reise,
                (long)ankunft_erloes);
    }

    /* Bis zur Zeitung am 1. Januar */
    while (s.fenster != EB_FENSTER_ZEITUNG) {
        tick();
        muss(w.datum.jahr <= w.daten->startjahr + 1, "Der Jahresabschluss erscheint nicht");
    }
    fensterbild("zeitung");
    if (werte != NULL) {
        fprintf(werte, "  \"ergebnis_jahr1\": %ld,\n  \"gewinn_jahr1\": %ld,\n", (long)jahresergebnis(),
                (long)zug->gewinn_vorjahr);
    }
    zeitung_weglegen();
    while (s.fenster != EB_FENSTER_ZEITUNG) {
        tick();
    }
    muss(jahresergebnis() > 0, "Die erste Strecke macht im zweiten Jahr keinen Gewinn");
    muss(w.aufgaben[0] == EB_AUFGABE_ERLEDIGT, "Die Strecke erledigt die erste Aufgabe des Szenarios");
    if (werte != NULL) {
        fprintf(werte, "  \"gewinn_jahr2\": %ld\n}\n", (long)jahresergebnis());
    }
    zeitung_weglegen();

    /* Züge und Karten für die übrigen Kapitel */
    eb_spiel_taste(&s, EB_TASTE_ZUEGE);
    fensterbild("zuege");
    eb_spiel_taste(&s, EB_TASTE_ZUEGE);
    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)((a->ort.x + b->ort.x) / 2), (uint8_t)(a->ort.y + 2));
    eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    muss(s.overlay == EB_OVERLAY_ANGEBOT, "Karte Angebot");
    eb_spiel_maus(&s, 300, 60);
    eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    ausschnitt("nachfrage", 0, 90, 520, 257, 0);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);

    /* Alte Preise, die meisten Städte erreicht nur die Postkutsche */
    for (i = 0; i < w.anzahl_staedte && eb_nachricht_alter(&w, 0, (uint8_t)i) < 60; i++) {
    }
    muss(i < w.anzahl_staedte, "Eine Stadt mit alten Preisen");
    eb_fenster_oeffnen(&s, EB_FENSTER_STADT, (uint8_t)i, 0);
    fensterbild("alte-preise");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);

    /* Eine Anleihe ausgeben */
    eb_spiel_taste(&s, EB_TASTE_BANK);
    muss(s.fenster == EB_FENSTER_BANK, "Taste für die Bank");
    vorher = f->kasse;
    im_fenster(270, 155);
    muss(f->anzahl_anleihen == 1 && f->kasse == vorher + w.daten->anleihe, "Geld leihen");
    fensterbild("bank");
    /* Zehn Aktien eines Gegners. Er wird nur für das Bild gegründet. */
    {
        eb_welt davor = w;
        eb_befehl g = {0};

        g.tick = w.tick;
        g.art = EB_BEFEHL_GRUENDEN;
        for (g.firma = 1; g.firma < EB_MAX_FIRMEN; g.firma++) {
            g.wert = g.firma;
            muss(eb_welt_befehl(&w, &g) == EB_OK, "Gegner für das Bild");
        }
        w.firmen[0].kasse = 100000;
        im_fenster(140, 5);
        im_fenster(50, 61);
        im_fenster(190, 118);
        muss(w.firmen[1].aktien[0] == 10, "Aktien kaufen");
        fensterbild("boerse");
        /* 25 Jahre, in denen die Gegner bauen. Die eigene Firma bekommt ihr
           Geld nur für das Bild. */
        while (w.datum.jahr < w.daten->startjahr + 25) {
            const uint16_t jahr = w.datum.jahr;

            eb_welt_tick(&w);
            if (w.datum.jahr != jahr) {
                w.firmen[0].minusjahre = 0;
                w.firmen[0].kasse = (int32_t)(jahr - w.daten->startjahr) * 38000 + 90000;
            }
        }
        /* Die Strecken der Gegner an Rhein und Ruhr */
        eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        while (s.ansicht.stufe > EB_STUFE_WEIT) {
            eb_spiel_taste(&s, EB_TASTE_WEITER);
        }
        eb_ansicht_zentrieren(&s.ansicht, 85, 85);
        s.anzahl_hinweise = 0;
        eb_spiel_maus(&s, 300, 60);
        ausschnitt("netz", 60, 40, 520, 290, 0);
        eb_spiel_taste(&s, EB_TASTE_NAEHER);
        eb_spiel_taste(&s, EB_TASTE_RANG);
        muss(s.fenster == EB_FENSTER_RANG, "Taste für die Rangliste");
        fensterbild("rangliste");
        w = davor;
    }
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);

    /* Neun Jahre später: eine Leitung am Gleis entlang. Nur für das Bild
       springt die Zeit, gebaut wird wie im Spiel. */
    w.datum.jahr = w.daten->telegraf_ab;
    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)((a->ort.x + b->ort.x) / 2),
                          (uint8_t)((a->ort.y + b->ort.y) / 2));
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF);
    auf_stadt(START);
    eb_spiel_klick(&s, 1);
    auf_stadt(ZIEL);
    ausschnitt("leitung", 130, 90, 440, 200, 1);
    eb_spiel_klick(&s, 0);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    for (i = 0; i < 2 * EB_TICKS_PRO_TAG; i++) {
        tick();
    }
    muss(eb_nachricht_alter(&w, 0, ZIEL) == 0 && eb_nachricht_alter(&w, 0, START) == 0,
         "Beide Städte am Draht");
    for (i = 0; i < 4; i++) {
        eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    }
    muss(s.overlay == EB_OVERLAY_TELEGRAF, "Karte Telegraf");
    eb_spiel_maus(&s, 300, 60);
    eb_spiel_taste(&s, EB_TASTE_WEITER);
    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)((a->ort.x + b->ort.x) / 2 + 10),
                          (uint8_t)(a->ort.y + 6));
    ausschnitt("telegraf", 0, 90, 520, 257, 0);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);

    /* Ein Ereignis des Szenarios in der Zeitung, für Kapitel 11 */
    for (i = 0; i < 2; i++) {
        zeitung_weglegen();
        while (s.fenster != EB_FENSTER_ZEITUNG) {
            tick();
        }
    }
    muss(w.datum.jahr == 1849, "Die Zeitung zur Revolution");
    fensterbild("ereignis");
}

int main(int argc, char *argv[])
{
    char pfad[1024];
    FILE *werte;

    if (argc != 2) {
        fprintf(stderr, "Aufruf: handbuchbilder Ordner\n");
        return 1;
    }
    ordner = argv[1];
    muss(snprintf(pfad, sizeof(pfad), "%s/werte.json", ordner) < (int)sizeof(pfad),
         "Name des Ordners ist zu lang");
    werte = fopen(pfad, "w");
    if (werte == NULL) {
        perror(pfad);
        return 1;
    }
    eb_bild_start();
    gemeinsame_bilder();
    sprache = "de";
    spielen(werte);
    if (fclose(werte) != 0) {
        perror(pfad);
        return 1;
    }
    sprache = "en";
    spielen(NULL);
    printf("Kapitel 3 durchgespielt, Bilder und Werte liegen in %s\n", ordner);
    return 0;
}
