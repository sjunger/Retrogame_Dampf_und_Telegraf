/* Tests für den Computergegner, seine Pleite und die Übernahme seiner Strecken */
#include <stdio.h>
#include <string.h>

#include "eb_geld.h"
#include "eb_gegner.h"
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

/* Die Werte des Spiels, aber auf Zufallskarten: Regeln sollen überall stimmen */
static const eb_spieldaten *ohne_karte(void)
{
    static eb_spieldaten daten;

    daten = eb_standarddaten;
    daten.karte = NULL;
    return &daten;
}

/* Firma 0 gehört dem Spieler, Firma 1 lenkt der Computer */
static eb_welt *neue_welt(eb_welt *speicher, uint32_t karte, const eb_spieldaten *daten)
{
    eb_welt *w = eb_welt_anlegen(speicher, sizeof(*speicher), karte, daten);
    eb_befehl b = {0};

    b.art = EB_BEFEHL_GRUENDEN;
    eb_welt_befehl(w, &b);
    b.firma = 1;
    b.wert = 1;
    eb_welt_befehl(w, &b);
    return w;
}

static int zuege(const eb_welt *w, uint8_t firma)
{
    int anzahl = 0;
    int i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        anzahl += w->zuege[i].besitzer == firma + 1;
    }
    return anzahl;
}

static int bahnhoefe(const eb_welt *w, uint8_t firma)
{
    int anzahl = 0;
    int i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        anzahl += w->bahnhoefe[i].besitzer == firma + 1;
    }
    return anzahl;
}

static int belegte_felder(const eb_welt *w)
{
    int anzahl = 0;
    uint32_t i;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        anzahl += eb_karte_belegt(&w->karte, (uint16_t)i);
    }
    return anzahl;
}

/* Bis der Computer nach einem Weg sucht */
static int bis_zur_suche(eb_welt *w)
{
    uint32_t i;

    for (i = 0; i < 20 * JAHR && !eb_gegner_sucht(w); i++) {
        eb_welt_tick(w);
    }
    return eb_gegner_sucht(w);
}

static void test_spielt(void)
{
    static const uint32_t karten[5] = {1838, 1, 2, 3, 0}; /* 0 = Rhein und Ruhr */
    int gut = 1, ordnung = 1, grenze = 1, erneuert = 1, verdient = 1, kein_weg = 1;
    int k, jahr, i;

    for (k = 0; k < 5; k++) {
        eb_welt *w = neue_welt(&speicher_a, karten[k], karten[k] == 0 ? &eb_standarddaten : ohne_karte());

        for (jahr = 0; jahr < 40; jahr++) {
            for (i = 0; i < (int)JAHR; i++) {
                eb_welt_tick(w);
            }
            ordnung = ordnung && (jahr % 4 != 3 || widerspruchsfrei(w));
            ordnung = ordnung && belegung_stimmt(w);
            grenze = grenze && zuege(w, 1) <= 12 && zuege(w, 0) == 0;
            if (jahr == 4) {
                gut = gut && zuege(w, 1) >= 3 && bahnhoefe(w, 1) >= 3;
            }
        }
        verdient = verdient && w->firmen[1].aktiv && w->firmen[1].kasse > 1000000
                   && w->firmen[1].anzahl_anleihen == 0;
        for (i = 0; i < EB_MAX_ZUEGE; i++) {
            const eb_zug *z = &w->zuege[i];

            erneuert = erneuert
                       && (z->besitzer == 0
                           || w->datum.jahr - z->kaufjahr
                                  <= w->daten->lokarten[z->lokart].lebensdauer + 1);
            kein_weg = kein_weg && (z->besitzer == 0 || z->zustand != EB_ZUG_OHNE_WEG);
        }
        gut = gut && w->firmen[0].kasse == (int32_t)w->daten->startkapital;
    }
    pruefe(gut, "Gegner: hat auf fünf Karten nach fünf Jahren Strecken und Züge");
    pruefe(ordnung, "Gegner: Karte und Züge sind 40 Jahre lang widerspruchsfrei");
    pruefe(grenze, "Gegner: nie mehr als 12 Züge");
    pruefe(erneuert, "Gegner: ersetzt Loks am Ende ihrer Lebensdauer");
    pruefe(kein_weg, "Gegner: alle Züge finden ihren Weg");
    pruefe(verdient, "Gegner: wird reich und zahlt seine Anleihen zurück");
}

/* Alle drei auf einer Karte, mit verschiedenen Charakteren */
static void test_drei(void)
{
    static const uint32_t karten[3] = {1838, 2, 0}; /* 0 = Rhein und Ruhr */
    int ordnung = 1, grenze = 1, da = 1, kein_weg = 1, erst = 1;
    uint32_t fracht[4] = {0}, wagen[4] = {0};
    int k, jahr, i, f, j;

    for (k = 0; k < 3; k++) {
        eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), karten[k],
                                     karten[k] == 0 ? &eb_standarddaten : ohne_karte());
        eb_befehl b = {0};

        b.art = EB_BEFEHL_GRUENDEN;
        for (b.firma = 0; b.firma < EB_MAX_FIRMEN; b.firma++) {
            b.wert = b.firma;
            erst = erst && eb_welt_befehl(w, &b) == EB_OK;
        }
        for (jahr = 0; jahr < 40; jahr++) {
            for (i = 0; i < (int)JAHR; i++) {
                eb_welt_tick(w);
            }
            ordnung = ordnung && belegung_stimmt(w) && (jahr % 8 != 7 || widerspruchsfrei(w));
            for (f = 1; f < EB_MAX_FIRMEN; f++) {
                /* Mit einer übernommenen Firma kommen ihre Züge dazu */
                grenze = grenze && (zuege(w, (uint8_t)f) <= 12 || w->firmen[1].uebernommen
                                    || w->firmen[2].uebernommen || w->firmen[3].uebernommen);
                da = da && (jahr != 9 || zuege(w, (uint8_t)f) >= 2);
            }
            for (i = 0; i < EB_MAX_ZUEGE && jahr % 10 == 9; i++) {
                const eb_zug *z = &w->zuege[i];

                kein_weg = kein_weg && (z->besitzer == 0 || z->zustand != EB_ZUG_OHNE_WEG);
                for (j = 0; z->besitzer != 0 && j < z->anzahl_wagen; j++) {
                    wagen[z->besitzer - 1]++;
                    fracht[z->besitzer - 1] += w->daten->waren[z->wagen[j]].erzeugt == 0;
                }
            }
        }
        pruefe(umladen(w, &speicher_b), "Drei Gegner: Spielstand");
    }
    pruefe(erst && da, "Drei Gegner: Nach zehn Jahren fahren bei allen Züge");
    pruefe(ordnung && kein_weg, "Drei Gegner: Karte und Züge sind 40 Jahre lang widerspruchsfrei");
    pruefe(grenze, "Drei Gegner: keiner hat mehr als 12 Züge");
    pruefe(fracht[2] * wagen[1] > fracht[1] * wagen[2],
           "Drei Gegner: Der zweite fährt mehr Fracht als der erste");
    printf("   (Fracht: %lu, %lu und %lu Prozent der Wagen)\n",
           (unsigned long)(fracht[1] * 100 / (wagen[1] + 1)),
           (unsigned long)(fracht[2] * 100 / (wagen[2] + 1)),
           (unsigned long)(fracht[3] * 100 / (wagen[3] + 1)));
}

/* Auf jeder Stufe gelten dieselben Regeln, nur Tempo, Züge und Aktien nicht */
static void test_stufen(void)
{
    uint32_t wert[EB_STUFEN] = {0};
    uint8_t meine[EB_STUFEN] = {0}; /* so viele Aktien des Spielers hatte einer */
    uint8_t andere[EB_STUFEN] = {0};
    int ruhig = 1, grenze = 1, laden = 1, gruenden = 1, geld = 1;
    int k, jahr, i, f, n;

    for (k = 0; k < EB_STUFEN; k++) {
        eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_standarddaten);
        const eb_stufe *stufe = &w->daten->stufen[k];
        eb_befehl b = {0};

        b.art = EB_BEFEHL_GRUENDEN;
        gruenden = gruenden && eb_welt_befehl(w, &b) == EB_OK;
        for (b.firma = 1; b.firma < EB_MAX_FIRMEN; b.firma++) {
            b.wert = b.firma;
            b.nummer = EB_STUFEN;
            gruenden = gruenden && eb_welt_befehl(w, &b) == EB_FALSCHER_WERT;
            b.nummer = (uint8_t)k;
            gruenden = gruenden && eb_welt_befehl(w, &b) == EB_OK;
            geld = geld && w->firmen[b.firma].kasse == w->firmen[0].kasse;
        }
        gruenden = gruenden && eb_zug_hoechstens(w, 0) == EB_MAX_ZUEGE - 3 * stufe->zuege;
        while (w->tick < (uint32_t)stufe->beginn * EB_TICKS_PRO_TAG) {
            eb_welt_tick(w);
            for (f = 1; f < EB_MAX_FIRMEN && w->tick % 40 == 0; f++) {
                ruhig = ruhig && zuege(w, (uint8_t)f) == 0 && bahnhoefe(w, (uint8_t)f) == 0;
            }
        }
        for (jahr = w->datum.jahr; jahr < 1880; jahr = w->datum.jahr) {
            for (i = 0; i < (int)JAHR; i++) {
                eb_welt_tick(w);
            }
            for (f = 1; f < EB_MAX_FIRMEN; f++) {
                grenze = grenze && (zuege(w, (uint8_t)f) <= (int)stufe->zuege
                                    || w->firmen[1].uebernommen || w->firmen[2].uebernommen
                                    || w->firmen[3].uebernommen);
                for (n = 0; n < EB_MAX_FIRMEN; n++) {
                    const uint8_t hat = w->firmen[n].aktien[f];

                    if (n == 0 && hat > meine[k]) {
                        meine[k] = hat;
                    } else if (n != 0 && n != f && hat > andere[k]) {
                        andere[k] = hat;
                    }
                }
            }
            for (f = 1; f < EB_MAX_FIRMEN && w->datum.jahr == 1850; f++) {
                wert[k] += (uint32_t)w->firmen[f].wert_neujahr;
            }
        }
        laden = laden && umladen(w, &speicher_b) && speicher_b.stufe[3] == k;
    }
    pruefe(gruenden && geld, "Stufen: gleiches Startkapital, eine unbekannte Stufe gibt es nicht");
    pruefe(ruhig, "Stufen: Vor dem Beginn baut kein Gegner");
    pruefe(grenze, "Stufen: keiner hat mehr Züge als erlaubt");
    pruefe(laden, "Stufen: stehen im Spielstand");
    pruefe(wert[EB_STUFE_LEICHT] < wert[EB_STUFE_MITTEL]
               && wert[EB_STUFE_LEICHT] < wert[EB_STUFE_SCHWER],
           "Stufen: Nach zwölf Jahren sind leichte Gegner am wenigsten wert");
    pruefe(meine[EB_STUFE_LEICHT] == 0 && andere[EB_STUFE_LEICHT] == 0
               && meine[EB_STUFE_MITTEL] == 0 && meine[EB_STUFE_SCHWER] > 0,
           "Stufen: Nur auf Schwer kaufen Gegner Aktien des Spielers");
    printf("   (Gegner zusammen 1850: leicht %lu, mittel %lu, schwer %lu Taler)\n",
           (unsigned long)wert[EB_STUFE_LEICHT], (unsigned long)wert[EB_STUFE_MITTEL],
           (unsigned long)wert[EB_STUFE_SCHWER]);
}

/* Seine Pläne müssen gleich bleiben, wenn sich nur die echten Preise ändern */
static void test_kenntnisstand(void)
{
    eb_welt *a = neue_welt(&speicher_a, 1838, &eb_pruefdaten);
    eb_welt *b = neue_welt(&speicher_b, 1838, &eb_pruefdaten);
    int gleich = 1;
    uint32_t i;
    int s, k;

    /* Bis zum ersten Bahnhof kommt keine Nachricht: Bekannt ist der Gründungstag */
    for (i = 0; i < 5 * JAHR && bahnhoefe(a, 1) == 0; i++) {
        eb_welt_tick(a);
        eb_welt_tick(b);
        for (s = 0; s < b->anzahl_staedte; s++) {
            for (k = 0; k < EB_MAX_WAREN; k++) {
                b->staedte[s].preis[k] = (uint16_t)(1 + (s * 977 + k * 131) % 3000);
            }
        }
        gleich = gleich && a->planung.schritt == b->planung.schritt
                 && a->planung.bester == b->planung.bester
                 && a->planung.von == b->planung.von && a->planung.nach == b->planung.nach;
    }
    pruefe(bahnhoefe(a, 1) > 0 && gleich && bahnhoefe(b, 1) == bahnhoefe(a, 1)
               && a->firmen[1].gleise == b->firmen[1].gleise,
           "Gegner: Echte Preise, die er nicht kennt, ändern seine Pläne nicht");

    b = neue_welt(&speicher_b, 1838, &eb_pruefdaten);
    for (s = 0; s < b->anzahl_staedte; s++) {
        for (k = 0; k < EB_MAX_WAREN; k++) {
            b->bekannt[1][s].preis[k] = (uint16_t)(1 + (s * 977 + k * 131) % 3000);
        }
    }
    a = neue_welt(&speicher_a, 1838, &eb_pruefdaten);
    gleich = 1;
    for (i = 0; i < 2 * JAHR; i++) {
        eb_welt_tick(a);
        eb_welt_tick(b);
        gleich = gleich && a->planung.bester == b->planung.bester;
    }
    pruefe(!gleich, "Gegner: Die Preise, die er kennt, ändern sie");
}

static void test_speichern(void)
{
    eb_welt *a = neue_welt(&speicher_a, 5, ohne_karte());
    eb_welt *b = &speicher_b;
    int gut = 1;
    int i, schritte = 0;
    uint8_t alt = 255;
    int oft[16] = {0};

    /* In jedem Schritt der Planung ein paar Mal laden */
    for (i = 0; i < (int)(3 * JAHR); i++) {
        eb_welt_tick(a);
        if (a->planung.schritt != alt && oft[a->planung.schritt]++ < 4) {
            gut = gut && umladen(a, b);
            schritte |= 1 << a->planung.schritt;
        }
        alt = a->planung.schritt;
    }
    pruefe(gut && (schritte | 1 << 12) == 0x1FFF - (1 << 2),
           "Gegner: Spielstand in jedem Schritt der Planung");

    gut = bis_zur_suche(a);
    for (i = 0; i < 40 && eb_gegner_sucht(a); i++) {
        eb_welt_tick(a);
    }
    gut = gut && umladen(a, b);
    for (i = 0; i < (int)(10 * JAHR); i++) {
        eb_welt_tick(a);
        eb_welt_tick(b);
        gut = gut && (i % 500 != 0 || eb_welt_pruefsumme(a) == eb_welt_pruefsumme(b));
    }
    pruefe(gut && eb_welt_pruefsumme(a) == eb_welt_pruefsumme(b),
           "Gegner: Nach dem Laden sucht und baut er genauso weiter");

    /* Unsinn im Spielstand fällt auf, auch wenn die Prüfsumme stimmt */
    a = neue_welt(&speicher_a, 1838, &eb_standarddaten);
    gut = bis_zur_suche(a);
    a->suche.feld[0] = 3;
    gut = gut && !umladen(a, b);
    a->suche.feld[0] = 255;
    gut = gut && umladen(a, b);
    a->suche.anzahl = EB_SUCHE_OFFEN + 1;
    gut = gut && !umladen(a, b);
    a->suche.anzahl = 1;
    a->planung.nach = 200;
    gut = gut && !umladen(a, b);
    pruefe(gut, "Gegner: Ein Spielstand mit unmöglicher Planung wird abgelehnt");
}

static uint8_t uebernehmen(eb_welt *w, uint8_t kaeufer, uint8_t firma, int32_t *kosten)
{
    eb_befehl b = {0};
    uint8_t vorschau;

    b.tick = w->tick;
    b.firma = kaeufer;
    b.nummer = firma;
    b.art = EB_BEFEHL_UEBERNEHMEN;
    vorschau = eb_welt_vorschau(w, &b, kosten);
    return eb_welt_befehl(w, &b) == vorschau ? vorschau : 255;
}

/* Auf dieser Karte liegt Hagedorns erste Strecke so, dass sich dort nichts
   weiter lohnt. Er muss woanders neu anfangen, und alle Züge finden ihren Weg.
   Mit den festen Testdaten, sonst hinge die Karte am Balancing. */
static void test_zweites_netz(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 75, &eb_pruefdaten);
    eb_befehl b = {0};
    int kein_weg = 1;
    int i, k, laeuft = 0;

    b.art = EB_BEFEHL_GRUENDEN;
    for (b.firma = 1; b.firma < EB_MAX_FIRMEN; b.firma++) {
        b.wert = b.firma;
        eb_welt_befehl(w, &b);
    }
    for (i = 0; i < 14400; i++) {
        eb_welt_tick(w);
        laeuft = laeuft || w->planung.sackgasse[1];
        for (k = 0; k < EB_MAX_ZUEGE && i % 40 == 0; k++) {
            kein_weg = kein_weg && (w->zuege[k].besitzer == 0
                                    || w->zuege[k].zustand != EB_ZUG_OHNE_WEG);
        }
    }
    pruefe(laeuft && zuege(w, 1) >= 5 && w->firmen[1].gleise > 60,
           "Gegner: beginnt ein zweites Netz, wenn sich am ersten nichts lohnt");
    pruefe(kein_weg, "Gegner: kein Zug zwischen getrennten Netzen");
}

static void test_pleite(void)
{
    eb_welt *w = neue_welt(&speicher_a, 1, ohne_karte());
    eb_befehl b = {0};
    int32_t kosten, kasse, erwartet;
    uint32_t gleise, i;
    int haltestellen, fahren = 0;

    for (i = 0; i < 8 * JAHR - 100; i++) {
        eb_welt_tick(w);
    }
    pruefe(uebernehmen(w, 0, 1, &kosten) == EB_KEINE_MEHRHEIT
               && uebernehmen(w, 0, 0, &kosten) == EB_NICHTS_ZU_TUN
               && uebernehmen(w, 0, 2, &kosten) == EB_NICHTS_ZU_TUN
               && uebernehmen(w, 0, 9, &kosten) == EB_NICHTS_ZU_TUN,
           "Übernahme: nur mit Mehrheit oder wenn es die Firma nicht mehr gibt");
    w->firmen[1].kasse = -50000000;
    for (i = 0; i < JAHR; i++) {
        eb_welt_tick(w);
    }
    pruefe(w->firmen[1].aktiv && zuege(w, 1) > 0 && w->firmen[1].minusjahre == 1,
           "Pleite: Nach dem ersten Jahr im Minus fährt der Gegner noch");
    while (w->firmen[1].aktiv && w->tick < 12 * JAHR) {
        fahren = belegte_felder(w);
        eb_welt_tick(w);
    }
    gleise = w->firmen[1].gleise;
    haltestellen = bahnhoefe(w, 1);
    pruefe(!w->firmen[1].aktiv && zuege(w, 1) == 0 && fahren > 0 && belegte_felder(w) == 0
               && gleise > 0 && haltestellen > 0 && w->firmen[1].kasse == 0
               && w->firmen[1].anzahl_anleihen == 0,
           "Pleite: Seine Züge verschwinden, die Strecken bleiben");
    pruefe(widerspruchsfrei(w) && umladen(w, &speicher_b), "Pleite: Welt bleibt gültig");
    b.tick = w->tick;
    b.firma = 1;
    b.art = EB_BEFEHL_GRUENDEN;
    pruefe(eb_welt_befehl(w, &b) == EB_SCHON_GEGRUENDET && eb_zug_hoechstens(w, 0) == 64,
           "Pleite: Die Firma entsteht nicht neu, ihre Züge bekommt der Spieler");
    for (i = 0; i < JAHR; i++) {
        eb_welt_tick(w);
    }
    pruefe(w->firmen[1].kasse == 0 && w->firmen[1].gleise == gleise,
           "Pleite: Danach geschieht mit der Firma nichts mehr");

    erwartet = (int32_t)(gleise * 4 * 25 + (uint32_t)haltestellen * 50 * 25);
    w->firmen[0].kasse = erwartet - 1;
    pruefe(uebernehmen(w, 0, 1, &kosten) == EB_ZU_WENIG_GELD && kosten == erwartet,
           "Übernahme: kostet ein Viertel der Baukosten");
    kasse = w->firmen[0].kasse = 500000;
    pruefe(uebernehmen(w, 0, 1, &kosten) == EB_OK && w->firmen[0].kasse == kasse - erwartet
               && w->firmen[0].gleise == gleise && w->firmen[1].gleise == 0
               && bahnhoefe(w, 0) == haltestellen && bahnhoefe(w, 1) == 0 && widerspruchsfrei(w)
               && umladen(w, &speicher_b),
           "Übernahme: Gleise und Bahnhöfe gehören jetzt dem Käufer");
    pruefe(uebernehmen(w, 0, 1, &kosten) == EB_NICHTS_ZU_TUN, "Übernahme: geht nur einmal");
}

/* Ebene, auf der sich zwei Firmen kreuzen. Danach gehört beides einer. */
static void test_kreuzung_wird_weiche(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    const uint16_t mitte = eb_karte_feld(40, 50);
    eb_befehl z = {0};
    int32_t kosten;
    int i, angekommen = 0;

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    for (i = 0; i < 3; i++) {
        tue(w, (uint8_t)i, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
        w->firmen[i].kasse = 5000000;
    }
    tue(w, 0, EB_BEFEHL_GLEIS, 30, 50, 2, 20);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 30, 50, 0, 0);
    tue(w, 1, EB_BEFEHL_GLEIS, 40, 40, 4, 20);
    tue(w, 1, EB_BEFEHL_BAHNHOF, 40, 60, 0, 0);
    tue(w, 2, EB_BEFEHL_GLEIS, 43, 45, 4, 10); /* kreuzt nur Firma 0 */
    tue(w, 1, EB_BEFEHL_GLEIS, 40, 57, 2, 8);
    tue(w, 2, EB_BEFEHL_GLEIS, 46, 54, 4, 6); /* kreuzt nur Firma 1 */
    pruefe(w->anzahl_kreuzungen == 3 && eb_karte_besitzer(&w->karte, mitte) == EB_KREUZUNG,
           "Übernahme: Ausgangslage mit drei Kreuzungen");
    w->firmen[1].computer = 1;
    w->firmen[1].minusjahre = EB_PLEITE_JAHRE;
    eb_uebernahme_neujahr(w);
    pruefe(uebernehmen(w, 0, 1, &kosten) == EB_OK && w->anzahl_kreuzungen == 2
               && eb_karte_besitzer(&w->karte, mitte) == 1
               && eb_kreuzung_besitzer(w, eb_karte_feld(46, 57), 0) == 3
               && eb_kreuzung_besitzer(w, eb_karte_feld(46, 57), 2) == 1 && widerspruchsfrei(w),
           "Übernahme: Die eigene Kreuzung wird eine Weiche, fremde bleiben");

    /* Ein Zug biegt dort jetzt ab */
    z.tick = w->tick;
    z.art = EB_BEFEHL_ZUG_KAUFEN;
    z.x = 30;
    z.y = 50;
    eb_welt_befehl(w, &z);
    z.art = EB_BEFEHL_ZUG_FAHRPLAN;
    z.anzahl = 2;
    z.liste[0] = eb_welt_bahnhof(w, eb_karte_feld(40, 60));
    z.liste[1] = eb_welt_bahnhof(w, eb_karte_feld(30, 50));
    eb_welt_befehl(w, &z);
    for (i = 0; i < 2000 && !angekommen; i++) {
        eb_welt_tick(w);
        angekommen = w->zuege[0].feld == eb_karte_feld(40, 60);
    }
    pruefe(angekommen, "Übernahme: Züge fahren vom alten ins neue Netz");
}

void test_gegner(void)
{
    test_spielt();
    test_drei();
    test_stufen();
    test_kenntnisstand();
    test_speichern();
    test_zweites_netz();
    test_pleite();
    test_kreuzung_wird_weiche();
}
