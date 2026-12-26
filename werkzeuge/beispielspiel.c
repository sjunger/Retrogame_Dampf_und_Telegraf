/* Zum Balancieren: liest die Textdateien aus daten/spiel und zeigt, was die
   Werte im Spiel bedeuten. Nach einer Änderung ist kein neuer Build nötig.
   Wächst mit dem Spielkern mit.

   Aufruf: beispielspiel [Datenordner] [Kartennummer] [Bild.bmp] */
#include <stdio.h>
#include <stdlib.h>

#include "eb_ausweiche.h"
#include "eb_bau.h"
#include "eb_geld.h"
#include "eb_stadt.h"
#include "eb_welt.h"
#include "karte_bmp.h"
#include "spieldaten_lesen.h"
#include "strecke.h"

#define STRECKE 40 /* Felder der Beispielstrecke */

static spieldaten_t s;
static eb_welt speicher;
static eb_welt ohne_bahn; /* dieselbe Welt, in der niemand baut */

/* Tage für die Beispielstrecke auf ebenem Gelände, aufgerundet */
static unsigned fahrtage(const eb_spieldaten *d, const eb_lokart *lok)
{
    const uint32_t je_tag = (uint32_t)lok->tempo * d->tempo_massstab * EB_TICKS_PRO_TAG;

    return (unsigned)(((uint32_t)STRECKE * 256 + je_tag - 1) / je_tag);
}

static void waren_zeigen(const eb_spieldaten *d)
{
    /* Erste Lok als Maßstab für die Fahrzeit */
    const unsigned tage = fahrtage(d, &d->lokarten[0]);
    int i;

    printf("WAREN: Wert einer Wagenladung in Taler, nach %d Feldern mit %s (%u Tage)\n\n",
           STRECKE, s.loks[0], tage);
    printf("  %-18s %8s %12s %12s %8s\n", "", "Preis", "bei Ankunft", "Wagenpreis", "Tonnen");
    for (i = 0; i < d->anzahl_waren; i++) {
        const eb_ware *w = &d->waren[i];
        long rest = 1000L - (long)w->verlust * (long)tage;

        if (rest < 0) {
            rest = 0;
        }
        printf("  %-18s %8u %12ld %12u %8u\n", s.waren[i], (unsigned)w->preis,
               (long)w->preis * rest / 1000, (unsigned)w->wagenpreis, (unsigned)w->gewicht);
    }
}

static void betriebe_zeigen(const eb_spieldaten *d)
{
    int i, k;

    printf("\nBETRIEBE: Taler im Monat bei voller Auslastung, ohne Transport\n\n");
    printf("  %-18s %8s %12s %12s\n", "", "Einkauf", "Verkauf", "Mehrwert");
    for (i = 0; i < d->anzahl_betriebsarten; i++) {
        const eb_betriebsart *b = &d->betriebsarten[i];
        const long verkauf = (long)b->ausgang.menge * d->waren[b->ausgang.ware].preis;
        long einkauf = 0;

        for (k = 0; k < EB_MAX_EINGAENGE; k++) {
            einkauf += (long)b->eingang[k].menge * d->waren[b->eingang[k].ware].preis;
        }
        printf("  %-18s %8ld %12ld %12ld%s\n", s.betriebe[i], einkauf, verkauf,
               verkauf - einkauf, verkauf <= einkauf ? "  ACHTUNG: lohnt sich nie" : "");
    }
}

static void loks_zeigen(const eb_spieldaten *d)
{
    int i;

    printf("\nLOKS: Fahrzeit für %d Felder Ebene, Wagen mit %s in der Ebene\n\n", STRECKE,
           s.waren[d->anzahl_waren > 2 ? 2 : 0]);
    printf("  %-18s %8s %12s %12s %8s %8s\n", "", "ab", "Preis", "Unterhalt", "Tage", "Wagen");
    for (i = 0; i < d->anzahl_lokarten; i++) {
        const eb_lokart *l = &d->lokarten[i];

        printf("  %-18s %8u %12u %12u %8u %8u\n", s.loks[i], (unsigned)l->ab_jahr,
               (unsigned)l->preis, (unsigned)l->unterhalt, fahrtage(d, l),
               (unsigned)(l->zugkraft / d->waren[d->anzahl_waren > 2 ? 2 : 0].gewicht));
    }
}

/* Rückt nach sichtbaren Zeichen ein, denn Umlaute haben in UTF-8 zwei Byte */
static void betrag_zeigen(const char *text, long betrag)
{
    int breite = 0;
    const char *t;

    for (t = text; *t != 0; t++) {
        breite += ((unsigned char)*t & 0xC0) != 0x80;
    }
    printf("  %s%*s %10ld\n", text, breite < 40 ? 40 - breite : 0, "", betrag);
}

/* --- Beispielstrecke auf der Testkarte --- */

/* Baut ein Stück und meldet, wenn der Kern ablehnt */
static uint8_t befehl_geben(eb_welt *welt, uint8_t art, uint16_t feld, uint8_t richtung)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.art = art;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    b.richtung = richtung;
    b.laenge = 1;

    return eb_welt_befehl(welt, &b);
}

/* --- Züge auf der Beispielstrecke --- */

static uint8_t zug_befehl(eb_welt *welt, uint8_t art, uint8_t zug, uint8_t anzahl, uint8_t a,
                          uint8_t b)
{
    eb_befehl befehl = {0};
    uint8_t i;

    befehl.tick = welt->tick;
    befehl.art = art;
    befehl.nummer = zug;
    befehl.anzahl = anzahl;
    for (i = 0; i < anzahl && i < EB_MAX_LISTE; i++) {
        befehl.liste[i] = i == 0 ? a : b;
    }
    return eb_welt_befehl(welt, &befehl);
}

/* Lässt die Zeit laufen, bis der Zug im Bahnhof hält. Ergebnis in Ticks */
static unsigned bis_ankunft(eb_welt *welt, uint8_t zug, uint8_t bahnhof)
{
    unsigned ticks = 0;

    while (ticks < 40000U
           && (welt->zuege[zug].zustand != EB_ZUG_HAELT
               || welt->zuege[zug].feld != welt->bahnhoefe[bahnhof].feld)) {
        eb_welt_tick(welt);
        ticks++;
    }
    return ticks;
}

/* Stellt Zug 0 in Bahnhof 0 und Zug 1 in Bahnhof 1 ab */
static int abstellen(eb_welt *welt)
{
    uint8_t z;
    int gut = 1;

    for (z = 0; z < 2; z++) {
        if (welt->zuege[z].zustand != EB_ZUG_STEHT) {
            (void)bis_ankunft(welt, z, z);
            gut = gut && zug_befehl(welt, EB_BEFEHL_ZUG_FAHRPLAN, z, 0, 0, 0) == EB_OK;
        }
    }
    return gut;
}

/* Beide fahren gleichzeitig von verschiedenen Enden los */
static int losfahren(eb_welt *welt)
{
    return zug_befehl(welt, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0) == EB_OK
           && zug_befehl(welt, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 0, 1) == EB_OK;
}

/* Alle Ankünfte in einem Jahr */
static unsigned ankuenfte_im_jahr(eb_welt *welt, uint8_t zuege)
{
    unsigned zahl = 0;
    uint32_t t;
    uint8_t z;

    for (t = 0; t < EB_TICKS_PRO_JAHR; t++) {
        uint8_t vorher[2];

        for (z = 0; z < zuege; z++) {
            vorher[z] = welt->zuege[z].zustand;
        }
        eb_welt_tick(welt);
        for (z = 0; z < zuege; z++) {
            zahl += welt->zuege[z].zustand == EB_ZUG_HAELT && vorher[z] != EB_ZUG_HAELT;
        }
    }
    return zahl;
}

static int zuege_zeigen(eb_welt *welt, uint16_t start, uint16_t ziel)
{
    const eb_spieldaten *d = welt->daten;
    const uint8_t ware = d->anzahl_waren > 2 ? 2 : 0;
    uint16_t mitte = start;
    uint8_t wagen, gut;
    uint32_t i;

    /* Geld spielt hier keine Rolle, es geht um die Fahrzeiten */
    welt->firmen[0].kasse = 1000000;
    gut = (uint8_t)(befehl_geben(welt, EB_BEFEHL_ZUG_KAUFEN, start, 0) == EB_OK
                    && befehl_geben(welt, EB_BEFEHL_ZUG_KAUFEN, ziel, 0) == EB_OK);
    printf("\nZÜGE auf der Beispielstrecke: %s mit Wagen für %s\n\n", s.loks[0], s.waren[ware]);
    printf("  %8s %8s %12s %12s\n", "Wagen", "Tonnen", "beladen hin", "zurück");
    for (wagen = 0; wagen <= EB_MAX_WAGEN && gut; wagen = (uint8_t)(wagen + 2)) {
        unsigned hin, zurueck, last;

        gut = (uint8_t)(zug_befehl(welt, EB_BEFEHL_ZUG_WAGEN, 0, wagen, ware, ware) == EB_OK
                        && zug_befehl(welt, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0) == EB_OK);
        last = welt->zuege[0].last;
        hin = bis_ankunft(welt, 0, 1);
        zurueck = bis_ankunft(welt, 0, 0) - (unsigned)d->aufenthalt * EB_TICKS_PRO_TAG;
        printf("  %8u %8u %12u %12u\n", (unsigned)wagen, last,
               (hin + EB_TICKS_PRO_TAG - 1) / EB_TICKS_PRO_TAG,
               (zurueck + EB_TICKS_PRO_TAG - 1) / EB_TICKS_PRO_TAG);
    }

    /* Was bringen ein zweiter Zug und eine Ausweichstelle? */
    gut = (uint8_t)(gut && zug_befehl(welt, EB_BEFEHL_ZUG_WAGEN, 0, 4, ware, ware) == EB_OK
                    && zug_befehl(welt, EB_BEFEHL_ZUG_WAGEN, 1, 4, ware, ware) == EB_OK
                    && zug_befehl(welt, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0) == EB_OK);
    printf("\n  Ankünfte in einem Jahr, je Zug 4 Wagen, Aufenthalt %u Tage:\n",
           (unsigned)d->aufenthalt);
    betrag_zeigen("ein Zug", (long)ankuenfte_im_jahr(welt, 1));
    gut = (uint8_t)(gut && zug_befehl(welt, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 0, 1) == EB_OK);
    betrag_zeigen("zwei Züge ohne Ausweichstelle", (long)ankuenfte_im_jahr(welt, 2));
    for (i = 0; i < welt->firmen[0].gleise / 2; i++) {
        mitte = eb_karte_nachbar(mitte, eb_strecke_weiter[mitte]);
    }
    /* Von der Mitte an das erste Stück, neben dem Platz ist */
    while (mitte != ziel && !eb_ausweiche_bauen(welt, 0, mitte, eb_strecke_weiter[mitte])) {
        mitte = eb_karte_nachbar(mitte, eb_strecke_weiter[mitte]);
    }
    gut = (uint8_t)(gut && mitte != ziel);
    betrag_zeigen("mit Ausweichstelle, hintereinander", (long)ankuenfte_im_jahr(welt, 2));
    gut = (uint8_t)(gut && abstellen(welt) && losfahren(welt));
    betrag_zeigen("mit Ausweichstelle, von beiden Enden", (long)ankuenfte_im_jahr(welt, 2));
    gut = (uint8_t)(gut && abstellen(welt));
    if (!gut) {
        fprintf(stderr, "Ein Befehl für die Züge wurde abgelehnt.\n");
    }
    return gut;
}

/* --- Städte und Waren --- */

static void stadt_zeigen(const eb_welt *welt, uint8_t nummer, const char *name)
{
    const eb_spieldaten *d = welt->daten;
    const eb_stadt *st = &welt->staedte[nummer];
    int i;

    printf("\n  %s: %ld Einwohner, Betriebe:", name, (long)st->einwohner);
    for (i = 0; i < d->anzahl_betriebsarten; i++) {
        if (((st->betriebe >> i) & 1) != 0) {
            printf(" %s", s.betriebe[i]);
        }
    }
    printf("\n  %-18s %10s %10s %10s %8s\n", "", "Angebot", "Vorrat", "Bedarf", "Preis");
    for (i = 0; i < d->anzahl_waren; i++) {
        if (st->angebot[i] != 0 || st->bedarf[i] != 0) {
            printf("  %-18s %10.1f %10.1f %10.1f %8u\n", s.waren[i], st->angebot[i] / 100.0,
                   st->vorrat[i] / 100.0, st->bedarf[i] / 100.0, (unsigned)st->preis[i]);
        }
    }
}

/* strecke: was der Bau gekostet hat */
static int waren_fahren(eb_welt *welt, uint32_t karte, uint8_t a, uint8_t b, long strecke)
{
    const eb_spieldaten *d = welt->daten;
    const int jahre = 20;
    const int32_t *abschluss = welt->firmen[0].letztes_jahr;
    long gewinn_summe = 0;
    long ausgaben;
    double geliefert[EB_MAX_WAREN] = {0};
    double wert[EB_MAX_WAREN] = {0};
    double erloes[EB_MAX_WAREN] = {0};
    eb_welt *leer = eb_welt_anlegen(&ohne_bahn, (uint32_t)sizeof(ohne_bahn), karte, d);
    eb_befehl befehl = {0};
    uint32_t t;
    uint8_t gut = 1;
    uint8_t z, w;
    int i;

    while (leer->tick < welt->tick) {
        eb_welt_tick(leer);
    }
    printf("\nSTÄDTE an der Beispielstrecke, Mengen in Wagenladungen, Bedarf im Monat\n");
    stadt_zeigen(leer, a, "Start");
    stadt_zeigen(leer, b, "Ziel");

    befehl.tick = welt->tick;
    befehl.art = EB_BEFEHL_ZUG_WAGEN;
    befehl.anzahl = eb_wagen_waehlen(leer, a, b, befehl.liste);
    printf("\n%d JAHRE BETRIEB mit zwei Zügen, jeder mit:", jahre);
    for (w = 0; w < befehl.anzahl; w++) {
        printf(" %s", s.waren[befehl.liste[w]]);
    }
    printf("\n\n");
    /* Beide Züge sind abgestellt, umstellen geht nur im Bahnhof */
    for (z = 0; z < 2; z++) {
        befehl.nummer = z;
        gut = (uint8_t)(gut && eb_welt_befehl(welt, &befehl) == EB_OK);
    }
    gut = (uint8_t)(gut && losfahren(welt));

    /* Kosten erst ab jetzt zählen, die Probefahrten gehören nicht dazu */
    printf("  %4s %10s %12s %12s %10s %12s\n", "Jahr", "Erlöse", "Strecke", "Züge", "Gewinn",
           "je Zug");
    ausgaben = strecke + eb_ausweiche_kosten(d) + 2L * d->lokarten[0].preis;
    for (w = 0; w < befehl.anzahl; w++) {
        ausgaben += 2L * d->waren[befehl.liste[w]].wagenpreis;
    }
    for (t = 0; t < (uint32_t)jahre * EB_TICKS_PRO_JAHR; t++) {
        const uint16_t jahr = welt->datum.jahr;
        uint8_t ladung[2][EB_MAX_WAGEN];
        uint16_t preis[2][EB_MAX_WAREN];

        for (z = 0; z < 2; z++) {
            for (w = 0; w < EB_MAX_WAGEN; w++) {
                ladung[z][w] = welt->zuege[z].ladung[w];
            }
        }
        for (w = 0; w < EB_MAX_WAREN; w++) {
            preis[0][w] = welt->staedte[a].preis[w];
            preis[1][w] = welt->staedte[b].preis[w];
        }
        eb_welt_tick(welt);
        for (z = 0; z < 2; z++) {
            const eb_zug *zug = &welt->zuege[z];

            for (w = 0; w < zug->anzahl_wagen; w++) {
                if (ladung[z][w] > 0 && zug->ladung[w] == 0) {
                    const int ort = zug->feld == welt->bahnhoefe[1].feld;

                    geliefert[zug->wagen[w]] += ladung[z][w] / 100.0;
                    wert[zug->wagen[w]] += preis[ort][zug->wagen[w]] * (ladung[z][w] / 100.0);
                    erloes[zug->wagen[w]] += (double)eb_geld_erloes(
                        welt, zug->wagen[w], ladung[z][w], zug->herkunft[w], ort ? b : a,
                        (uint16_t)((uint16_t)(welt->tick / EB_TICKS_PRO_TAG) - zug->ladetag[w]),
                        preis[ort][zug->wagen[w]]);
                }
            }
        }
        /* Das erste, angebrochene Jahr enthält noch die Probefahrten */
        if (welt->datum.jahr != jahr && t >= EB_TICKS_PRO_JAHR) {
            const long gewinn = (long)abschluss[EB_POSTEN_ERLOES] + abschluss[EB_POSTEN_STRECKE]
                                + abschluss[EB_POSTEN_ZUEGE] + abschluss[EB_POSTEN_ZINSEN];

            gewinn_summe += gewinn;
            printf("  %4u %9ld %11ld %11ld %10ld %6ld %6ld\n", (unsigned)jahr,
                   (long)abschluss[EB_POSTEN_ERLOES], (long)abschluss[EB_POSTEN_STRECKE],
                   (long)abschluss[EB_POSTEN_ZUEGE], gewinn,
                   (long)welt->zuege[0].gewinn_vorjahr, (long)welt->zuege[1].gewinn_vorjahr);
            if (welt->firmen[0].minusjahre >= EB_PLEITE_JAHRE) {
                printf("  ACHTUNG: Die Firma ist pleite, im Spiel wäre hier Schluss.\n");
            } else if (welt->firmen[0].minusjahre > 0) {
                printf("  ACHTUNG: Die Kasse ist im Minus. Noch ein Jahr, dann ist die Firma pleite.\n");
            }
        }
    }
    while (leer->tick < welt->tick) {
        eb_welt_tick(leer);
    }

    printf("\n  Gewinn im Mittel: %ld Taler im Jahr. Gebaut und gekauft für %ld Taler.\n\n",
           gewinn_summe / (jahre - 1), ausgaben);
    printf("  %-18s %14s %16s %12s\n", "", "Ladungen/Jahr", "Preis im Mittel", "Erlös");
    for (i = 0; i < d->anzahl_waren; i++) {
        if (geliefert[i] > 0) {
            printf("  %-18s %14.1f %16.0f %11.0f\n", s.waren[i], geliefert[i] / jahre,
                   wert[i] / geliefert[i], erloes[i] / geliefert[i]);
        }
    }
    printf("\n  %-18s %14s %14s\n", "Einwohner", "ohne Bahn", "mit Bahn");
    printf("  %-18s %14ld %14ld\n", "Start", (long)leer->staedte[a].einwohner,
           (long)welt->staedte[a].einwohner);
    printf("  %-18s %14ld %14ld\n", "Ziel", (long)leer->staedte[b].einwohner,
           (long)welt->staedte[b].einwohner);
    stadt_zeigen(welt, a, "Start danach");
    stadt_zeigen(welt, b, "Ziel danach");
    return gut;
}

static int strecke_zeigen(const eb_spieldaten *d, uint32_t karte, const char *bild)
{
    static const char *const arten[EB_GELAENDE_ARTEN] = {"Ebene", "Wald",  "Hügel",
                                                         "Berg",  "Fluss", "Stadt"};
    eb_welt *welt = eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), karte, d);
    int felder[EB_GELAENDE_ARTEN] = {0};
    uint16_t start, ziel, feld;
    uint16_t beste = 0, i;
    int bester_abstand = 1000;
    uint8_t ergebnis;
    int32_t vorher;
    long gebaut;
    char text[100];

    /* Die Nachbarstadt, deren Entfernung der Beispielstrecke am nächsten kommt */
    for (i = 1; i < welt->anzahl_staedte; i++) {
        const int dx = abs((int)welt->staedte[i].ort.x - (int)welt->staedte[0].ort.x);
        const int dy = abs((int)welt->staedte[i].ort.y - (int)welt->staedte[0].ort.y);
        const int abstand = abs((dx > dy ? dx : dy) - STRECKE);

        if (abstand < bester_abstand) {
            bester_abstand = abstand;
            beste = i;
        }
    }
    start = eb_karte_feld(welt->staedte[0].ort.x, welt->staedte[0].ort.y);
    ziel = eb_karte_feld(welt->staedte[beste].ort.x, welt->staedte[beste].ort.y);
    printf("\nBEISPIELSTRECKE auf Karte %lu: von Feld %u/%u nach %u/%u, günstigster Weg\n\n",
           (unsigned long)karte, (unsigned)(start & 255), (unsigned)(start >> 8),
           (unsigned)(ziel & 255), (unsigned)(ziel >> 8));

    ergebnis = befehl_geben(welt, EB_BEFEHL_GRUENDEN, 0, 0);
    betrag_zeigen("Startkapital", (long)welt->firmen[0].kasse);
    vorher = welt->firmen[0].kasse;
    eb_strecke_suchen(welt, start, ziel);
    felder[eb_karte_art(&welt->karte, start)]++;
    for (feld = start; feld != ziel && ergebnis == EB_OK;) {
        ergebnis = befehl_geben(welt, EB_BEFEHL_GLEIS, feld, eb_strecke_weiter[feld]);
        if (ergebnis == EB_OK) {
            feld = eb_karte_nachbar(feld, eb_strecke_weiter[feld]);
            felder[eb_karte_art(&welt->karte, feld)]++;
        }
    }
    snprintf(text, sizeof(text), "%lu Gleisstücke", (unsigned long)welt->firmen[0].gleise);
    betrag_zeigen(text, (long)(welt->firmen[0].kasse - vorher));
    vorher = welt->firmen[0].kasse;
    if (ergebnis == EB_OK) {
        ergebnis = befehl_geben(welt, EB_BEFEHL_BAHNHOF, start, 0);
    }
    if (ergebnis == EB_OK) {
        ergebnis = befehl_geben(welt, EB_BEFEHL_BAHNHOF, ziel, 0);
    }
    betrag_zeigen("Bahnhöfe", (long)(welt->firmen[0].kasse - vorher));
    betrag_zeigen("Rest", (long)welt->firmen[0].kasse);
    gebaut = -(long)welt->firmen[0].dieses_jahr[EB_POSTEN_BAU];
    if (ergebnis == EB_ZU_WENIG_GELD) {
        printf("  ACHTUNG: Das Geld ist unterwegs ausgegangen, die Strecke ist nicht fertig.\n");
    } else if (ergebnis != EB_OK) {
        fprintf(stderr, "Der Bau wurde abgelehnt, Grund %u.\n", (unsigned)ergebnis);
        return 0;
    }
    printf("\n  Gelände:");
    for (i = 0; i < EB_GELAENDE_ARTEN; i++) {
        printf(" %s %d%s", arten[i], felder[i], i + 1 < EB_GELAENDE_ARTEN ? "," : "\n");
    }
    if (bild != NULL) {
        if (karte_bmp_schreiben(bild, &welt->karte) != 0) {
            return 0;
        }
        printf("  Bild: %s (Gleis schwarz, Bahnhöfe gelb)\n", bild);
    }
    /* Ohne fertige Strecke fährt nichts */
    return ergebnis != EB_OK
           || (zuege_zeigen(welt, start, ziel) && waren_fahren(welt, karte, 0, (uint8_t)beste, gebaut));
}

int main(int argc, char *argv[])
{
    if (!spieldaten_lesen(argc > 1 ? argv[1] : "daten/spiel", &s)) {
        return 1;
    }
    waren_zeigen(&s.daten);
    betriebe_zeigen(&s.daten);
    loks_zeigen(&s.daten);
    return strecke_zeigen(&s.daten, argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : 1838,
                          argc > 3 ? argv[3] : NULL)
               ? 0
               : 1;
}
