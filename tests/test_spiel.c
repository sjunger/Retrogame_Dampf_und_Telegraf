/* Tests für Zeit, Zoom, Knöpfe und Zugbewegung der Spielansicht, dazu das
   vorbereitete Netz. */
#include "test_spiel.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_bild.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_hinweis.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_menue.h"
#include "eb_overlay.h"
#include "eb_spielstand.h"
#include "eb_zugfenster.h"
#include "eb_spiel.h"
#include "eb_standarddaten.h"
#include "eb_zeitung.h"
#include "vorfuehrung.h"

static int fehler;
static eb_welt welt_a, welt_b;
static eb_spiel s;

static void pruefe(int bedingung, const char *beschreibung)
{
    fehler += !bedingung;
    printf("%s: %s\n", bedingung ? "ok" : "FEHLER", beschreibung);
}

static void test_zeit(void)
{
    uint32_t start;
    int i;

    eb_spiel_start(&s, &welt_a, 0, 640, 360);
    start = welt_a.tick;
    eb_spiel_zeit(&s, 200);
    pruefe(welt_a.tick == start, "Zeit: in der Pause steht das Spiel");
    for (i = 1; i <= EB_TEMPO_HOECHSTES; i++) {
        int k;

        eb_spiel_tempo(&s, (uint8_t)i);
        s.rest_ms = 0;
        start = welt_a.tick;
        for (k = 0; k < 125; k++) {
            eb_spiel_zeit(&s, 8);
        }
        pruefe(welt_a.tick - start == (uint32_t)(5 << i), "Zeit: 10, 20 oder 40 Ticks je Sekunde");
    }
    start = welt_a.tick;
    eb_spiel_zeit(&s, 60000);
    pruefe(welt_a.tick - start <= 11, "Zeit: nach einer Unterbrechung kein Zeitsprung");
    eb_spiel_taste(&s, EB_TASTE_PAUSE);
    pruefe(s.tempo == EB_TEMPO_PAUSE, "Zeit: Leertaste hält an");
    eb_spiel_taste(&s, EB_TASTE_PAUSE);
    pruefe(s.tempo == 3, "Zeit: und läuft im alten Tempo weiter");

    /* Anzeige und Tempo dürfen das Ergebnis nicht verändern */
    while (welt_b.tick < welt_a.tick) {
        eb_welt_tick(&welt_b);
    }
    pruefe(eb_welt_pruefsumme(&welt_a) == eb_welt_pruefsumme(&welt_b),
           "Zeit: Spiel rechnet genau wie der Kern allein");
}

/* In kleinen Zeitschritten darf kein Zug springen und jeder bleibt auf dem Gleis */
static void test_bewegung(void)
{
    eb_punkt vorher[EB_MAX_ZUEGE];
    int gefahren = 0, sprung = 0, neben_gleis = 0;
    int i, n;

    eb_spiel_tempo(&s, 1);
    for (n = 0; n < EB_MAX_ZUEGE; n++) {
        eb_spiel_zugort(&s, (uint8_t)n, 0, &vorher[n]);
    }
    for (i = 0; i < 20000; i++) {
        eb_spiel_zeit(&s, 10);
        for (n = 0; n < EB_MAX_ZUEGE; n++) {
            eb_punkt p;
            int weite;

            if (!eb_spiel_zugort(&s, (uint8_t)n, 0, &p)) {
                continue;
            }
            weite = abs(p.x - vorher[n].x) + abs(p.y - vorher[n].y);
            gefahren += weite > 0;
            /* Lok A: 120 je Tick, also 12 je Schritt, schräg etwas mehr */
            sprung += weite > 24;
            neben_gleis += welt_a.karte.gleise[(p.y >> 8) * 256 + (p.x >> 8)] == 0
                           && (p.x & 255) > 4 && (p.x & 255) < 252 && (p.y & 255) > 4
                           && (p.y & 255) < 252;
            vorher[n] = p;
        }
    }
    pruefe(gefahren > 50000, "Bewegung: Züge fahren");
    pruefe(sprung == 0, "Bewegung: kein Zug springt");
    pruefe(neben_gleis == 0, "Bewegung: kein Zug verlässt das Gleis");
}

static void test_zoom(void)
{
    uint8_t x1, y1, x2, y2;
    int gleich = 1;
    int i;

    eb_ansicht_start(&s.ansicht, 640, 360);
    eb_spiel_maus(&s, 200, 120);
    eb_ansicht_feld(&s.ansicht, &x1, &y1);
    for (i = 0; i < 6; i++) {
        eb_spiel_zoom(&s, (uint8_t)(i >= 3));
        eb_ansicht_feld(&s.ansicht, &x2, &y2);
        gleich = gleich && x1 == x2 && y1 == y2;
        eb_bild_zeichnen(&s, 1);
    }
    pruefe(gleich && s.ansicht.stufe == EB_STUFE_NAH, "Zoom: Feld unter der Maus bleibt");
    eb_spiel_zoom(&s, 0);
    eb_spiel_zoom(&s, 0);
    eb_ansicht_schieben(&s.ansicht, 9000, 9000);
    eb_spiel_maus(&s, 639, 360 - EB_LEISTE_HOEHE - 1);
    pruefe(eb_ansicht_feld(&s.ansicht, &x1, &y1) && x1 == 255 && y1 == 191,
           "Zoom: auch weit weg endet die Karte am Rand");
    eb_bild_zeichnen(&s, 1);
    eb_spiel_zoom(&s, 1);
    eb_spiel_zoom(&s, 1);
    eb_bild_zeichnen(&s, 1);
    pruefe(s.ansicht.karte_x <= 256 * 16 - 640 && s.ansicht.karte_y <= 192 * 16 - 334,
           "Zoom: Ausschnitt bleibt auf der Karte");
}

static void test_knoepfe(int16_t breite, int16_t hoehe)
{
    int treffer = 1;
    int16_t x;
    uint8_t i;

    s.englisch = 0;
    eb_spiel_start(&s, &welt_a, 0, breite, hoehe);
    for (i = 0; i < EB_KNOEPFE; i++) {
        eb_spiel_maus(&s, (int16_t)(eb_spiel_knopf_x(&s, i) + 5), 4);
        treffer = treffer && eb_spiel_knopf(&s) == i;
    }
    pruefe(treffer && eb_spiel_knopf_x(&s, 0) >= 210, "Knöpfe: alle zu treffen, Kasse hat Platz");
    eb_spiel_maus(&s, (int16_t)(eb_spiel_knopf_x(&s, 2) + 5), 4);
    eb_spiel_klick(&s, 1);
    pruefe(s.tempo == 2 && !s.ansicht.zieht, "Knöpfe: Klick ändert das Tempo");
    eb_spiel_maus(&s, (int16_t)(breite - 3), 4);
    eb_spiel_klick(&s, 1);
    pruefe(s.englisch == 1, "Knöpfe: Klick ändert die Sprache");
    eb_spiel_maus(&s, 100, 4);
    eb_spiel_klick(&s, 1);
    pruefe(s.tempo == 2 && s.englisch == 1 && !s.ansicht.zieht, "Knöpfe: daneben passiert nichts");

    /* Amiga 500 und Atari ST sind für das vierfache Tempo zu langsam */
    s.tempo_grenze = 2;
    eb_spiel_tempo(&s, 1);
    eb_spiel_taste(&s, EB_TASTE_TEMPO_1 + EB_TEMPO_HOECHSTES - 1);
    pruefe(s.tempo == 1, "Tempo: Die Taste über der Grenze wirkt nicht");
    treffer = 1;
    for (x = (int16_t)(breite / 2); x < breite; x++) {
        eb_spiel_maus(&s, x, 4);
        treffer = treffer && eb_spiel_knopf(&s) != EB_TEMPO_HOECHSTES;
    }
    eb_spiel_maus(&s, (int16_t)(eb_spiel_knopf_x(&s, 2) + 5), 4);
    pruefe(treffer && eb_spiel_knopf(&s) == 2, "Tempo: Der Knopf über der Grenze fehlt, die anderen bleiben");
    s.tempo_grenze = 0;
}

/* Holt ein Feld ins Bild und setzt die Maus darauf */
static void auf_feld(int x, int y)
{
    eb_spiel_maus(&s, (int16_t)((x << s.ansicht.stufe) - s.ansicht.karte_x + 3),
                  (int16_t)((y << s.ansicht.stufe) - s.ansicht.karte_y + EB_LEISTE_HOEHE + 3));
}

static void ziehen(int x1, int y1, int x2, int y2)
{
    auf_feld(x1, y1);
    eb_spiel_klick(&s, 1);
    auf_feld(x2, y2);
    eb_bild_zeichnen(&s, 1);
    eb_spiel_klick(&s, 0);
}

static void klicken(int x, int y)
{
    ziehen(x, y, x, y);
}

static void test_bauen(void)
{
    eb_firma *f = &welt_b.firmen[0];
    const eb_befehl gruenden = {0, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0, 0, 0, 0, {0}};
    int32_t kasse, kosten;
    uint32_t vorher;
    uint8_t x, y, stadt;
    int i;

    eb_welt_anlegen(&welt_b, (uint32_t)sizeof(welt_b), 1838, &eb_standarddaten);
    eb_welt_befehl(&welt_b, &gruenden);
    eb_spiel_start(&s, &welt_b, 0, 640, 360);
    /* Irgendwo in der Nähe der ersten Stadt, weg vom Kartenrand */
    stadt = 0;
    while (welt_b.staedte[stadt].ort.x < 40 || welt_b.staedte[stadt].ort.x > 200
           || welt_b.staedte[stadt].ort.y < 40 || welt_b.staedte[stadt].ort.y > 150) {
        stadt++;
    }
    x = welt_b.staedte[stadt].ort.x;
    y = welt_b.staedte[stadt].ort.y;
    eb_ansicht_zentrieren(&s.ansicht, x, y);

    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS);
    auf_feld(x, y);
    pruefe(s.plan.anzahl == 0, "Bauen: ohne Ziehen kein Preis");
    eb_spiel_klick(&s, 1);
    auf_feld(x + 9, y + 4);
    kasse = f->kasse;
    kosten = s.plan.kosten;
    pruefe(s.plan.ergebnis == EB_OK && s.plan.anzahl == 2 && kosten > 0 && f->gleise == 0,
           "Bauen: Vorschau zeigt den Preis und baut noch nichts");
    eb_bild_zeichnen(&s, 1);
    vorher = eb_welt_pruefsumme(&welt_b);
    eb_spiel_klick(&s, 0);
    pruefe(f->gleise == 9 && f->kasse == kasse - kosten, "Bauen: Loslassen baut zum Vorschaupreis");
    pruefe(eb_spiel_rueck_moeglich(&s), "Bauen: Rückgängig ist möglich");
    eb_spiel_taste(&s, EB_TASTE_RUECKGAENGIG);
    pruefe(eb_welt_pruefsumme(&welt_b) == vorher && !eb_spiel_rueck_moeglich(&s),
           "Bauen: Rückgängig nimmt beide Stücke zurück");

    /* In alle Richtungen und zurück: jedes Ziel wird genau erreicht */
    for (i = 0; i < 441; i++) {
        const int zx = x - 10 + i % 21;
        const int zy = y - 10 + i / 21;
        const uint16_t ziel = eb_karte_feld((uint8_t)zx, (uint8_t)zy);

        ziehen(x, y, zx, zy);
        if (zx == x && zy == y) {
            continue;
        }
        if (welt_b.karte.gleise[ziel] == 0 || f->gleise == 0) {
            break;
        }
        eb_spiel_rueckgaengig(&s);
        if (f->kasse != kasse || f->gleise != 0) {
            break;
        }
    }
    pruefe(i == 441, "Bauen: jedes Ziel rundum wird erreicht");

    /* Abbrechen mit Esc und mit der rechten Taste */
    auf_feld(x, y);
    eb_spiel_klick(&s, 1);
    auf_feld(x + 5, y);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_klick(&s, 0);
    auf_feld(x, y);
    eb_spiel_klick(&s, 1);
    auf_feld(x + 5, y);
    eb_spiel_rechtsklick(&s, 1);
    eb_spiel_rechtsklick(&s, 0);
    eb_spiel_klick(&s, 0);
    pruefe(f->gleise == 0 && s.werkzeug == EB_WERKZEUG_GLEIS, "Bauen: Abbrechen baut nichts");

    /* Bahnhöfe, Ausweichstelle, Ablehnungen */
    ziehen(x, y, x + 9, y + 4);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_BAHNHOF);
    auf_feld(x, y + 1);
    pruefe(s.plan.ergebnis == EB_KEIN_GLEIS && s.plan.kosten == 0, "Bauen: Bahnhof braucht Gleis");
    klicken(x, y);
    pruefe(welt_b.bahnhoefe[0].besitzer == 1 && welt_b.bahnhoefe[0].stadt == stadt,
           "Bauen: Bahnhof steht und bedient die Stadt");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_AUSWEICHE);
    auf_feld(x + 5, y);
    pruefe(s.plan.ergebnis == EB_KEIN_NEBENGLEIS, "Bauen: kein Signal ohne zweites Gleis");
    /* Die Strecke knickt bei (x + 5, y) ab, das zweite Gleis geht außen herum */
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    ziehen(x + 5, y, x + 9, y);
    ziehen(x + 9, y, x + 9, y + 4);
    ziehen(x + 9, y + 4, x + 10, y + 5);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_AUSWEICHE);
    klicken(x + 5, y);
    pruefe(eb_karte_ausweichstelle(&welt_b.karte, eb_karte_feld((uint8_t)(x + 5), (uint8_t)y))
               && eb_karte_ausweichstelle(&welt_b.karte,
                                          eb_karte_feld((uint8_t)(x + 9), (uint8_t)(y + 4))),
           "Bauen: Ausweichstelle steht, mit Signal an beiden Enden");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_ABRISS);
    klicken(x + 5, y);
    klicken(x + 9, y + 4);
    ziehen(x + 5, y, x + 9, y);
    ziehen(x + 9, y, x + 9, y + 4);
    ziehen(x + 9, y + 4, x + 10, y + 5);
    pruefe(f->gleise == 9, "Abriss: zweites Gleis ist wieder weg");

    /* Abriss: erst die Gebäude, dann das Gleis in einem Zug */
    eb_spiel_werkzeug(&s, EB_WERKZEUG_ABRISS);
    ziehen(x, y, x + 9, y + 4);
    pruefe(f->gleise == 9 && s.plan.ergebnis == EB_BAHNHOF_IM_WEG,
           "Abriss: Gleis unter einem Bahnhof bleibt");
    klicken(x, y);
    pruefe(welt_b.bahnhoefe[0].besitzer == 0 && f->gleise == 9, "Abriss: Klick entfernt Gebäude");
    ziehen(x, y, x + 9, y + 4);
    pruefe(f->gleise == 0, "Abriss: Ziehen findet den gebauten Weg");

    /* Kreuzung auf einmal räumen und zurücknehmen */
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    ziehen(x - 1, y, x + 1, y);
    ziehen(x, y - 1, x, y + 1);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_ABRISS);
    klicken(x, y);
    pruefe(f->gleise == 0, "Abriss: Klick räumt eine ganze Kreuzung");
    eb_spiel_rueckgaengig(&s);
    pruefe(f->gleise == 4, "Abriss: und Rückgängig stellt sie her");

    /* Zu teuer: Preis bleibt sichtbar, gebaut wird nichts */
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    kasse = f->kasse;
    f->kasse = 500;
    ziehen(x, y + 3, x + 9, y + 3);
    pruefe(s.plan.ergebnis == EB_ZU_WENIG_GELD && s.plan.kosten > 500 && f->kasse == 500,
           "Bauen: zu wenig Geld");
    f->kasse = kasse;

    /* Rechte Taste verschiebt die Karte auch mit Werkzeug, ein Klick legt es weg */
    auf_feld(x, y);
    i = s.ansicht.karte_x;
    eb_spiel_rechtsklick(&s, 1);
    eb_spiel_maus(&s, (int16_t)(s.ansicht.maus_x - 30), s.ansicht.maus_y);
    eb_spiel_rechtsklick(&s, 0);
    pruefe(s.ansicht.karte_x == i + 30 && s.werkzeug == EB_WERKZEUG_GLEIS,
           "Rechte Taste: Karte verschoben, Werkzeug bleibt");
    eb_spiel_rechtsklick(&s, 1);
    eb_spiel_rechtsklick(&s, 0);
    pruefe(s.werkzeug == EB_WERKZEUG_HAND, "Rechte Taste: Klick legt das Werkzeug weg");

    /* Bauleiste */
    eb_spiel_maus(&s, 5, EB_LEISTE_HOEHE + EB_WERKZEUG_BAHNHOF * EB_BAUKNOPF_HOEHE + 5);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.werkzeug == EB_WERKZEUG_BAHNHOF && s.plan.anzahl == 0 && !s.ziel_gueltig,
           "Bauleiste: Klick wählt das Werkzeug und baut nicht darunter");
}

/* Ein Gleis, das ein Feld neben einem eigenen Bahnhof enden soll, schließt ihn an.
   Eine Lücke aus einem alten Spielstand zeigt das Spiel beim Fahrplan */
static void test_anschluss(void)
{
    const eb_befehl gruenden = {0, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0, 0, 0, 0, {0}};
    eb_befehl b = {0};
    eb_firma *f = &welt_b.firmen[0];
    uint8_t stadt = 0;
    uint8_t x, y, erster, zweiter;
    uint16_t ende;

    eb_welt_anlegen(&welt_b, (uint32_t)sizeof(welt_b), 1838, &eb_standarddaten);
    eb_welt_befehl(&welt_b, &gruenden);
    eb_spiel_start(&s, &welt_b, 0, 640, 360);
    while (welt_b.staedte[stadt].ort.x < 40 || welt_b.staedte[stadt].ort.x > 200
           || welt_b.staedte[stadt].ort.y < 40 || welt_b.staedte[stadt].ort.y > 150) {
        stadt++;
    }
    x = welt_b.staedte[stadt].ort.x;
    y = welt_b.staedte[stadt].ort.y;
    f->kasse = 1000000;
    eb_ansicht_zentrieren(&s.ansicht, x, y);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    ziehen(x - 8, y, x, y);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_BAHNHOF);
    klicken(x, y);
    erster = eb_welt_bahnhof(&welt_b, eb_karte_feld(x, y));
    ende = eb_karte_feld(x, (uint8_t)(y + 1));

    /* Von unten bis ein Feld davor, und in der anderen Richtung */
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    ziehen(x, y + 9, x, y + 1);
    pruefe(f->gleise == 8 + 9 && (welt_b.karte.gleise[ende] & 1) != 0,
           "Anschluss: Das Ende ein Feld vor dem Bahnhof wird angeschlossen");
    eb_spiel_rueckgaengig(&s);
    ziehen(x, y + 1, x, y + 9);
    pruefe(f->gleise == 8 + 9, "Anschluss: der Anfang daneben auch");
    eb_spiel_rueckgaengig(&s);
    ziehen(x, y + 9, x, y + 2);
    pruefe(f->gleise == 8 + 7, "Anschluss: zwei Felder davor bleibt es, wie es gezogen ist");
    eb_spiel_rueckgaengig(&s);
    /* Was schon verbunden ist, zieht das Ende nicht an */
    ziehen(x - 1, y, x - 1, y + 1);
    pruefe(f->gleise == 9 && welt_b.karte.gleise[eb_karte_feld((uint8_t)(x - 1), (uint8_t)(y + 1))] != 0,
           "Anschluss: neben dem Bahnhof weiterbauen geht");
    eb_spiel_rueckgaengig(&s);
    pruefe(f->gleise == 8, "Anschluss: alles zurückgenommen");

    /* Lücke wie in einem alten Spielstand */
    b.tick = welt_b.tick;
    b.art = EB_BEFEHL_GLEIS;
    b.x = x;
    b.y = (uint8_t)(y + 1);
    b.richtung = 4;
    b.laenge = 8;
    pruefe(eb_welt_befehl(&welt_b, &b) == EB_OK, "Lücke: Gleis");
    b.art = EB_BEFEHL_BAHNHOF;
    b.y = (uint8_t)(y + 9);
    b.richtung = b.laenge = 0;
    pruefe(eb_welt_befehl(&welt_b, &b) == EB_OK, "Lücke: Bahnhof");
    zweiter = eb_welt_bahnhof(&welt_b, eb_karte_feld(x, (uint8_t)(y + 9)));
    welt_b.zuege[0].besitzer = 1;
    welt_b.zuege[0].feld = welt_b.zuege[0].bis = eb_karte_feld(x, y);
    s.fenster = EB_FENSTER_FAHRPLAN;
    s.fenster_zug = 0;
    s.anzahl_halte = 0;
    eb_spiel_zoom(&s, 0);
    eb_spiel_zoom(&s, 0);
    eb_zugfenster_halt(&s, zweiter);
    pruefe(s.anzahl_halte == 0 && s.meldung == TXT_GLEISLUECKE && s.ansicht.stufe == EB_STUFE_NAH,
           "Lücke: Der Fahrplan nennt sie und zeigt sie nah");
    {
        const int16_t px = (int16_t)(x * 16 + 8 - s.ansicht.karte_x);
        const int16_t py = (int16_t)((y + 1) * 16 + 8 - s.ansicht.karte_y);

        pruefe(px > 250 && px < 390 && py > 130 && py < 210, "Lücke: in der Bildmitte");
    }
    b.art = EB_BEFEHL_GLEIS;
    b.y = y;
    b.richtung = 4;
    b.laenge = 1;
    pruefe(eb_welt_befehl(&welt_b, &b) == EB_OK, "Lücke: schließen");
    eb_zugfenster_halt(&s, zweiter);
    eb_zugfenster_halt(&s, erster);
    pruefe(s.anzahl_halte == 2 && s.meldung != TXT_LOSES_ENDE, "Lücke: Danach geht der Fahrplan");

    /* Zweite Strecke zwischen denselben Bahnhöfen: Auch sie wird angeschlossen */
    s.fenster = EB_FENSTER_KEINES;
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    eb_ansicht_zentrieren(&s.ansicht, x, y);
    ziehen(x, y + 9, x + 6, y + 5);
    ziehen(x + 6, y + 5, x + 1, y + 1);
    pruefe((welt_b.karte.gleise[eb_karte_feld(x, y)] & (4 | 8)) != 0,
           "Anschluss: auch wenn beide schon verbunden sind");
    eb_spiel_rueckgaengig(&s);
    eb_spiel_rueckgaengig(&s);
    /* Ein loses Ende daneben ist einen Hinweis wert, der Halt gilt trotzdem */
    b.x = (uint8_t)(x + 1);
    b.y = y;
    b.richtung = 2;
    b.laenge = 4;
    pruefe(eb_welt_befehl(&welt_b, &b) == EB_OK, "Loses Ende: Gleis");
    s.fenster = EB_FENSTER_FAHRPLAN;
    s.anzahl_halte = 0;
    eb_zugfenster_halt(&s, zweiter);
    pruefe(s.anzahl_halte == 1 && s.meldung != TXT_LOSES_ENDE, "Loses Ende: anderer Halt");
    eb_zugfenster_halt(&s, erster);
    pruefe(s.anzahl_halte == 2 && s.meldung == TXT_LOSES_ENDE, "Loses Ende: Hinweis");
}

static void test_fenster(int16_t breite, int16_t hoehe)
{
    const eb_welt *w = &welt_a;
    const uint8_t stadt = w->bahnhoefe[0].stadt;
    const uint32_t vorher = eb_welt_pruefsumme(w);
    int16_t x, y, fx, fy;
    int32_t erloes;
    uint8_t ziel, ware;
    int gefunden = 0;

    eb_spiel_start(&s, &welt_a, 0, breite, hoehe);
    fx = eb_fenster_x(&s);
    fy = eb_fenster_y(&s);
    pruefe(fx >= EB_BAUKNOPF_BREITE && fy + EB_FENSTER_HOEHE <= hoehe - EB_LEISTE_HOEHE,
           "Fenster: passt neben Bauleiste und Leisten");
    eb_ansicht_zentrieren(&s.ansicht, w->staedte[stadt].ort.x, w->staedte[stadt].ort.y);
    eb_spiel_stadt_im_bild(&s, stadt, &x, &y);

    eb_spiel_maus(&s, x, (int16_t)(y + 4));
    eb_spiel_klick(&s, 1);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Fenster: öffnet erst beim Loslassen");
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_STADT && s.fenster_stadt == stadt && s.fenster_bahnhof == 0,
           "Fenster: Klick auf den Namen öffnet die Stadt");
    if (breite > 400) {
        eb_spiel_stadt_im_bild(&s, stadt, &x, &y);
        pruefe(x < fx, "Fenster: Stadt bleibt daneben sichtbar");
    }

    eb_spiel_maus(&s, (int16_t)(fx + EB_FENSTER_BREITE - 30), (int16_t)(fy + 5));
    pruefe(eb_fenster_getroffen(&s) && !s.ziel_gueltig, "Fenster: verdeckt die Karte für die Maus");
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_BAHNHOF, "Fenster: Reiter Bahnhof");
    if (breite == EB_BILD_BREITE) {
        eb_bild_zeichnen(&s, 1);
    }
    eb_spiel_maus(&s, (int16_t)(fx + EB_FENSTER_BREITE - 90), (int16_t)(fy + 5));
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_STADT, "Fenster: Reiter Stadt");
    if (breite == EB_BILD_BREITE) {
        eb_bild_zeichnen(&s, 1);
    }
    eb_spiel_maus(&s, (int16_t)(fx + EB_FENSTER_BREITE - 5), (int16_t)(fy + 5));
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Fenster: Kreuz schließt");
    eb_fenster_oeffnen(&s, EB_FENSTER_BAHNHOF, stadt, 0);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_KEINES && s.werkzeug == EB_WERKZEUG_GLEIS,
           "Fenster: Esc schließt erst das Fenster");

    /* Das beste Ziel gegen alle eigenen Bahnhöfe nachrechnen */
    for (ware = 0; ware < w->daten->anzahl_waren; ware++) {
        ziel = eb_fenster_bestes_ziel(&s, stadt, ware, &erloes);
        if (ziel != EB_KEINE_STADT) {
            gefunden++;
            gefunden -= 100 * (ziel == stadt || erloes <= 0 || w->staedte[ziel].bedarf[ware] == 0);
        }
    }
    pruefe(gefunden > 0, "Fenster: bestes Ziel braucht die Ware und ist nicht der Start");
    pruefe(eb_welt_pruefsumme(w) == vorher, "Fenster: ändert nichts am Spiel");
}

/* Verschwindet der Bahnhof, während sein Fenster offen ist */
static void test_fenster_abriss(void)
{
    uint8_t stadt;
    int x, y;

    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    stadt = 0;
    while (welt_b.staedte[stadt].ort.x < 40 || welt_b.staedte[stadt].ort.x > 200
           || welt_b.staedte[stadt].ort.y < 40 || welt_b.staedte[stadt].ort.y > 150) {
        stadt++;
    }
    x = welt_b.staedte[stadt].ort.x;
    y = welt_b.staedte[stadt].ort.y;
    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)x, (uint8_t)y);
    ziehen(x, y + 1, x - 6, y + 1);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_BAHNHOF);
    klicken(x - 2, y + 1);
    klicken(x - 6, y + 1);
    pruefe(welt_b.bahnhoefe[0].stadt == stadt && welt_b.bahnhoefe[1].stadt == EB_KEINE_STADT,
           "Fenster: ein Bahnhof mit Stadt, einer ohne");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_HAND);
    klicken(x - 6, y + 1);
    eb_bild_zeichnen(&s, 1);
    pruefe(s.fenster == EB_FENSTER_BAHNHOF && s.fenster_stadt == EB_KEINE_STADT,
           "Fenster: Bahnhof ohne Stadt");
    eb_spiel_rueckgaengig(&s);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Fenster: schließt, wenn der Bahnhof verschwindet");
    klicken(x - 2, y + 1);
    pruefe(s.fenster == EB_FENSTER_BAHNHOF && s.fenster_stadt == stadt, "Fenster: Bahnhof mit Stadt");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_ABRISS);
    klicken(x - 2, y + 1);
    eb_bild_zeichnen(&s, 1);
    pruefe(s.fenster == EB_FENSTER_STADT && s.fenster_bahnhof == EB_MAX_BAHNHOEFE,
           "Fenster: nach dem Abriss bleibt die Stadt");
    eb_spiel_abbrechen(&s);
}

/* Klick auf einen Punkt im offenen Fenster */
static void im_fenster(int x, int y)
{
    eb_spiel_maus(&s, (int16_t)(eb_fenster_x(&s) + x), (int16_t)(eb_fenster_y(&s) + y));
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
}

/* Klick auf einen Punkt des Bildschirms */
static void ins_bild(int16_t x, int16_t y)
{
    eb_spiel_maus(&s, x, y);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
}

static void bild(void)
{
    if (s.ansicht.breite == EB_BILD_BREITE) {
        eb_bild_zeichnen(&s, 1);
    }
}

/* Klick auf den Bahnhof, der dafür ins freie Bild geholt wird */
static void bahnhof_klicken(uint8_t b)
{
    const int x = welt_a.bahnhoefe[b].feld & 255;
    const int y = welt_a.bahnhoefe[b].feld >> 8;

    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)x, (uint8_t)(y + 1));
    auf_feld(x, y);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
}

/* Lässt die Zeit laufen, bis der Zug hält. Ergebnis 0 = nie */
static int bis_halt(uint8_t zug)
{
    int i;

    eb_spiel_tempo(&s, 1);
    for (i = 0; i < 4000; i++) {
        eb_spiel_zeit(&s, 100);
        if (welt_a.zuege[zug].zustand == EB_ZUG_HAELT || welt_a.zuege[zug].besitzer == 0) {
            break;
        }
    }
    eb_spiel_tempo(&s, 0);
    return i < 4000;
}

static void test_zuege(int16_t breite, int16_t hoehe)
{
    eb_welt *w = &welt_a;
    const eb_firma *f = &w->firmen[0];
    eb_strecke strecken[EB_MAX_ZUEGE];
    const eb_zug *zug;
    eb_punkt ort;
    int32_t kasse, summe, einzeln;
    uint8_t neu, i, anzahl, halte;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, breite, hoehe);
    for (neu = 0; w->zuege[neu].besitzer != 0; neu++) {
    }
    zug = &w->zuege[neu];

    /* Liste über die Bauleiste, dann Kauf */
    eb_spiel_maus(&s, 5, EB_LEISTE_HOEHE + EB_BAUKNOPF_ZUEGE * EB_BAUKNOPF_HOEHE + 5);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    bild();
    pruefe(s.fenster == EB_FENSTER_ZUEGE, "Züge: Knopf öffnet die Liste");
    im_fenster(285, 155);
    pruefe(s.fenster_seite == 1, "Züge: Liste blättert um");
    im_fenster(250, 5);
    bild();
    pruefe(s.fenster == EB_FENSTER_STRECKEN, "Züge: Reiter Strecken");
    im_fenster(40, 155);
    bild();
    pruefe(s.fenster == EB_FENSTER_KAUF && s.fenster_bahnhof == 0, "Züge: Kauffenster");
    im_fenster(285, 20);
    im_fenster(268, 20);
    pruefe(s.fenster_bahnhof == 0, "Kauf: Bahnhof vor und zurück");
    kasse = f->kasse;
    im_fenster(270, 50);
    pruefe(zug->besitzer == 1 && f->kasse == kasse - w->daten->lokarten[0].preis
               && s.fenster == EB_FENSTER_ZUG && s.fenster_zug == neu,
           "Kauf: Lok steht im Bahnhof, ihr Fenster ist offen");
    pruefe(eb_spiel_zugort(&s, neu, 0, &ort)
               && (ort.x >> 8) == (zug->feld & 255) && (ort.y >> 8) == (zug->feld >> 8),
           "Kauf: Lok ist auch in der Pause sofort zu sehen");

    /* Wagen: zweimal die erste und einmal die zweite Ware, eine wieder weg */
    kasse = f->kasse;
    im_fenster(125, 70);
    im_fenster(125, 70);
    im_fenster(125, 81);
    im_fenster(125, 92);
    im_fenster(95, 92);
    bild();
    pruefe(zug->anzahl_wagen == 0 && f->kasse == kasse, "Wagen: Entwurf kostet noch nichts");
    im_fenster(40, 155);
    pruefe(zug->anzahl_wagen == 3
               && f->kasse == kasse - 2 * w->daten->waren[0].wagenpreis
                                  - w->daten->waren[1].wagenpreis,
           "Wagen: Umstellen hängt sie an und bucht den Preis ab");
    for (i = 0; i < 9; i++) {
        im_fenster(125, 70);
    }
    pruefe(s.entwurf[0] + s.entwurf[1] == EB_MAX_WAGEN, "Wagen: höchstens acht");
    for (i = 0; i < 5; i++) {
        im_fenster(95, 70);
    }

    /* Fahrplan per Klick auf die Karte */
    im_fenster(150, 155);
    pruefe(s.fenster == EB_FENSTER_FAHRPLAN && eb_fenster_y(&s) + eb_fenster_hoehe(&s)
                                                   <= hoehe - EB_LEISTE_HOEHE,
           "Fahrplan: Streifen am unteren Rand");
    bahnhof_klicken(0);
    im_fenster(40, 47);
    pruefe(s.fenster == EB_FENSTER_FAHRPLAN && zug->anzahl_halte == 0,
           "Fahrplan: ein Halt reicht nicht");
    bahnhof_klicken(0);
    pruefe(s.anzahl_halte == 1 && s.meldung == TXT_HALT_DOPPELT, "Fahrplan: nicht zweimal derselbe");
    bahnhof_klicken(1);
    bild();
    bahnhof_klicken(0);
    halte = s.anzahl_halte;
    im_fenster(40, 47);
    pruefe(halte == 3 && s.fenster == EB_FENSTER_ZUG && zug->anzahl_halte == 2
               && zug->halte[0] == 0 && zug->halte[1] == 1,
           "Fahrplan: angeklickte Reihenfolge, Rückkehr zum Anfang zählt nicht doppelt");
    bild();

    /* Fahren, dann unterwegs umstellen: wartet bis zum nächsten Halt */
    pruefe(bis_halt(neu), "Zug: kommt an");
    for (i = 0; i < 200 && zug->zustand != EB_ZUG_FAEHRT; i++) {
        eb_spiel_tempo(&s, 1);
        eb_spiel_zeit(&s, 100);
    }
    eb_spiel_tempo(&s, 0);
    im_fenster(95, 70);
    im_fenster(40, 155);
    pruefe(zug->anzahl_wagen == 3 && s.auftraege[neu].art == EB_BEFEHL_ZUG_WAGEN,
           "Umstellen unterwegs: wird vorgemerkt");
    bild();
    im_fenster(40, 155);
    pruefe(s.auftraege[neu].art == 0 && s.entwurf[0] == 2, "Umstellen unterwegs: Doch nicht");
    im_fenster(95, 70);
    im_fenster(40, 155);
    pruefe(bis_halt(neu) && zug->anzahl_wagen == 2 && s.auftraege[neu].art == 0,
           "Umstellen unterwegs: geschieht beim Halt");
    for (i = 0; i < 4; i++) {
        eb_spiel_tempo(&s, 1);
        while (zug->zustand == EB_ZUG_HAELT) {
            eb_spiel_zeit(&s, 100);
        }
        (void)bis_halt(neu);
    }
    pruefe(zug->einnahmen > 0 || zug->gewinn_vorjahr != 0, "Zug: verdient Geld");

    /* Strecken: Summe wie über alle Züge, gleiche Fahrpläne zusammen */
    anzahl = eb_zugfenster_strecken(&s, strecken);
    summe = 0;
    halte = 0;
    for (i = 0; i < anzahl; i++) {
        summe += strecken[i].gewinn;
        halte = (uint8_t)(halte + strecken[i].zuege);
    }
    einzeln = 0;
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        einzeln += w->zuege[i].einnahmen - w->zuege[i].kosten;
    }
    pruefe(anzahl > 1 && anzahl < neu + 1 && halte == neu + 1 && summe == einzeln,
           "Strecken: Gewinn ist die Summe der Züge");
    w->zuege[0].halte[0] = 3;
    w->zuege[0].halte[1] = 4;
    w->zuege[0].halte[2] = 5;
    w->zuege[0].anzahl_halte = 3;
    w->zuege[1] = w->zuege[0];
    w->zuege[1].halte[0] = 5;
    w->zuege[1].halte[1] = 3;
    w->zuege[1].halte[2] = 4;
    w->zuege[2] = w->zuege[0];
    w->zuege[2].halte[0] = 4;
    w->zuege[2].halte[1] = 3;
    anzahl = eb_zugfenster_strecken(&s, strecken);
    pruefe(strecken[0].zuege == 2 && strecken[1].erster == 2,
           "Strecken: Anfang egal, Reihenfolge nicht");

    /* Verkauf mit Nachfrage */
    eb_zugfenster_zug(&s, neu, 0);
    im_fenster(250, 155);
    bild();
    pruefe(zug->besitzer == 1 && s.verkauf_fragen, "Verkauf: fragt nach");
    im_fenster(150, 60);
    im_fenster(125, 70);
    pruefe(!s.verkauf_fragen, "Verkauf: ein anderer Knopf bricht ab");
    kasse = f->kasse;
    im_fenster(250, 155);
    im_fenster(250, 155);
    (void)bis_halt(neu);
    pruefe(zug->besitzer == 0 && !eb_spiel_zugort(&s, neu, 0, &ort)
               && s.fenster == EB_FENSTER_ZUEGE, "Verkauf: Zug ist weg, Liste offen");
    eb_spiel_taste(&s, EB_TASTE_ZUEGE);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Züge: Taste schließt die Liste");
}

/* Bahnhof ohne Verbindung, zu wenig Geld, Klick auf den Zug */
static void test_zuege_ablehnung(void)
{
    eb_welt *w = &welt_a;
    eb_befehl b = {0};
    eb_punkt ort;
    uint8_t insel;
    int x, y;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, 640, 360);
    /* Ein Gleisstück irgendwo abseits mit einem Bahnhof */
    b.laenge = 1;
    b.richtung = 2;
    for (y = 5; y < 180; y++) {
        for (x = 5; x < 240; x++) {
            int32_t kosten;
            int nah = 0;
            int dx, dy;

            for (dy = -3; dy <= 3; dy++) {
                for (dx = -3; dx <= 3; dx++) {
                    nah |= w->karte.gleise[eb_karte_feld((uint8_t)(x + dx), (uint8_t)(y + dy))];
                }
            }
            b.art = EB_BEFEHL_GLEIS;
            b.x = (uint8_t)x;
            b.y = (uint8_t)y;
            if (!nah && eb_welt_vorschau(w, &b, &kosten) == EB_OK) {
                goto gefunden;
            }
        }
    }
gefunden:
    b.tick = w->tick;
    pruefe(eb_welt_befehl(w, &b) == EB_OK, "Insel: Gleis");
    b.art = EB_BEFEHL_BAHNHOF;
    pruefe(eb_welt_befehl(w, &b) == EB_OK, "Insel: Bahnhof");
    insel = eb_welt_bahnhof(w, eb_karte_feld(b.x, b.y));
    eb_zugfenster_zug(&s, 0, 1);
    im_fenster(150, 155);
    bahnhof_klicken(0);
    bahnhof_klicken(insel);
    bild();
    pruefe(s.anzahl_halte == 1 && s.meldung == TXT_KEIN_GLEIS_HIN,
           "Fahrplan: ohne Gleis dorthin abgelehnt");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_ZUG && w->zuege[0].anzahl_halte > 1,
           "Fahrplan: Esc lässt den alten Fahrplan stehen");
    eb_fenster_schliessen(&s);

    /* Bis er ganz aus dem Bahnhof heraus ist, dort öffnet ein Klick den Bahnhof */
    do {
        eb_spiel_tempo(&s, 1);
        eb_spiel_zeit(&s, 100);
        (void)eb_spiel_zugort(&s, 0, 60, &ort);
    } while (w->zuege[0].zustand != EB_ZUG_FAEHRT || w->zuege[0].belegt == 0
             || eb_welt_bahnhof(w, eb_karte_feld((uint8_t)(ort.x >> 8), (uint8_t)(ort.y >> 8)))
                    != EB_MAX_BAHNHOEFE);
    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)(ort.x >> 8), (uint8_t)(ort.y >> 8));
    eb_spiel_maus(&s, (int16_t)((ort.x >> (8 - s.ansicht.stufe)) - s.ansicht.karte_x),
                  (int16_t)((ort.y >> (8 - s.ansicht.stufe)) - s.ansicht.karte_y + EB_LEISTE_HOEHE));
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_ZUG && s.fenster_zug == 0, "Zug: Klick auf der Karte öffnet ihn");

    w->firmen[0].kasse = 100;
    eb_fenster_oeffnen(&s, EB_FENSTER_KAUF, EB_KEINE_STADT, 0);
    bild();
    im_fenster(270, 50);
    pruefe(s.fenster == EB_FENSTER_KAUF && w->firmen[0].kasse == 100, "Kauf: zu wenig Geld");
}

/* --- Ablage im Speicher, die auf Wunsch versagt --- */

#define PLATZGROESSE 60000
static uint8_t platten[EB_PLAETZE][PLATZGROESSE];
static uint8_t zwischen[PLATZGROESSE];
static uint32_t groessen[EB_PLAETZE];
static uint32_t stelle, passt;
static uint8_t offen;
static uint8_t schreibt;
static int faelle_kaputt; /* >0: so oft Lesen, dann kippt ein Bit */

static uint8_t a_oeffnen(void *wo, uint8_t platz, uint8_t zum_schreiben)
{
    (void)wo;
    if (!zum_schreiben && groessen[platz] == 0) {
        return 0;
    }
    offen = platz;
    schreibt = zum_schreiben;
    stelle = 0;
    return 1;
}

static uint16_t a_lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    uint32_t n = groessen[offen] - stelle;

    (void)wo;
    n = n > laenge ? laenge : n;
    n = n > 100 ? 100 : n; /* in kleinen Stücken, wie es Geräte tun dürfen */
    memcpy(daten, &platten[offen][stelle], n);
    stelle += n;
    if (faelle_kaputt > 0 && --faelle_kaputt == 0 && n > 0) {
        daten[0] ^= 1;
    }
    return (uint16_t)n;
}

static uint8_t a_schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    if (stelle + laenge > passt) {
        return 0;
    }
    memcpy(&zwischen[stelle], daten, laenge);
    stelle += laenge;
    return 1;
}

static uint8_t a_schliessen(void *wo, uint8_t gut)
{
    (void)wo;
    if (schreibt && gut) {
        memcpy(platten[offen], zwischen, stelle);
        groessen[offen] = stelle;
    }
    return gut;
}

static const eb_ablage ablage = {a_oeffnen, a_lesen, a_schreiben, a_schliessen, NULL, 0, 0};

static void ablage_leeren(void)
{
    int i;

    for (i = 0; i < EB_PLAETZE; i++) {
        groessen[i] = 0;
    }
    passt = PLATZGROESSE;
    faelle_kaputt = 0;
}

#define MENUE_KNOPF(n) 150, (46 + (n) * 20)

static void test_speichern(int16_t breite, int16_t hoehe)
{
    eb_welt *w = &welt_a;
    uint32_t stand, spaeter;
    int16_t kx, ky;
    int i;

    ablage_leeren();
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER);
    eb_spiel_start(&s, w, 0, breite, hoehe);
    s.ablage = &ablage;
    s.auto_aus = 0;
    s.frei = 0;
    eb_menue_start(&s);
    bild();
    pruefe(eb_fenster_y(&s) >= EB_LEISTE_HOEHE
               && eb_fenster_y(&s) + eb_fenster_hoehe(&s) <= hoehe - EB_LEISTE_HOEHE,
           "Menü: passt zwischen die Leisten");
    im_fenster(MENUE_KNOPF(0));
    im_fenster(MENUE_KNOPF(3));
    im_fenster(MENUE_KNOPF(2));
    pruefe(s.fenster == EB_FENSTER_MENUE && s.kein_spiel, "Menü: ohne Spielstand gehen drei Knöpfe nicht");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + 1);
    pruefe(s.fenster == EB_FENSTER_MENUE && s.werkzeug == 0, "Menü: Esc und Werkzeuge ohne Wirkung");
    im_fenster(MENUE_KNOPF(1));
    pruefe(s.fenster == EB_FENSTER_ETAPPE && !s.kein_spiel && w->szenario == 1,
           "Menü: Neues Spiel beginnt mit den Aufgaben");
    bild();
    im_fenster(240, 156);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Menü: „Weiterspielen“ schließt sie");
    pruefe(eb_menue_beenden(&s) && groessen[EB_PLAETZE_HAND] == 0,
           "Beenden: unberührtes Spiel belegt keinen Platz");

    /* Mit Zügen, Zoom und einem wartenden Auftrag */
    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    for (i = 0; i < 300; i++) {
        eb_welt_tick(w);
    }
    eb_spiel_start(&s, w, 0, breite, hoehe);
    while (w->zuege[2].zustand != EB_ZUG_FAEHRT) {
        eb_welt_tick(w);
    }
    s.auftraege[2].art = EB_BEFEHL_ZUG_WAGEN;
    s.auftraege[2].anzahl = 2;
    s.auftraege[2].liste[0] = 1;
    s.auftraege[2].liste[1] = 9;
    eb_spiel_zoom(&s, 0);
    eb_ansicht_zentrieren(&s.ansicht, 100, 90);
    kx = s.ansicht.karte_x;
    ky = s.ansicht.karte_y;
    stand = eb_welt_pruefsumme(w);
    eb_spiel_taste(&s, EB_TASTE_SPEICHERN);
    im_fenster(100, 46);
    pruefe(s.meldung == TXT_GESPEICHERT && groessen[1] > 1000, "Speichern: Platz 2");
    bild();
    pruefe(s.plaetze[1].zuege == 14 && s.plaetze[1].kasse == w->firmen[0].kasse
               && s.plaetze[1].jahr == w->datum.jahr && s.plaetze[1].monat == w->datum.monat,
           "Speichern: Übersicht stimmt");
    /* Belegt: erst fragen */
    spaeter = s.plaetze[1].folge;
    im_fenster(100, 46);
    pruefe(s.meldung == TXT_UEBERSCHREIBEN && s.plaetze[1].folge == spaeter,
           "Speichern: fragt vor dem Überschreiben");
    im_fenster(100, 56);
    pruefe(s.plaetze[2].zustand == EB_PLATZ_GUT && s.nachfrage == 0,
           "Speichern: anderer Platz, Frage vergessen");
    im_fenster(100, 46);
    im_fenster(100, 46);
    pruefe(s.plaetze[1].folge == spaeter + 2, "Speichern: zweiter Klick überschreibt");
    im_fenster(250, 155);
    eb_spiel_tempo(&s, 3);
    pruefe(s.fenster == EB_FENSTER_MENUE && eb_spiel_zeit(&s, 1000) == 0, "Menü: die Zeit steht");
    im_fenster(MENUE_KNOPF(0));
    pruefe(eb_spiel_zeit(&s, 200) > 0, "Menü: Weiterspielen lässt sie weiterlaufen");

    /* Automatisch zu Beginn des Vierteljahrs */
    for (i = 0; i < 500; i++) {
        eb_spiel_zeit(&s, 100);
        if (s.fenster == EB_FENSTER_ZEITUNG) {
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        }
    }
    pruefe(groessen[s.auto_platz] > 0 && s.auto_platz >= EB_PLAETZE_HAND,
           "Autosave: jedes Vierteljahr");
    spaeter = eb_welt_pruefsumme(w);
    pruefe(spaeter != stand, "Laden: die Welt hat sich weiterbewegt");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_HAND);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_sprache(&s, 1);
    im_fenster(MENUE_KNOPF(3));
    bild();
    im_fenster(100, 46);
    pruefe(eb_welt_pruefsumme(w) == stand && s.fenster == EB_FENSTER_KEINES
               && s.tempo == EB_TEMPO_PAUSE && s.englisch,
           "Laden: Welt wie beim Speichern, Pause, Sprache bleibt");
    pruefe(s.ansicht.stufe == EB_STUFE_NAH - 1 && s.ansicht.karte_x - kx < 16
               && kx - s.ansicht.karte_x < 16 && s.ansicht.karte_y - ky < 16
               && ky - s.ansicht.karte_y < 16,
           "Laden: derselbe Kartenausschnitt");
    pruefe(s.auftraege[2].art == EB_BEFEHL_ZUG_WAGEN && s.auftraege[2].liste[1] == 9
               && s.auftraege[3].art == 0,
           "Laden: wartender Auftrag ist wieder da");
    /* Das verlassene Spiel liegt automatisch gespeichert bereit */
    eb_menue_start(&s);
    im_fenster(MENUE_KNOPF(0));
    pruefe(eb_welt_pruefsumme(w) == spaeter && s.auto_platz >= EB_PLAETZE_HAND,
           "Laden: das verlassene Spiel wurde vorher gesichert");
    /* Neues Spiel nimmt einen anderen automatischen Platz */
    i = s.auto_platz;
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    im_fenster(MENUE_KNOPF(1));
    pruefe(s.auto_platz != i && w->tick == 0, "Neues Spiel: überschreibt das alte nicht");
}

/* Wie auf Amiga und Atari ST mit einer Diskette: langsam, ohne automatisches
   Speichern */
static int geoeffnet;

static uint8_t d_oeffnen(void *wo, uint8_t platz, uint8_t zum_schreiben)
{
    geoeffnet++;
    return a_oeffnen(wo, platz, zum_schreiben);
}

static void test_diskette(void)
{
    static const eb_ablage diskette = {d_oeffnen, a_lesen, a_schreiben, a_schliessen, NULL, 1, 1};
    eb_welt *w = &welt_a;
    uint32_t stand, i;

    ablage_leeren();
    geoeffnet = 0;
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER);
    eb_spiel_start(&s, w, 0, 320, 200);
    s.ablage = &diskette;
    s.plaetze_bekannt = 0;
    s.auto_aus = 0;
    s.frei = 1;
    eb_menue_start(&s);
    pruefe(geoeffnet == EB_PLAETZE_HAND, "Diskette: nur die acht Plätze von Hand");
    im_fenster(MENUE_KNOPF(1));
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_MENUE && geoeffnet == EB_PLAETZE_HAND,
           "Diskette: das Menü liest sie nicht jedes Mal");
    pruefe(eb_spielstand_sicher(&s), "Diskette: neues Spiel ist noch nichts wert");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_taste(&s, EB_TASTE_TEMPO_1);
    for (i = 0; i < 1500; i++) {
        (void)eb_spiel_zeit(&s, 100);
    }
    pruefe(w->datum.jahr == 1839 && geoeffnet == EB_PLAETZE_HAND,
           "Diskette: kein automatisches Speichern");
    while (s.fenster != EB_FENSTER_KEINES) {
        eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    }
    pruefe(!eb_menue_beenden(&s) && s.meldung == TXT_UNGESICHERT, "Diskette: fragt vor dem Beenden");
    bild();
    eb_menue_oeffnen(&s, EB_FENSTER_SPEICHERN);
    geoeffnet = 0;
    im_fenster(100, 46);
    pruefe(s.meldung == TXT_GESPEICHERT && geoeffnet == 1 && s.plaetze[1].zustand == EB_PLATZ_GUT
               && s.plaetze[1].jahr == w->datum.jahr && s.plaetze[1].kasse == w->firmen[0].kasse,
           "Diskette: Speichern greift nur einmal zu");
    pruefe(eb_menue_beenden(&s), "Diskette: danach ohne Frage");
    stand = eb_welt_pruefsumme(w);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    eb_spiel_maus(&s, 200, 100);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(!eb_spielstand_sicher(&s), "Diskette: ein Klick auf die Karte zählt als Änderung");
    passt = 1000;
    pruefe(eb_spielstand_speichern(&s, 1) != EB_STAND_OK && !eb_spielstand_sicher(&s),
           "Diskette: voll, das Spiel bleibt ungesichert");
    passt = PLATZGROESSE;
    eb_menue_oeffnen(&s, EB_FENSTER_LADEN);
    im_fenster(100, 46);
    pruefe(s.meldung == TXT_UNGESICHERT, "Diskette: fragt vor dem Laden");
    im_fenster(100, 46);
    pruefe(eb_welt_pruefsumme(w) == stand && eb_spielstand_sicher(&s), "Diskette: der alte Stand ist noch da");
    s.ablage = &ablage;
    s.plaetze_bekannt = 0;
}

static void test_speichern_fehler(void)
{
    eb_welt *w = &welt_a;
    uint32_t stand;
    uint8_t weg, i;
    int gut = 1;
    int k;

    ablage_leeren();
    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, 640, 360);
    s.kein_spiel = 0;
    pruefe(eb_spielstand_speichern(&s, 0) == EB_STAND_OK, "Fehler: guter Stand als Grundlage");
    stand = eb_welt_pruefsumme(w);

    /* Platte voll, an verschiedenen Stellen: der alte Stand bleibt */
    eb_welt_tick(w);
    printf("   (Spielstand der Vorführung: %u Byte)\n", (unsigned)groessen[0]);
    for (k = 0; k < (int)groessen[0]; k += 1777) {
        passt = (uint32_t)k;
        gut = gut && eb_spielstand_speichern(&s, 0) == EB_STAND_SCHREIBFEHLER;
    }
    pruefe(gut && s.plaetze[0].zustand == EB_PLATZ_GUT, "Platte voll: alter Stand bleibt");
    s.auto_platz = EB_PLAETZE_HAND;
    s.fenster = EB_FENSTER_KEINES;
    pruefe(!eb_menue_beenden(&s) && s.fenster == EB_FENSTER_MENUE && s.meldung != 0,
           "Platte voll: Beenden warnt erst");
    bild();
    pruefe(eb_menue_beenden(&s), "Platte voll: beim zweiten Mal wird beendet");
    {
        const eb_ablage *merke = s.ablage;

        s.ablage = 0;
        s.nachfrage = 0;
        s.fenster = EB_FENSTER_KEINES;
        pruefe(!eb_menue_beenden(&s) && eb_menue_beenden(&s), "Ohne Speicherplatz: Beenden warnt erst");
        s.ablage = merke;
    }
    passt = PLATZGROESSE;
    gut = eb_spielstand_laden(&s, 0, &weg) == EB_STAND_OK && eb_welt_pruefsumme(w) == stand;
    pruefe(gut, "Platte voll: alter Stand lässt sich laden");

    /* Jede Beschädigung wird erkannt, das laufende Spiel bleibt */
    eb_welt_tick(w);
    stand = eb_welt_pruefsumme(w);
    gut = 1;
    for (k = 0; k < (int)groessen[0]; k += 331) {
        platten[0][k] ^= 0x10;
        gut = gut && eb_spielstand_laden(&s, 0, &weg) != EB_STAND_OK && !weg
              && eb_welt_pruefsumme(w) == stand;
        platten[0][k] ^= 0x10;
    }
    pruefe(gut, "Beschädigt: erkannt, laufendes Spiel bleibt");
    k = (int)groessen[0];
    groessen[0] = 5000;
    pruefe(eb_spielstand_laden(&s, 0, &weg) == EB_STAND_BESCHAEDIGT && !weg, "Abgeschnitten: erkannt");
    groessen[0] = (uint32_t)k;
    /* Lesefehler erst beim zweiten Lesen: neues Spiel statt Absturz */
    eb_spielstand_liste(&s);
    eb_menue_oeffnen(&s, EB_FENSTER_LADEN);
    s.auto_aus = 1;
    faelle_kaputt = 7 + k / 100 + 7 + 120;
    im_fenster(100, 36);
    pruefe(s.fenster == EB_FENSTER_MENUE && s.kein_spiel && s.meldung == TXT_STAND_4
               && w->tick == 0 && w->firmen[0].aktiv,
           "Lesefehler beim Laden: zurück ins Startmenü");
    s.auto_aus = 0;
    faelle_kaputt = 0;
    /* Andere Spieldaten: in der Liste grau, mit Begründung */
    {
        static eb_spieldaten andere;

        andere = eb_standarddaten;
        andere.bahnhof++;
        w->daten = &andere;
        eb_spielstand_liste(&s);
        pruefe(s.plaetze[0].zustand == EB_STAND_ANDERE_DATEN
                   && eb_spielstand_neuester(&s) == EB_KEIN_PLATZ,
               "Andere Spieldaten: nicht ladbar, aber erklärt");
        w->daten = &eb_standarddaten;
    }
    for (i = 0; i < EB_PLAETZE; i++) {
        groessen[i] = 0;
    }
    s.ablage = NULL;
    eb_menue_oeffnen(&s, EB_FENSTER_MENUE);
    im_fenster(MENUE_KNOPF(2));
    pruefe(s.fenster == EB_FENSTER_MENUE, "Ohne Ablage: Speichern ist gesperrt");
}

#define BIT(klang) ((uint16_t)1 << (klang))

static void test_klang(void)
{
    eb_welt *w = &welt_a;
    uint16_t gehoert = 0;
    uint8_t x, y, laut = 0;
    int i;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, 640, 360);
    s.kein_spiel = 0;
    s.auto_aus = 1;
    s.mit_ton = 1;
    s.lautstaerke = 3;
    (void)eb_klang_abholen(&s);

    /* Bauen, ablehnen, zurücknehmen: neben dem ersten Bahnhof ins Freie */
    x = (uint8_t)(w->bahnhoefe[0].feld & 255);
    y = (uint8_t)(w->bahnhoefe[0].feld >> 8);
    eb_spiel_werkzeug(&s, EB_WERKZEUG_BAHNHOF);
    auf_feld(x, y);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(eb_klang_abholen(&s) == 0, "Ton: wo nichts zu tun ist, bleibt es still");
    for (i = 0; i < 100 && s.plan.ergebnis == EB_OK; i++) {
        auf_feld(x - 5 + i % 10, y - 5 + i / 10);
    }
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(eb_klang_abholen(&s) == BIT(EB_KLANG_NEIN), "Ton: Bahnhof ohne Gleis geht nicht");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
    for (i = 0; i < 100 && (s.plan.anzahl == 0 || s.plan.ergebnis != EB_OK); i++) {
        eb_spiel_abbrechen(&s);
        eb_spiel_werkzeug(&s, EB_WERKZEUG_GLEIS);
        auf_feld(x - 5 + i % 10, y - 5 + i / 10);
        eb_spiel_klick(&s, 1);
        auf_feld(x - 4 + i % 10, y - 5 + i / 10);
    }
    eb_spiel_klick(&s, 0);
    pruefe(eb_klang_abholen(&s) == BIT(EB_KLANG_GLEIS), "Ton: Gleis bauen hämmert");
    pruefe(eb_klang_abholen(&s) == 0, "Ton: jedes Geräusch kommt nur einmal");
    eb_spiel_rueckgaengig(&s);
    pruefe(eb_klang_abholen(&s) == BIT(EB_KLANG_ABRISS), "Ton: Rückgängig reißt ab");
    eb_spiel_rueckgaengig(&s);
    pruefe(eb_klang_abholen(&s) == BIT(EB_KLANG_NEIN), "Ton: ein zweites Mal geht nicht");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_HAND);

    /* Züge im Bild */
    pruefe(eb_klang_fahrt(&s) == 0, "Ton: in der Pause fährt nichts");
    eb_spiel_tempo(&s, 3);
    for (i = 0; i < 2000; i++) {
        eb_spiel_zeit(&s, 50);
        s.fenster = EB_FENSTER_KEINES;
        gehoert = (uint16_t)(gehoert | eb_klang_abholen(&s));
        laut = eb_klang_fahrt(&s) > laut ? eb_klang_fahrt(&s) : laut;
    }
    pruefe((gehoert & BIT(EB_KLANG_PFIFF)) != 0 && (gehoert & BIT(EB_KLANG_ERLOES)) != 0,
           "Ton: Züge im Bild pfeifen und bringen Geld");
    pruefe(laut > 150, "Ton: in der Nähe fährt es laut");
    while (s.ansicht.stufe > EB_STUFE_WEIT) {
        eb_spiel_zoom(&s, 0);
    }
    gehoert = 0;
    laut = 0;
    for (i = 0; i < 1000; i++) {
        eb_spiel_zeit(&s, 50);
        s.fenster = EB_FENSTER_KEINES;
        gehoert = (uint16_t)(gehoert | eb_klang_abholen(&s));
        laut = eb_klang_fahrt(&s) > laut ? eb_klang_fahrt(&s) : laut;
    }
    pruefe((gehoert & (BIT(EB_KLANG_PFIFF) | BIT(EB_KLANG_ERLOES))) == 0 && laut == 0,
           "Ton: ganz herausgezoomt sind Züge still");
    eb_spiel_tempo(&s, 0);

    /* Regler und Taste */
    eb_menue_oeffnen(&s, EB_FENSTER_MENUE);
    im_fenster(214, 150);
    pruefe(s.lautstaerke == 4 && eb_klang_abholen(&s) != 0, "Ton: Plus macht lauter und spielt etwas vor");
    im_fenster(162, 150);
    im_fenster(162, 150);
    pruefe(s.lautstaerke == 2, "Ton: Minus macht leiser");
    im_fenster(201, 150);
    pruefe(s.lautstaerke == EB_LAUTSTAERKEN, "Ton: Klick auf den letzten Balken ist ganz laut");
    im_fenster(214, 150);
    pruefe(s.lautstaerke == EB_LAUTSTAERKEN, "Ton: lauter geht es nicht");
    eb_spiel_taste(&s, EB_TASTE_TON);
    pruefe(s.lautstaerke == 0, "Ton: M schaltet auch im Menü aus");
    eb_spiel_taste(&s, EB_TASTE_TON);
    pruefe(s.lautstaerke == EB_LAUTSTAERKEN, "Ton: noch einmal M ist so laut wie vorher");
    s.mit_ton = 0;
    im_fenster(162, 150);
    pruefe(s.lautstaerke == EB_LAUTSTAERKEN, "Ton: ohne Tonausgabe gibt es keinen Regler");
    (void)eb_klang_abholen(&s);
    eb_menue_start(&s);
    pruefe(eb_klang_abholen(&s) == BIT(EB_KLANG_MELODIE), "Ton: Startmenü mit Melodie");
    s.kein_spiel = 0;
    s.auto_aus = 0;
}

static void test_wild_menue(void)
{
    uint32_t z = 4242;
    int gut = 1;
    int i;

    ablage_leeren();
    eb_vorfuehrung(&welt_a, (uint32_t)sizeof(welt_a), 1838);
    eb_spiel_start(&s, &welt_a, 0, 640, 360);
    s.ablage = &ablage;
    for (i = 0; i < 3000; i++) {
        z = z * 1103515245U + 12345U;
        passt = i % 50 < 5 ? 3000 : PLATZGROESSE;
        if (s.fenster < EB_FENSTER_MENUE) {
            eb_spiel_tempo(&s, 3);
            eb_spiel_zeit(&s, 200);
            eb_menue_oeffnen(&s, (uint8_t)(EB_FENSTER_MENUE + (z >> 12) % 3));
        }
        im_fenster((int)((z >> 8) % 300), (int)((z >> 18) % 167));
        if ((z >> 28) == 3) {
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        }
        gut = gut && s.auto_platz < EB_PLAETZE && welt_a.firmen[0].aktiv
              && welt_a.daten == &eb_standarddaten;
        if (!gut) {
            printf("   Klick %d: Platz %d, Firma %d, Tick %u, Fenster %d, Meldung %d\n", i,
                   s.auto_platz, welt_a.firmen[0].aktiv, (unsigned)welt_a.tick, s.fenster,
                   s.meldung);
            break;
        }
    }
    pruefe(gut, "Wildes Klicken im Menü");
    s.ablage = NULL;
}

/* Spielt mit höchstem Tempo, bis die Zeitung erscheint. Ergebnis 0 = kam nicht */
static int bis_zeitung(void)
{
    int i;

    eb_spiel_tempo(&s, 3);
    for (i = 0; i < 1000 && s.fenster != EB_FENSTER_ZEITUNG; i++) {
        eb_spiel_zeit(&s, 50);
    }
    return s.fenster == EB_FENSTER_ZEITUNG;
}

static void test_zeitung(int16_t breite, int16_t hoehe)
{
    eb_welt *w = &welt_a;
    uint32_t tick;

    /* Ohne ein einziges Gleis gibt es nichts zu berichten */
    ablage_leeren();
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER);
    eb_spiel_start(&s, w, 0, breite, hoehe);
    s.kein_spiel = 0;
    pruefe(!bis_zeitung() && w->datum.jahr > 1838, "Zeitung: kommt nicht, wenn nichts geschah");

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, breite, hoehe);
    eb_spiel_taste(&s, EB_TASTE_ZEITUNG);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Zeitung: im ersten Jahr gibt es noch keine");
    eb_spiel_taste(&s, EB_TASTE_ZUEGE);
    pruefe(bis_zeitung() && w->datum.jahr == 1839 && w->datum.monat == 1 && w->datum.tag == 1
               && w->datum.viertel == 0,
           "Zeitung: erscheint am 1. Januar");
    bild();
    pruefe(eb_fenster_y(&s) >= EB_LEISTE_HOEHE
               && eb_fenster_y(&s) + eb_fenster_hoehe(&s) <= hoehe - EB_LEISTE_HOEHE,
           "Zeitung: passt zwischen die Leisten");
    tick = w->tick;
    eb_spiel_zeit(&s, 1000);
    pruefe(w->tick == tick, "Zeitung: die Zeit steht");
    im_fenster(250, 155);
    pruefe(s.fenster == EB_FENSTER_ZUEGE && eb_spiel_zeit(&s, 200) > 0,
           "Zeitung: danach ist das alte Fenster wieder da und die Zeit läuft");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    ins_bild(150, 5);
    pruefe(s.fenster == EB_FENSTER_ZEITUNG, "Zeitung: Klick auf die Kasse zeigt sie noch einmal");
    eb_spiel_taste(&s, EB_TASTE_ZEITUNG);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Zeitung: Taste J schließt sie");

    /* Wer gerade zieht, wird nicht unterbrochen */
    while (w->datum.monat != 12 || w->datum.tag != 30) {
        eb_welt_tick(w);
    }
    s.ansicht.zieht = 1;
    eb_spiel_tempo(&s, 3);
    eb_spiel_zeit(&s, 250);
    pruefe(s.fenster == EB_FENSTER_KEINES && w->datum.jahr == 1840 && s.zeitung_faellig,
           "Zeitung: wartet, solange die Maus zieht");
    s.ansicht.zieht = 0;
    eb_spiel_zeit(&s, 1);
    pruefe(s.fenster == EB_FENSTER_ZEITUNG, "Zeitung: erscheint nach dem Loslassen");
}

/* Knöpfe im Fenster Bank: Leihen unten rechts, Tilgen je Zinssatz darüber */
static void test_bankfenster(int16_t breite, int16_t hoehe)
{
    eb_welt *w = &welt_a;
    eb_firma *f = &w->firmen[0];
    uint32_t z = 4711;
    int gut = 1;
    int i;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, breite, hoehe);
    f->kasse = 200000;
    eb_spiel_maus(&s, 5, EB_LEISTE_HOEHE + EB_BAUKNOPF_BANK * EB_BAUKNOPF_HOEHE + 5);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_BANK, "Bank: Knopf öffnet das Fenster");
    bild();
    im_fenster(270, 155);
    pruefe(f->anzahl_anleihen == 1 && f->kasse == 225000, "Bank: Leihen bringt 25000 Taler");
    w->konjunktur = 0;
    im_fenster(270, 155);
    w->konjunktur = 4;
    im_fenster(270, 155);
    pruefe(f->anzahl_anleihen == 3 && f->anleihen[0] == 6 && f->anleihen[1] == 8
               && f->anleihen[2] == 4,
           "Bank: jede Lage hat ihren Zins");
    bild();
    im_fenster(270, 63);
    pruefe(f->anzahl_anleihen == 2 && f->anleihen[0] == 6 && f->anleihen[1] == 4,
           "Bank: oben steht die teuerste, Tilgen trifft genau sie");
    im_fenster(270, 77);
    pruefe(f->anzahl_anleihen == 1 && f->anleihen[0] == 6 && f->kasse == 225000,
           "Bank: zweite Zeile, zweite Anleihe");
    f->kasse = 100;
    im_fenster(270, 63);
    pruefe(f->anzahl_anleihen == 1 && f->kasse == 100, "Bank: Tilgen geht nur mit genug Geld");
    eb_spiel_taste(&s, EB_TASTE_BANK);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Bank: Taste F schließt es");

    for (i = 0; i < 5000; i++) {
        z = z * 1103515245U + 12345U;
        if (s.fenster != EB_FENSTER_BANK) {
            eb_spiel_taste(&s, EB_TASTE_BANK);
        }
        w->konjunktur = (uint8_t)((z >> 12) % 5);
        f->kasse = (int32_t)(z >> 8) % 3000000 - 500000;
        im_fenster((int)((z >> 8) % 100) + 200, (int)((z >> 18) % 154) + 13);
        gut = gut && f->anzahl_anleihen <= EB_MAX_ANLEIHEN;
        if (i % 100 == 0) {
            bild();
        }
    }
    pruefe(gut, "Bank: wildes Klicken");
    eb_spiel_abbrechen(&s);
}

/* Knöpfe im Fenster Börse, die Warnung und das Ende durch eine Übernahme */
static void test_boersenfenster(int16_t breite, int16_t hoehe)
{
    eb_welt *w = &welt_a;
    uint32_t z = 815;
    int gut = 1;
    int i;

    ablage_leeren();
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 3, EB_STUFE_SCHWER);
    s.gegner = 0;
    eb_spiel_start(&s, w, 0, breite, hoehe);
    s.kein_spiel = 0;
    eb_spiel_taste(&s, EB_TASTE_BOERSE);
    pruefe(s.fenster == EB_FENSTER_BOERSE, "Börse: Taste O öffnet das Fenster");
    bild();
    im_fenster(140, 5);
    pruefe(s.fenster == EB_FENSTER_BANK, "Börse: Reiter zur Bank");
    im_fenster(200, 5);
    pruefe(s.fenster == EB_FENSTER_BOERSE, "Börse: Reiter zurück");
    im_fenster(50, 43 + 13 * 2 + 5);
    pruefe(s.fenster_firma == 2, "Börse: Klick auf die Zeile wählt eine Firma");
    im_fenster(190, 118);
    im_fenster(165, 118);
    pruefe(w->firmen[2].aktien[0] == 11 && w->firmen[0].kasse < 100000, "Börse: zehn und eine kaufen");
    im_fenster(190, 143);
    pruefe(w->firmen[2].aktien[0] == 1, "Börse: zehn verkaufen");
    im_fenster(190, 143);
    im_fenster(165, 143);
    im_fenster(165, 143);
    pruefe(w->firmen[2].aktien[0] == 0, "Börse: nicht mehr verkaufen, als man hat");
    bild();
    w->firmen[2].aktien[0] = 50;
    im_fenster(255, 158);
    pruefe(w->firmen[2].aktiv, "Börse: ohne Mehrheit keine Übernahme");
    w->firmen[2].aktien[0] = 51;
    w->firmen[0].kasse = 400000;
    bild();
    im_fenster(255, 158);
    pruefe(!w->firmen[2].aktiv && w->firmen[2].uebernommen == 1, "Börse: Knopf übernimmt die Firma");
    bild();
    eb_spiel_taste(&s, EB_TASTE_BOERSE);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Börse: Taste O schließt es");

    /* Ein Gegner kauft sich ein */
    w->datum.tag = 2; /* am 1. Januar gibt es andere Meldungen */
    eb_hinweis_start(&s);
    w->firmen[0].aktien[1] = 9;
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 0, "Börse: bei neun Aktien noch keine Warnung");
    w->firmen[0].aktien[1] = 19;
    eb_hinweis_tick(&s);
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 1, "Börse: Warnung ab zehn, nur einmal");
    bild();
    ins_bild(40, 20);
    pruefe(s.fenster == EB_FENSTER_BOERSE && s.fenster_firma == 0, "Börse: Klick zeigt die eigene Firma");
    bild();

    for (i = 0; i < 4000; i++) {
        z = z * 1103515245U + 12345U;
        if (s.fenster != EB_FENSTER_BOERSE) {
            eb_spiel_taste(&s, EB_TASTE_BOERSE);
        }
        if (i % 40 == 0) {
            w->firmen[0].kasse = (int32_t)(z >> 8) % 3000000;
            memset(w->firmen[1].gekauft, 0, sizeof(w->firmen[1].gekauft));
            memset(w->firmen[3].gekauft, 0, sizeof(w->firmen[3].gekauft));
        }
        im_fenster((int)((z >> 8) % 290) + 5, (int)((z >> 18) % 125) + 40);
        gut = gut && w->firmen[0].aktiv && w->firmen[0].kasse >= 0;
        if (i % 100 == 0) {
            bild();
        }
    }
    pruefe(gut, "Börse: wildes Klicken");
    eb_spiel_abbrechen(&s);
}

static void tage(int anzahl);

/* Ein Gegner übernimmt den Spieler mitten im Jahr */
static void test_uebernommen(void)
{
    eb_welt *w = &welt_a;
    eb_befehl b = {0};

    ablage_leeren();
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 1, EB_STUFE_SCHWER);
    eb_spiel_start(&s, w, 0, 640, 360);
    s.kein_spiel = 0;
    tage(40);
    w->firmen[0].aktien[1] = 51;
    w->firmen[1].kasse = 900000;
    b.tick = w->tick;
    b.firma = 1;
    b.art = EB_BEFEHL_UEBERNEHMEN;
    pruefe(eb_welt_befehl(w, &b) == EB_OK, "Übernommen: ein Gegner greift zu");
    tage(2);
    pruefe(s.fenster == EB_FENSTER_ZEITUNG && eb_zeitung_pleite(&s),
           "Übernommen: Die Zeitung erscheint sofort");
    bild();
    im_fenster(250, 155);
    pruefe(s.fenster == EB_FENSTER_MENUE && s.kein_spiel, "Übernommen: danach kommt das Startmenü");
}

/* Springt zum letzten Tag vor dem Zieljahr und spielt darüber hinweg */
static void zum_ziel(uint8_t gegner, int32_t eigene, int32_t fremde)
{
    eb_welt *w = &welt_a;

    ablage_leeren();
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, gegner, EB_STUFE_SCHWER);
    eb_spiel_start(&s, w, 0, 640, 360);
    s.kein_spiel = 0;
    w->datum.jahr = (uint16_t)(w->daten->zieljahr - 1);
    w->datum.monat = 12;
    w->datum.tag = 29;
    w->firmen[0].kasse = eigene;
    w->firmen[1].kasse = fremde;
}

/* Fenster „Aufgaben“, Zeitung mit Ereignis und das Ende der Etappen */
static void test_aufgaben(void)
{
    const eb_szenario *z = eb_standarddaten.szenario;
    eb_welt *w = &welt_a;
    int i, e;

    ablage_leeren();
    for (i = 0; i < 2; i++) {
        eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 3, EB_STUFE_SCHWER);
        eb_spiel_start(&s, w, 0, i ? 320 : 640, i ? 200 : 360);
        s.kein_spiel = 0;
        eb_spiel_taste(&s, EB_TASTE_AUFGABEN);
        pruefe(s.fenster == EB_FENSTER_KEINES, "Aufgaben: nicht im freien Spiel");
        pruefe(eb_spielstand_szenario(w, 0), "Aufgaben: Szenario beginnt");
        eb_spiel_taste(&s, EB_TASTE_AUFGABEN);
        pruefe(s.fenster == EB_FENSTER_AUFGABEN, "Aufgaben: Taste E");
        w->aufgaben[0] = EB_AUFGABE_ERLEDIGT;
        w->aufgaben[1] = EB_AUFGABE_VERPASST;
        bild();
        eb_spiel_taste(&s, EB_TASTE_SPRACHE);
        bild();
        im_fenster(200, 5);
        pruefe(s.fenster == EB_FENSTER_RANG, "Aufgaben: Reiter zur Rangliste");
        bild();
        im_fenster(260, 5);
        pruefe(s.fenster == EB_FENSTER_AUFGABEN, "Aufgaben: Reiter zurück");
        im_fenster(80, 5);
        pruefe(s.fenster == EB_FENSTER_BANK, "Aufgaben: Reiter zur Bank");
        bild();
        eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    }

    /* Jedes Ereignis steht in der Zeitung oder kommt als Hinweis */
    for (i = 0; i < 2 * z->anzahl_ereignisse; i++) {
        eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER);
        eb_spielstand_szenario(w, 0);
        eb_spiel_start(&s, w, 0, 320, 200);
        s.kein_spiel = 0;
        eb_spiel_sprache(&s, (uint8_t)(i & 1));
        w->datum.jahr = (uint16_t)(z->ereignisse[i / 2].jahr - 1);
        w->datum.monat = 12;
        w->datum.tag = 30;
        w->firmen[0].dieses_jahr[EB_POSTEN_ERLOES] = i & 2 ? 5000 : 0;
        tage(2);
        while (s.fenster > EB_FENSTER_ZEITUNG) {
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        }
        pruefe(i & 2 ? s.fenster == EB_FENSTER_ZEITUNG : s.anzahl_hinweise > 0,
               "Ereignis: Zeitung oder Hinweis");
        bild();
    }

    /* Die drei Etappen: Zeitung, Aufgaben und zuletzt die Auswertung */
    for (e = 0; e < EB_ETAPPEN; e++) {
        eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 1, EB_STUFE_SCHWER);
        eb_spielstand_szenario(w, 0);
        eb_spiel_start(&s, w, 0, 320, 200);
        s.kein_spiel = 0;
        w->datum.jahr = (uint16_t)(z->ende[e] - 1);
        w->datum.monat = 12;
        w->datum.tag = 30;
        w->firmen[0].kasse = 20000000;
        w->firmen[0].dieses_jahr[EB_POSTEN_ERLOES] = 5000;
        tage(2);
        pruefe(s.fenster == EB_FENSTER_ZEITUNG, "Etappe: zuerst die Zeitung");
        eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        pruefe(s.fenster == EB_FENSTER_ETAPPE, "Etappe: dann die Aufgaben");
        bild();
        im_fenster(240, 156);
        if (e == EB_ETAPPEN - 1) {
            pruefe(s.fenster == EB_FENSTER_ZIEL && w->firmen[0].platz == 1,
                   "Etappe: am Ende die Auswertung");
            bild();
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        }
        pruefe(s.fenster == EB_FENSTER_KEINES, "Etappe: danach geht es weiter");
        i = (int)w->tick;
        tage(3);
        pruefe((int)w->tick > i && s.fenster == EB_FENSTER_KEINES, "Etappe: nur einmal");
    }

    /* Erledigt mitten im Jahr: ein Hinweis, der zum Fenster führt */
    s.anzahl_hinweise = 0;
    w->aufgaben[0] = EB_AUFGABE_ERLEDIGT;
    s.war_aufgabe[0] = EB_AUFGABE_OFFEN;
    tage(2);
    pruefe(s.anzahl_hinweise == 1, "Aufgabe erledigt: Hinweis");
    bild();
    eb_spiel_maus(&s, 40, 22);
    eb_spiel_klick(&s, 1);
    eb_spiel_klick(&s, 0);
    pruefe(s.fenster == EB_FENSTER_AUFGABEN, "Aufgabe erledigt: Klick öffnet das Fenster");
}

static void test_rangliste(void)
{
    eb_welt *w = &welt_a;
    int i;

    for (i = 0; i < 2; i++) {
        ablage_leeren();
        eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 3, EB_STUFE_SCHWER);
        eb_spiel_start(&s, w, 0, i ? 320 : 640, i ? 200 : 360);
        s.kein_spiel = 0;
        eb_spiel_taste(&s, EB_TASTE_RANG);
        pruefe(s.fenster == EB_FENSTER_RANG,
               "Rangliste: Taste R öffnet das Fenster");
        bild();
        im_fenster(140, 5);
        pruefe(s.fenster == EB_FENSTER_BANK, "Rangliste: Reiter zur Bank");
        im_fenster(255, 5);
        pruefe(s.fenster == EB_FENSTER_RANG, "Rangliste: Reiter zurück");
        w->datum.jahr = 1914;
        w->firmen[1].aktiv = 0;
        w->firmen[1].uebernommen = 3;
        w->firmen[2].aktiv = 0;
        w->firmen[2].minusjahre = 2;
        w->verlauf[3][40] = -32000;
        w->verlauf[3][41] = 32000;
        bild();
        w->datum.jahr = 2200;
        bild();
        eb_spiel_taste(&s, EB_TASTE_RANG);
        pruefe(s.fenster == EB_FENSTER_KEINES, "Rangliste: Taste R schließt es");
    }

    /* Sieg: Im Vorjahr war nichts los, also ohne Zeitung davor */
    zum_ziel(3, 3000000, 100000);
    eb_spiel_taste(&s, EB_TASTE_BANK);
    tage(12);
    pruefe(s.fenster == EB_FENSTER_ZIEL && w->firmen[0].platz == 1 && w->datum.tag == 1,
           "Ziel: am 1. Januar erscheint die Auswertung");
    bild();
    i = (int)w->tick;
    tage(3);
    pruefe((int)w->tick == i, "Ziel: solange steht die Zeit");
    eb_spiel_taste(&s, EB_TASTE_SPRACHE);
    bild();
    im_fenster(240, 156);
    pruefe(s.fenster == EB_FENSTER_BANK, "Ziel: „Weiterspielen“ führt zum Fenster davor");
    tage(8);
    pruefe((int)w->tick > i && s.fenster == EB_FENSTER_BANK, "Ziel: sie kommt nur einmal");
    im_fenster(255, 5);
    bild();

    /* Niederlage, mit Zeitung davor, und die Maus zieht gerade */
    zum_ziel(1, 50000, 5000000);
    w->firmen[0].dieses_jahr[EB_POSTEN_ERLOES] = 5000;
    s.ansicht.zieht = 1;
    tage(10);
    pruefe(s.fenster == EB_FENSTER_KEINES, "Ziel: wartet, solange die Maus zieht");
    s.ansicht.zieht = 0;
    tage(2);
    pruefe(s.fenster == EB_FENSTER_ZEITUNG, "Ziel: zuerst kommt die Zeitung");
    bild();
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_ZIEL && w->firmen[0].platz == 2, "Ziel: danach die Auswertung");
    bild();
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_KEINES && !s.kein_spiel, "Ziel: Esc spielt weiter");

    /* Ohne Gegner, und wer gerade pleite ist, sieht keine Auswertung */
    zum_ziel(0, 700000, 0);
    tage(12);
    pruefe(s.fenster == EB_FENSTER_ZIEL, "Ziel: auch ohne Gegner");
    bild();
    zum_ziel(1, -500000, 100000);
    w->firmen[0].minusjahre = 1;
    tage(12);
    pruefe(s.fenster == EB_FENSTER_ZEITUNG && eb_zeitung_pleite(&s), "Ziel: Pleite geht vor");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_MENUE && s.kein_spiel, "Ziel: dann ist das Spiel zu Ende");
}

static void test_pleite(void)
{
    eb_welt *w = &welt_a;
    uint32_t groesse;

    ablage_leeren();
    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, 640, 360);
    s.ablage = &ablage;
    s.kein_spiel = 0;
    s.auto_aus = 0;
    eb_spielstand_auto_waehlen(&s);
    w->firmen[0].kasse = -5000000;
    pruefe(bis_zeitung() && w->firmen[0].minusjahre == 1, "Pleite: erst kommt die Warnung");
    bild();
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_KEINES && !s.kein_spiel, "Pleite: nach der Warnung geht es weiter");
    while (w->datum.monat != 12 || w->datum.tag != 30) {
        eb_spiel_zeit(&s, 25);
    }
    s.ansicht.zieht = 1;
    pruefe(bis_zeitung() && w->firmen[0].minusjahre == 2 && w->datum.jahr == 1840,
           "Pleite: beim zweiten Mal ist Schluss, auch mitten im Ziehen");
    bild();
    groesse = s.plaetze[s.auto_platz].folge;
    pruefe(eb_menue_beenden(&s) && s.plaetze[s.auto_platz].folge == groesse
               && s.plaetze[s.auto_platz].jahr == 1839 && s.plaetze[s.auto_platz].monat == 10,
           "Pleite: der letzte automatische Stand bleibt der vom Oktober");
    im_fenster(250, 155);
    pruefe(s.fenster == EB_FENSTER_MENUE && s.kein_spiel, "Pleite: danach kommt das Startmenü");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.fenster == EB_FENSTER_MENUE, "Pleite: zurück ins Spiel geht nicht");
    im_fenster(MENUE_KNOPF(0));
    pruefe(s.fenster == EB_FENSTER_KEINES && w->firmen[0].minusjahre == 1
               && w->datum.jahr == 1839 && w->datum.monat == 10,
           "Pleite: Weiterspielen beginnt im Oktober davor");
    s.ablage = NULL;
}

static void tage(int anzahl)
{
    eb_spiel_tempo(&s, 3);
    for (; anzahl > 0; anzahl--) {
        eb_spiel_zeit(&s, 100);
    }
}

static void test_hinweise(void)
{
    static eb_spieldaten daten;
    uint16_t jahr;
    int passt = 1;
    eb_welt *w = &welt_a;
    uint32_t stand;
    int i;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_spiel_start(&s, w, 0, 640, 360);
    tage(20);
    pruefe(s.anzahl_hinweise == 0, "Hinweis: im normalen Betrieb keiner");

    /* Zug 1 findet kein Gleis mehr */
    w->zuege[0].zustand = EB_ZUG_OHNE_WEG;
    while (w->datum.viertel != 0) {
        w->datum.viertel = (uint8_t)((w->datum.viertel + 1) % 4);
    }
    eb_hinweis_tick(&s);
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 1 && s.hinweise[0].nummer == 0, "Hinweis: kein Gleis, nur einmal");
    bild();
    stand = eb_welt_pruefsumme(w);
    ins_bild(40, 20);
    pruefe(s.fenster == EB_FENSTER_ZUG && s.fenster_zug == 0 && s.anzahl_hinweise == 0
               && eb_welt_pruefsumme(w) == stand,
           "Hinweis: Klick öffnet das Fenster des Zuges");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);

    /* Zug 2 wartet: erst nach 60 Tagen melden */
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        w->zuege[i].zustand = EB_ZUG_HAELT; /* die Welt steht hier still */
    }
    eb_hinweis_tick(&s);
    w->zuege[1].zustand = EB_ZUG_WARTET;
    for (i = 0; i < 59; i++) {
        eb_hinweis_tick(&s);
    }
    pruefe(s.anzahl_hinweise == 0, "Hinweis: kurzes Warten ist normal");
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 1 && s.hinweise[0].nummer == 1, "Hinweis: nach 60 Tagen Warten");
    w->zuege[1].zustand = EB_ZUG_FAEHRT;
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 0, "Hinweis: verschwindet, wenn der Zug wieder fährt");

    /* Kasse, und nach zehn Sekunden ist er weg */
    w->firmen[0].kasse = -1;
    eb_hinweis_tick(&s);
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 1, "Hinweis: Kasse im Minus, nur einmal");
    for (i = 0; i < 99; i++) {
        eb_hinweis_zeit(&s, 100);
    }
    pruefe(s.anzahl_hinweise == 1, "Hinweis: fast zehn Sekunden zu sehen");
    eb_hinweis_zeit(&s, 100);
    pruefe(s.anzahl_hinweise == 0, "Hinweis: danach weg");

    /* Auf kleinen Bildschirmen wartet er, bis das Fenster zu ist */
    eb_spiel_start(&s, w, 0, 320, 200);
    w->zuege[0].zustand = EB_ZUG_OHNE_WEG;
    eb_hinweis_tick(&s);
    eb_spiel_taste(&s, EB_TASTE_ZUEGE);
    eb_hinweis_zeit(&s, 20000);
    pruefe(s.anzahl_hinweise == 1, "Hinweis: wartet hinter dem Fenster (320 x 200)");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    bild();
    eb_hinweis_zeit(&s, 20000);
    pruefe(s.anzahl_hinweise == 0, "Hinweis: läuft ab, sobald man ihn sieht (320 x 200)");

    /* Die Liste beim Kauf hat acht Zeilen, die Zeitung nennt zwei neue Loks */
    for (jahr = eb_standarddaten.startjahr; jahr <= eb_standarddaten.endjahr; jahr++) {
        int neue = 0, alle = 0;

        for (i = 0; i < eb_standarddaten.anzahl_lokarten; i++) {
            const eb_lokart *l = &eb_standarddaten.lokarten[i];

            neue += l->ab_jahr == jahr;
            alle += l->ab_jahr <= jahr && jahr <= l->bis_jahr;
        }
        passt = passt && neue <= 2 && alle >= 1 && alle <= 8;
    }
    pruefe(passt, "Loks: in jedem Jahr bis 1914 passen alle ins Fenster und in die Zeitung");

    /* Neue Lok in einem Jahr ohne Zeitung */
    daten = eb_standarddaten;
    daten.lokarten[1].ab_jahr = 1839;
    eb_spielstand_neue_welt(w, &daten, 0, 0, EB_STUFE_SCHWER);
    eb_spiel_start(&s, w, 0, 640, 360);
    while (w->datum.jahr == 1838) {
        eb_welt_tick(w);
    }
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 1 && s.hinweise[0].nummer == 1, "Hinweis: neue Lok");
    bild();
}

/* Neues Spiel mit Gegner: Er baut, geht pleite, und wir kaufen seine Strecken */
static void test_gegner(void)
{
    eb_welt *w = &welt_a;
    uint32_t gleise;
    int32_t kasse;
    int gut = 1;
    int i;

    ablage_leeren();
    eb_spielstand_neue_welt(w, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER);
    s.gegner = 1;
    eb_spiel_start(&s, w, 0, 320, 200);
    eb_menue_start(&s);
    im_fenster(250, 66);
    im_fenster(250, 66);
    bild();
    pruefe(s.gegner == 3 && s.kein_spiel, "Gegner: Anzahl im Startmenü wählbar");
    s.stufe = EB_STUFE_LEICHT;
    bild();
    im_fenster(250, 84);
    pruefe(s.stufe == EB_STUFE_MITTEL, "Stufe: nach leicht kommt mittel");
    im_fenster(250, 84);
    pruefe(s.stufe == EB_STUFE_SCHWER, "Stufe: nach mittel kommt schwer");
    im_fenster(250, 84);
    im_fenster(250, 84);
    pruefe(s.stufe == EB_STUFE_MITTEL, "Stufe: nach schwer beginnt es von vorn");
    im_fenster(MENUE_KNOPF(1));
    for (i = 1; i < EB_MAX_FIRMEN; i++) {
        gut = gut && w->firmen[i].aktiv && w->firmen[i].computer == i;
    }
    pruefe(gut && eb_spiel_firmenname(&s, 1) != eb_spiel_firmenname(&s, 2)
               && eb_spiel_firmenname(&s, 2) != eb_spiel_firmenname(&s, 3),
           "Gegner: drei verschiedene");
    pruefe(s.gegner == 3, "Gegner: Die Wahl bleibt für das nächste Spiel");
    eb_menue_start(&s);
    im_fenster(250, 66);
    im_fenster(MENUE_KNOPF(1));
    pruefe(!s.kein_spiel && !w->firmen[1].aktiv, "Gegner: ein Spiel ohne Gegner");
    eb_menue_start(&s);
    im_fenster(250, 66);
    s.frei = 0; /* die Wildklicks haben ihn verstellt */
    im_fenster(40, 66);
    bild();
    im_fenster(MENUE_KNOPF(1));
    pruefe(s.fenster == EB_FENSTER_KEINES && w->szenario == 0, "Menü: freies Spiel wählbar");
    s.frei = 0;
    s.gegner = 0;
    pruefe(!s.kein_spiel && w->firmen[0].aktiv && !w->firmen[0].computer && w->firmen[1].aktiv
               && w->firmen[1].computer && !w->firmen[2].aktiv,
           "Gegner: Ein neues Spiel hat einen");
    for (i = 0; i < 4 * 1440 && s.anzahl_hinweise == 0; i++) {
        eb_welt_tick(w);
        eb_hinweis_tick(&s);
    }
    pruefe(s.anzahl_hinweise >= 2 && w->bahnhoefe[s.hinweise[0].nummer].besitzer == 2,
           "Gegner: Hinweis auf seine neuen Bahnhöfe");
    bild();
    ins_bild(40, 20);
    pruefe(s.fenster == EB_FENSTER_KEINES && s.anzahl_hinweise >= 1, "Gegner: Klick zeigt den Bahnhof");
    bild();
    while (s.anzahl_hinweise > 0) {
        eb_hinweis_zeit(&s, 20000);
    }
    for (i = 0; i < 4 * 1440 && w->firmen[1].aktiv; i++) {
        w->firmen[1].kasse = -5000000;
        eb_welt_tick(w);
        s.anzahl_hinweise = 0;
        eb_hinweis_tick(&s);
    }
    pruefe(!w->firmen[1].aktiv && s.anzahl_hinweise > 0, "Gegner: Hinweis auf seine Pleite");
    s.zeitung_faellig = 0;
    bild();
    ins_bild(40, 20);
    pruefe(s.fenster == EB_FENSTER_BOERSE && s.fenster_firma == 1,
           "Gegner: Klick auf den Hinweis öffnet die Börse");
    gleise = w->firmen[1].gleise;
    kasse = w->firmen[0].kasse;
    w->firmen[0].kasse = 10;
    bild();
    im_fenster(255, 158);
    pruefe(w->firmen[0].gleise == 0, "Gegner: ohne Geld keine Übernahme");
    w->firmen[0].kasse = kasse;
    bild();
    im_fenster(255, 158);
    pruefe(gleise > 0 && w->firmen[0].gleise == gleise && w->firmen[0].kasse < kasse,
           "Gegner: Knopf in der Börse kauft seine Strecken");
    bild();
    kasse = w->firmen[0].kasse;
    im_fenster(255, 158);
    pruefe(w->firmen[0].kasse == kasse, "Gegner: danach ist der Knopf weg");
    s.anzahl_hinweise = 0;
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise == 0, "Gegner: gekaufte Bahnhöfe gelten nicht als neu");
    eb_spiel_abbrechen(&s);
}

static eb_auslastung messung;

/* Werkzeug Telegraf: bauen, Preis, Abriss, Hinweis zum Startjahr */
static void test_telegrafwerkzeug(void)
{
    eb_welt *w = &welt_b;
    eb_firma *f = &w->firmen[0];
    const eb_befehl gruenden = {0, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0, 0, 0, 0, {0}};
    int32_t kasse, gleis, feld;
    int x, y, i, gut;

    eb_welt_anlegen(w, (uint32_t)sizeof(*w), 1838, &eb_standarddaten);
    w->datum.jahr = w->daten->telegraf_ab;
    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 1;
    w->staedte[0].ort.x = 100;
    w->staedte[0].ort.y = 90;
    eb_welt_befehl(w, &gruenden);
    eb_spiel_start(&s, w, 0, 640, 360);
    eb_ansicht_zentrieren(&s.ansicht, 100, 90);
    x = 96;
    y = 88;
    gleis = w->daten->leitung_gleis;
    feld = w->daten->leitung_feld;
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS);
    ziehen(x, y, x + 6, y + 3);
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF);
    pruefe(s.werkzeug == EB_WERKZEUG_TELEGRAF, "Telegraf: Taste wählt das Werkzeug");
    kasse = f->kasse;
    auf_feld(x, y);
    eb_spiel_klick(&s, 1);
    auf_feld(x + 6, y + 3);
    gut = s.plan.kosten == 7 * gleis;
    bild();
    eb_spiel_klick(&s, 0);
    pruefe(gut && kasse - f->kasse == 7 * gleis,
           "Telegraf: nimmt von zwei Wegen den am eigenen Gleis, Preis wie angezeigt");
    kasse = f->kasse;
    klicken(x, y + 5);
    pruefe(kasse - f->kasse == feld && eb_karte_leitung(&w->karte, eb_karte_feld((uint8_t)x, (uint8_t)(y + 5))),
           "Telegraf: ein Klick baut ein Feld");
    eb_spiel_werkzeug(&s, EB_WERKZEUG_ABRISS);
    klicken(x, y + 5);
    gut = !eb_karte_leitung(&w->karte, eb_karte_feld((uint8_t)x, (uint8_t)(y + 5)));
    ziehen(x, y, x + 6, y + 3);
    gut = gut && f->gleise == 0 && eb_karte_leitung(&w->karte, eb_karte_feld((uint8_t)x, (uint8_t)y));
    ziehen(x, y, x + 6, y + 3);
    for (i = 0; i < EB_LEITUNG_BYTES; i++) {
        gut = gut && w->karte.leitung[i] == 0;
    }
    pruefe(gut, "Telegraf: Abriss nimmt erst das Gleis, beim zweiten Mal die Leitung");
    bild();

    /* Vor der Zeit: Grund mit Jahr, zu Neujahr der Hinweis */
    w->datum.jahr = (uint16_t)(w->daten->telegraf_ab - 1);
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF);
    auf_feld(x, y);
    pruefe(s.plan.ergebnis == EB_NOCH_NICHT, "Telegraf: vor dem Startjahr geht es nicht");
    bild();
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    s.anzahl_hinweise = 0;
    w->datum.jahr = w->daten->telegraf_ab;
    w->datum.monat = 1;
    w->datum.tag = 1;
    w->datum.viertel = 0;
    eb_hinweis_tick(&s);
    pruefe(s.anzahl_hinweise >= 1, "Telegraf: Hinweis im ersten Jahr");
    bild();
    ins_bild(EB_BAUKNOPF_BREITE + 20, EB_LEISTE_HOEHE + 8);
    pruefe(s.werkzeug == EB_WERKZEUG_TELEGRAF && s.anzahl_hinweise == 0,
           "Telegraf: Klick auf den Hinweis nimmt das Werkzeug");
}

/* Fremdes Gleis überqueren und die eigene Hälfte wieder abreißen */
static void test_kreuzungswerkzeug(void)
{
    eb_welt *w = &welt_b;
    eb_befehl b = {0, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0, 0, 0, 0, {0}};
    const uint16_t kreuz = eb_karte_feld(100, 90);
    int32_t kasse;
    uint8_t i;

    eb_welt_anlegen(w, (uint32_t)sizeof(*w), 1838, &eb_standarddaten);
    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 0;
    for (i = 0; i < 2; i++) {
        b.firma = i;
        eb_welt_befehl(w, &b);
    }
    b.art = EB_BEFEHL_GLEIS;
    b.x = 95;
    b.y = 90;
    b.richtung = 2;
    b.laenge = 10;
    eb_welt_befehl(w, &b);
    eb_spiel_start(&s, w, 0, 640, 360);
    eb_ansicht_zentrieren(&s.ansicht, 100, 90);
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS);
    kasse = w->firmen[0].kasse;
    ziehen(100, 87, 100, 93);
    pruefe(eb_karte_besitzer(&w->karte, kreuz) == EB_KREUZUNG && w->firmen[0].gleise == 6
               && w->firmen[0].kasse < kasse,
           "Kreuzung: Ziehen baut quer über fremdes Gleis");
    bild();
    ziehen(97, 87, 97, 90);
    pruefe(s.plan.ergebnis != EB_OK && w->firmen[0].gleise == 6,
           "Kreuzung: Ziehen auf fremdes Gleis baut nichts");
    auf_feld(98, 90);
    eb_spiel_klick(&s, 1);
    auf_feld(103, 90);
    pruefe(s.plan.ergebnis == EB_FREMDER_BESITZ, "Kreuzung: nicht darauf entlang");
    bild();
    eb_spiel_klick(&s, 0);

    eb_spiel_werkzeug(&s, EB_WERKZEUG_ABRISS);
    klicken(98, 90);
    pruefe(w->firmen[1].gleise == 10, "Kreuzung: Abriss lässt fremdes Gleis liegen");
    klicken(100, 90);
    pruefe(w->firmen[0].gleise == 4 && w->firmen[1].gleise == 10
               && eb_karte_besitzer(&w->karte, kreuz) == 2 && w->anzahl_kreuzungen == 0,
           "Kreuzung: Ein Klick nimmt nur das eigene Gleis, und zwar ganz");
    bild();
}

/* Fährt eine zweite Firma in der Vorführung mit? */
static void test_zweite_firma(void)
{
    eb_welt *w = &welt_a;
    int zuege = 0, faehrt = 0;
    int i;

    pruefe(eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838) != NULL && eb_vorfuehrung_konkurrenz(w)
               && w->anzahl_kreuzungen > 0,
           "Vorführung: Eine zweite Firma kreuzt das Netz");
    for (i = 0; i < 2000; i++) {
        eb_welt_tick(w);
        faehrt += w->zuege[14].zustand == EB_ZUG_FAEHRT;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege += w->zuege[i].besitzer == 2;
    }
    pruefe(zuege == 1 && w->zuege[14].besitzer == 2 && faehrt > 800
               && w->firmen[1].dieses_jahr[EB_POSTEN_ERLOES] + w->firmen[1].letztes_jahr[EB_POSTEN_ERLOES] > 0,
           "Vorführung: Ihr Zug fährt und verdient");
}

static void test_overlays(int16_t breite, int16_t hoehe)
{
    eb_welt *w = &welt_a;
    const int16_t knopf_y = EB_LEISTE_HOEHE + EB_BAUKNOPF_OVERLAY * EB_BAUKNOPF_HOEHE + 5;
    const int16_t feld_y = (int16_t)(hoehe - EB_LEISTE_HOEHE - 48);
    uint32_t stand;
    eb_kreis k;
    int kreise = 0;
    int gut = 1;
    uint8_t i, n;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    s.auslastung = NULL;
    eb_spiel_start(&s, w, 0, breite, hoehe);
    tage(100);
    stand = eb_welt_pruefsumme(w);
    pruefe(EB_LEISTE_HOEHE + EB_BAUKNOEPFE * EB_BAUKNOPF_HOEHE <= hoehe - EB_LEISTE_HOEHE,
           "Overlay: Bauleiste passt ins Bild");
    ins_bild(5, knopf_y);
    pruefe(s.overlay == EB_OVERLAY_ANGEBOT, "Overlay: Knopf zeigt das Angebot");
    for (n = 0; n < w->daten->anzahl_waren; n++) {
        pruefe(s.overlay_ware == n, "Overlay: Taste W wechselt die Ware");
        for (i = 0; i < w->anzahl_staedte; i++) {
            eb_overlay_stadt(&s, i, &k);
            gut = gut && (k.radius > 0) == (w->staedte[i].angebot[n] > 0) && k.radius <= 23;
            kreise += k.radius > 0;
        }
        bild();
        eb_spiel_taste(&s, EB_TASTE_WARE);
    }
    pruefe(gut && kreise > 20 && s.overlay_ware == 0, "Overlay: Kreise genau dort, wo Ware wartet");
    pruefe(eb_welt_pruefsumme(w) == stand, "Overlay: ändert die Welt nicht");
    ins_bild(28, (int16_t)(feld_y + 20));
    pruefe(s.overlay_ware == w->daten->anzahl_waren - 1, "Overlay: Pfeil zurück");
    ins_bild(42, (int16_t)(feld_y + 20));
    pruefe(s.overlay_ware == 0, "Overlay: Pfeil vor");
    ins_bild(100, (int16_t)(feld_y + 5));
    pruefe(s.overlay == EB_OVERLAY_NACHFRAGE, "Overlay: Reiter Nachfrage");
    bild();
    /* Teuer ist grün, billig rot */
    w->bekannt[0][0].preis[0] = (uint16_t)(w->daten->waren[0].preis * 2);
    eb_overlay_stadt(&s, 0, &k);
    gut = k.farbe == eb_overlay_gleisfarbe(0);
    w->bekannt[0][0].preis[0] = (uint16_t)(w->daten->waren[0].preis / 4);
    eb_overlay_stadt(&s, 0, &k);
    pruefe(gut && k.farbe == eb_overlay_gleisfarbe(100), "Overlay: Farbe folgt dem Preis");
    /* Angezeigt wird, was die Firma weiß, nicht was gilt */
    w->bekannt[0][0].tag = eb_welt_heute(w);
    w->staedte[0].preis[0] = (uint16_t)(w->daten->waren[0].preis * 2);
    eb_overlay_stadt(&s, 0, &k);
    gut = k.farbe == eb_overlay_gleisfarbe(100) && k.zahlfarbe == EB_FARBE_SCHWARZ;
    w->bekannt[0][0].tag = (uint16_t)(eb_welt_heute(w) - EB_ALTE_PREISE);
    eb_overlay_stadt(&s, 0, &k);
    pruefe(gut && k.zahlfarbe == EB_FARBE_GRAU && eb_fenster_preis_alt(&s, 0),
           "Overlay: zeigt den bekannten Preis, alte Preise blasser");
    ins_bild(170, (int16_t)(feld_y + 5));
    pruefe(s.overlay == EB_OVERLAY_NACHFRAGE, "Overlay: ohne Messung keine Auslastung");
    eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    pruefe(s.overlay == EB_OVERLAY_TELEGRAF, "Overlay: dann folgt auf die Nachfrage der Telegraf");
    w->am_draht[0][1] = 1;
    eb_overlay_stadt(&s, 1, &k);
    gut = k.farbe == eb_overlay_gleisfarbe(0) && k.zahl[0] == 0;
    w->am_draht[0][1] = 0;
    w->bekannt[0][1].tag = (uint16_t)(eb_welt_heute(w) - EB_ALTE_PREISE);
    eb_overlay_stadt(&s, 1, &k);
    gut = gut && k.farbe == eb_overlay_gleisfarbe(100) && k.zahl[0] == '3';
    w->bekannt[0][1].tag = (uint16_t)(eb_welt_heute(w) - EB_ALTE_PREISE + 1);
    eb_overlay_stadt(&s, 1, &k);
    pruefe(gut && k.farbe == eb_overlay_gleisfarbe(50) && k.zahl[0] == '2',
           "Overlay: Telegraf zeigt Anschluss und Alter der Preise");
    bild();
    eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    pruefe(s.overlay == EB_OVERLAY_KEINES, "Overlay: danach ist Schluss");

    s.auslastung = &messung;
    eb_auslastung_start(&messung);
    for (i = 0; i < 3; i++) {
        eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    }
    pruefe(s.overlay == EB_OVERLAY_AUSLASTUNG, "Overlay: mit Messung gibt es vier");
    ins_bild(235, (int16_t)(feld_y + 5));
    pruefe(s.overlay == EB_OVERLAY_TELEGRAF, "Overlay: Reiter Telegraf");
    ins_bild(170, (int16_t)(feld_y + 5));
    bild();
    /* Unter dem Feld wird nicht gebaut */
    eb_spiel_taste(&s, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS);
    ins_bild(100, (int16_t)(feld_y + 36));
    pruefe(!s.baut && !s.ziel_gueltig, "Overlay: Klick ins Feld baut nichts");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.overlay == EB_OVERLAY_AUSLASTUNG && s.werkzeug == 0, "Overlay: Esc erst das Werkzeug");
    eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
    pruefe(s.overlay == EB_OVERLAY_KEINES && s.fenster == EB_FENSTER_KEINES,
           "Overlay: dann das Overlay, noch nicht das Menü");
    eb_spiel_taste(&s, EB_TASTE_OVERLAY);
    ins_bild(281, (int16_t)(feld_y + 5));
    pruefe(s.overlay == EB_OVERLAY_KEINES, "Overlay: Kreuz schließt");
    s.auslastung = NULL;
}

/* Ein einzelner Zug befährt jeden Monat eine andere Strecke, zusammen mehr
   Gleisstücke, als die Messung Plätze hat. Lange unbenutzte müssen weichen. */
static void test_auslastung_voll(eb_welt *w)
{
    eb_zug *zug = &w->zuege[0];
    int gut = 1;
    int monat, tag, x;

    memset(w->zuege, 0, sizeof(w->zuege));
    memset(w->karte.besitz, 0, sizeof(w->karte.besitz));
    zug->besitzer = 1;
    zug->zustand = EB_ZUG_FAEHRT;
    zug->richtung = 2;
    w->datum.viertel = 0;
    eb_auslastung_start(&messung);
    for (monat = 0; monat < 60; monat++) {
        const uint8_t y = (uint8_t)(10 + monat * 2);

        for (x = 1; x < 250; x++) {
            eb_karte_belegen(&w->karte, eb_karte_feld((uint8_t)x, y), 2);
        }
        zug->feld = eb_karte_feld(0, y);
        zug->bis = eb_karte_feld(250, y);
        for (tag = 1; tag <= 30; tag++) {
            w->datum.tag = (uint8_t)tag;
            eb_auslastung_tick(&messung, w);
        }
        for (x = 0; x < 250; x++) {
            const int jetzt = eb_auslastung_stueck(&messung, eb_karte_feld((uint8_t)x, y), 2);

            /* Von der anderen Seite gesehen ist es dasselbe Stück */
            gut = gut && jetzt == (monat == 0 ? 100 : 25)
                  && jetzt == eb_auslastung_stueck(&messung, eb_karte_feld((uint8_t)(x + 1), y), 6);
            if (monat > 0) {
                gut = gut && eb_auslastung_stueck(&messung, eb_karte_feld((uint8_t)x, (uint8_t)(y - 2)), 2)
                                 == (monat == 1 ? 75 : 18);
            }
        }
        gut = gut && messung.laenge[0] == 250 && messung.anzahl <= EB_STUECKE;
    }
    pruefe(gut, "Auslastung: alte Strecken machen neuen Platz");
    pruefe(eb_auslastung_stueck(&messung, eb_karte_feld(5, 10), 2) == 0,
           "Auslastung: die erste Strecke ist vergessen");
}

/* Die Messung gegen eine einfache Zählung im Kern: Ein Gleisstück ist belegt,
   solange ein Zug zwischen den beiden Halteplätzen unterwegs ist */
static void test_auslastung(void)
{
    eb_welt *w = &welt_a;
    int gut = 1;
    int rot = 0;
    int k;
    uint16_t f;
    uint32_t stand;
    uint8_t r;

    eb_vorfuehrung(w, (uint32_t)sizeof(*w), 1838);
    eb_vorfuehrung(&welt_b, (uint32_t)sizeof(welt_b), 1838);
    s.auslastung = &messung;
    eb_spiel_start(&s, w, 0, 640, 360);
    for (k = 0; k < 40; k++) {
        eb_spiel_tempo(&s, 3);
        eb_spiel_zeit(&s, 250);
        eb_spiel_tempo(&s, 0);
    }
    for (stand = 0; stand < w->tick; stand++) {
        eb_welt_tick(&welt_b);
    }
    pruefe(eb_welt_pruefsumme(w) == eb_welt_pruefsumme(&welt_b), "Auslastung: ändert die Welt nicht");
    for (f = 0; f < EB_KARTE_FELDER; f++) {
        for (r = 0; r < 4; r++) {
            const uint8_t p = eb_auslastung_stueck(&messung, f, r);

            gut = gut && p <= 100 && (p == 0 || ((w->karte.gleise[f] >> r) & 1) != 0);
            rot += p > 0;
        }
    }
    pruefe(gut && rot > 100, "Auslastung: nur auf Gleisen, höchstens 100 Prozent");

    /* Ein Zug, der einen Monat lang unterwegs ist: ganzer Abschnitt 100 Prozent */
    eb_auslastung_start(&messung);
    for (k = 0; w->zuege[k].zustand != EB_ZUG_FAEHRT || w->zuege[k].belegt; k++) {
        if (k == 13) {
            eb_welt_tick(w);
            k = -1;
        }
    }
    {
        const eb_zug *zug = &w->zuege[k];
        const uint16_t start = zug->feld;
        const uint8_t ab = zug->richtung;
        uint16_t laenge;

        w->datum.tag = 1;
        w->datum.viertel = 0;
        for (r = 0; r < 30; r++) {
            eb_auslastung_tick(&messung, w); /* die Welt steht, der Zug fährt */
            w->datum.tag++;
        }
        laenge = messung.laenge[k];
        pruefe(messung.monate == 1 && eb_auslastung_stueck(&messung, start, ab) == 100
                   && eb_auslastung_feld(&messung, &w->karte, zug->bis) == 100 && laenge > 1,
               "Auslastung: vom Start bis zum Ziel des Abschnitts gesperrt");
        /* Danach fällt der Wert Monat für Monat */
        w->zuege[k].zustand = EB_ZUG_HAELT;
        w->datum.tag = 1;
        for (r = 0; r < 30; r++) {
            eb_auslastung_tick(&messung, w);
            w->datum.tag++;
        }
        pruefe(eb_auslastung_stueck(&messung, start, ab) == 75, "Auslastung: klingt langsam ab");
    }
    s.auslastung = NULL;
    test_auslastung_voll(w);
}

static void test_wild_zuege(void)
{
    uint32_t z = 777;
    int gut = 1;
    int i, k;

    test_zuege_ablehnung();
    for (i = 0; i < 40000; i++) {
        z = z * 1103515245U + 12345U;
        if (s.fenster < EB_FENSTER_ZUEGE) {
            eb_fenster_oeffnen(&s, EB_FENSTER_ZUEGE, EB_KEINE_STADT, 0);
        }
        if (i % 7 == 0) {
            bahnhof_klicken((uint8_t)((z >> 16) % 8));
        } else {
            im_fenster((int)((z >> 8) % 285), (int)((z >> 18) % 167));
        }
        if (i % 40 == 0) {
            welt_a.firmen[0].kasse = 500000;
            eb_spiel_tempo(&s, 3);
            eb_spiel_zeit(&s, 200);
        }
        if (i % 200 == 0) {
            eb_bild_zeichnen(&s, 1);
        }
        k = 0;
        while (k < EB_MAX_WAREN && s.entwurf[k] <= EB_MAX_WAGEN) {
            k++;
        }
        gut = gut && k == EB_MAX_WAREN && s.anzahl_halte <= EB_MAX_HALTE
              && s.fenster_zug < EB_MAX_ZUEGE;
    }
    pruefe(gut, "Wildes Klicken in den Zugfenstern: alles bleibt in den Grenzen");
}

/* Zufällige Bedienung darf nie abstürzen, und Geld ändert sich nur wie angezeigt */
static void test_wild(void)
{
    uint32_t z = 12345;
    int stimmt = 1;
    int i;

    for (i = 0; i < 30000; i++) {
        const int32_t kasse = welt_b.firmen[0].kasse;
        const int32_t kosten = s.plan.kosten;

        z = z * 1103515245U + 12345U;
        switch ((z >> 16) % 8) {
        case 0:
            eb_spiel_taste(&s, (uint8_t)(EB_TASTE_WERKZEUG + (z >> 20) % EB_WERKZEUGE));
            break;
        case 1:
            eb_spiel_klick(&s, 1);
            break;
        case 2:
            eb_spiel_klick(&s, 0);
            stimmt = stimmt
                     && (welt_b.firmen[0].kasse == kasse || welt_b.firmen[0].kasse == kasse - kosten);
            break;
        case 3:
            eb_spiel_taste(&s, (uint8_t)(1 + (z >> 20) % 16));
            break;
        case 4:
            if (i % 5 == 0) {
                eb_spiel_rechtsklick(&s, (uint8_t)((z >> 20) & 1));
            }
            break;
        default:
            eb_spiel_maus(&s, (int16_t)((z >> 8) % 640), (int16_t)((z >> 18) % 360));
            break;
        }
        if (i % 60 == 0) {
            welt_b.firmen[0].kasse = 100000;
            eb_bild_zeichnen(&s, 1);
        }
    }
    pruefe(stimmt, "Wildes Klicken: abgebucht wird nur der angezeigte Preis");
}

static void test_vorfuehrung(void)
{
    int gut = 1;
    int zuege = 0;
    uint32_t karte;
    int i;

    for (karte = 1; karte <= 20; karte++) {
        gut = gut && eb_vorfuehrung(&welt_b, (uint32_t)sizeof(welt_b), karte) != NULL;
    }
    pruefe(gut, "Vorführung: Netz entsteht auf 20 Karten");
    for (i = 0; i < 4000; i++) {
        eb_welt_tick(&welt_b);
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege += welt_b.zuege[i].besitzer != 0 && welt_b.zuege[i].zustand != EB_ZUG_OHNE_WEG;
    }
    pruefe(zuege == 14, "Vorführung: 14 Züge finden ihren Weg");
}

/* Neues Spiel: Auf der Karte von Rhein und Ruhr liegt Düsseldorf in der Mitte */
static void test_startausschnitt(void)
{
    static eb_welt welt;
    static eb_spiel s;
    const eb_ort *ort = &welt.staedte[6].ort;
    int16_t x, y;

    pruefe(eb_spielstand_neue_welt(&welt, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER)
               && eb_spiel_start(&s, &welt, 0, 640, 360),
           "Neues Spiel auf der Karte von Rhein und Ruhr");
    x = (int16_t)((ort->x << s.ansicht.stufe) - s.ansicht.karte_x);
    y = (int16_t)((ort->y << s.ansicht.stufe) - s.ansicht.karte_y);
    pruefe(eb_texte_staedte[6] == TXT_STADTNAME_DUESSELDORF && x > 280 && x < 360 && y > 130
               && y < 230,
           "Es beginnt bei der ersten Aufgabe, in Düsseldorf");
}

int test_spiel(void)
{
    fehler = 0;
    if (eb_vorfuehrung(&welt_a, (uint32_t)sizeof(welt_a), 1838) == NULL
        || eb_vorfuehrung(&welt_b, (uint32_t)sizeof(welt_b), 1838) == NULL) {
        printf("FEHLER: Vorführung lässt sich nicht aufbauen\n");
        return 1;
    }
    pruefe(eb_standarddaten.karte->anzahl_staedte == EB_MAX_STAEDTE
               && eb_texte_staedte[0] == TXT_STADTNAME_ESSEN
               && eb_texte_staedte[EB_MAX_STAEDTE - 1] == TXT_STADTNAME_OLPE
               && TXT_MONAT_12 - TXT_MONAT_01 == 11,
           "Texte: Namen für alle Städte und Monate, in Reihenfolge");
    test_startausschnitt();
    test_zeit();
    test_bewegung();
    test_zoom();
    test_knoepfe(640, 360);
    test_knoepfe(320, 200);
    test_fenster(640, 360);
    test_fenster(320, 200);
    test_bauen();
    test_fenster_abriss();
    test_anschluss();
    test_wild();
    test_vorfuehrung();
    test_zuege(640, 360);
    test_zuege(320, 200);
    test_wild_zuege();
    test_speichern(640, 360);
    test_speichern(320, 200);
    test_diskette();
    test_speichern_fehler();
    test_klang();
    test_wild_menue();
    test_zeitung(640, 360);
    test_zeitung(320, 200);
    test_bankfenster(640, 360);
    test_bankfenster(320, 200);
    test_boersenfenster(640, 360);
    test_boersenfenster(320, 200);
    test_uebernommen();
    test_rangliste();
    test_aufgaben();
    test_pleite();
    test_hinweise();
    test_gegner();
    test_telegrafwerkzeug();
    test_kreuzungswerkzeug();
    test_zweite_firma();
    test_overlays(640, 360);
    test_overlays(320, 200);
    test_auslastung();
    return fehler;
}
