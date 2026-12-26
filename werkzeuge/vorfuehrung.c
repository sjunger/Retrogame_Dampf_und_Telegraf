#include "vorfuehrung.h"

#include <stddef.h>
#include <string.h>

#include "eb_ausweiche.h"
#include "eb_netz.h"
#include "eb_standarddaten.h"
#include "eb_wegsuche.h"
#include "strecke.h"

#define ORTE 8

static uint8_t befehl(eb_welt *welt, eb_befehl b, uint8_t art, uint16_t feld)
{
    b.tick = welt->tick;
    b.art = art;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    return eb_welt_befehl(welt, &b);
}

static uint16_t stadtfeld(const eb_welt *welt, uint8_t stadt)
{
    return eb_karte_feld(welt->staedte[stadt].ort.x, welt->staedte[stadt].ort.y);
}

static uint16_t abstand(uint16_t a, uint16_t b)
{
    const int dx = (a & 255) > (b & 255) ? (a & 255) - (b & 255) : (b & 255) - (a & 255);
    const int dy = (a >> 8) > (b >> 8) ? (a >> 8) - (b >> 8) : (b >> 8) - (a >> 8);

    return (uint16_t)(dx > dy ? dx : dy);
}

/* Gleis zwischen zwei Städten, dazu etwa alle 12 Felder eine Ausweichstelle */
static int verbinden(eb_welt *welt, uint16_t start, uint16_t ziel)
{
    eb_befehl b = {0};
    uint16_t feld = start;
    int stueck = 0;

    eb_strecke_suchen(welt, start, ziel);
    b.laenge = 1;
    while (feld != ziel) {
        uint8_t ergebnis;

        b.richtung = eb_strecke_weiter[feld];
        ergebnis = befehl(welt, b, EB_BEFEHL_GLEIS, feld);
        if (ergebnis != EB_OK && ergebnis != EB_NICHTS_ZU_TUN) {
            return 0;
        }
        feld = eb_karte_nachbar(feld, b.richtung);
    }
    for (feld = start; feld != ziel; feld = eb_karte_nachbar(feld, eb_strecke_weiter[feld])) {
        /* Am Ziel kommt noch ein Bahnhof hin, direkt daneben darf keine liegen */
        if (stueck >= 6 && abstand(feld, ziel) > EB_NEBENGLEIS_GEGNER + 1
            && eb_ausweiche_bauen(welt, 0, feld, eb_strecke_weiter[feld])) {
            stueck = -6;
        }
        stueck++;
    }
    return 1;
}

/* Zug zwischen Bahnhof a und b */
static int zug(eb_welt *welt, uint8_t firma, uint8_t nummer, uint8_t a, uint8_t b)
{
    eb_befehl z = {0};

    z.firma = firma;
    z.nummer = nummer;
    if (befehl(welt, z, EB_BEFEHL_ZUG_KAUFEN, welt->bahnhoefe[a].feld) != EB_OK) {
        return 0;
    }
    z.anzahl = eb_wagen_waehlen(welt, welt->bahnhoefe[a].stadt, welt->bahnhoefe[b].stadt, z.liste);
    if (z.anzahl > 4) {
        z.anzahl = 4; /* mehr schafft die erste Lok kaum */
    }
    if (befehl(welt, z, EB_BEFEHL_ZUG_WAGEN, 0) != EB_OK) {
        return 0;
    }
    z.anzahl = 2;
    z.liste[0] = b;
    z.liste[1] = a;
    return befehl(welt, z, EB_BEFEHL_ZUG_FAHRPLAN, 0) == EB_OK;
}

eb_welt *eb_vorfuehrung(void *speicher, uint32_t groesse, uint32_t startwert)
{
    static eb_spieldaten daten;
    const eb_befehl leer = {0};
    uint8_t orte[ORTE];
    uint8_t anzahl = 0, zuege = 0;
    eb_welt *welt;

    memcpy(&daten, &eb_standarddaten, sizeof(daten));
    daten.startkapital = 2000000;
    welt = eb_welt_anlegen(speicher, groesse, startwert, &daten);
    if (welt == NULL || befehl(welt, leer, EB_BEFEHL_GRUENDEN, 0) != EB_OK) {
        return NULL;
    }
    while (anzahl < ORTE) {
        /* Nächste Stadt: am dichtesten am vorhandenen Netz oder an der Mitte */
        uint16_t bester = 65535;
        uint8_t neu = 0, von = 0;
        uint8_t i, k;

        for (i = 0; i < welt->anzahl_staedte; i++) {
            const uint16_t feld = stadtfeld(welt, i);

            if (memchr(orte, i, anzahl) != NULL) {
                continue;
            }
            for (k = 0; k < (anzahl == 0 ? 1 : anzahl); k++) {
                const uint16_t mitte = eb_karte_feld(EB_KARTE_BREITE / 2, EB_KARTE_HOEHE / 2);
                const uint16_t a = abstand(feld, anzahl == 0 ? mitte : stadtfeld(welt, orte[k]));

                if (a < bester) {
                    bester = a;
                    neu = i;
                    von = k;
                }
            }
        }
        if (anzahl > 0 && !verbinden(welt, stadtfeld(welt, orte[von]), stadtfeld(welt, neu))) {
            return NULL;
        }
        orte[anzahl++] = neu;
        if (anzahl == 1) {
            continue;
        }
        if ((anzahl == 2 && befehl(welt, leer, EB_BEFEHL_BAHNHOF, stadtfeld(welt, orte[0])) != EB_OK)
            || befehl(welt, leer, EB_BEFEHL_BAHNHOF, stadtfeld(welt, neu)) != EB_OK
            || !zug(welt, 0, zuege, von, (uint8_t)(anzahl - 1))
            || !zug(welt, 0, (uint8_t)(zuege + 1), (uint8_t)(anzahl - 1), von)) {
            return NULL;
        }
        zuege = (uint8_t)(zuege + 2);
    }
    /* Nur das Startkapital war anders. Ab jetzt gelten die Daten des Spiels, damit
       Spielstände und ein neues Spiel dazu passen. */
    welt->daten = &eb_standarddaten;
    welt->daten_kennung = eb_spieldaten_kennung(&eb_standarddaten);
    return welt;
}

/* --- Die zweite Firma --- */

#define ZWEITE 1

/* Ein freies Feld im Einzugsgebiet der Stadt, möglichst nah */
static uint16_t bauplatz(const eb_welt *welt, uint8_t stadt)
{
    int weit, dx, dy;

    for (weit = 2; weit <= (int)welt->daten->einzugsgebiet; weit++) {
        for (dy = -weit; dy <= weit; dy++) {
            for (dx = -weit; dx <= weit; dx++) {
                const uint16_t feld = eb_karte_feld((uint8_t)(welt->staedte[stadt].ort.x + dx),
                                                    (uint8_t)(welt->staedte[stadt].ort.y + dy));

                if (eb_karte_besitzer(&welt->karte, feld) == 0
                    && eb_karte_art(&welt->karte, feld) == EB_EBENE) {
                    return feld;
                }
            }
        }
    }
    return EB_KEIN_FELD;
}

/* Läuft den gefundenen Weg ab und baut ihn auf Wunsch. Ergebnis: überquerte
   fremde Felder, -1 = etwas wurde abgelehnt */
static int weg_ablaufen(eb_welt *welt, const eb_wegsuche *suche, uint16_t feld, uint16_t ziel,
                        int bau)
{
    eb_befehl b = {0};
    uint16_t anfang = feld;
    int kreuzungen = 0;

    b.firma = ZWEITE;
    b.richtung = eb_wegsuche_richtung(suche, feld);
    while (feld != ziel) {
        uint8_t r;

        feld = eb_karte_nachbar(feld, b.richtung);
        b.laenge++;
        if (eb_karte_besitzer(&welt->karte, feld) != 0
            && eb_karte_besitzer(&welt->karte, feld) != ZWEITE + 1) {
            kreuzungen++;
            continue; /* geradeaus hinüber */
        }
        r = eb_wegsuche_richtung(suche, feld);
        if (feld == ziel || r != b.richtung) {
            if (bau && befehl(welt, b, EB_BEFEHL_GLEIS, anfang) != EB_OK) {
                return -1;
            }
            anfang = feld;
            b.richtung = r;
            b.laenge = 0;
        }
    }
    return kreuzungen;
}

int eb_vorfuehrung_konkurrenz(eb_welt *welt)
{
    static eb_wegsuche suche;
    eb_befehl b = {0};
    uint8_t i, k;

    b.firma = ZWEITE;
    if (befehl(welt, b, EB_BEFEHL_GRUENDEN, 0) != EB_OK) {
        return 0;
    }
    welt->firmen[ZWEITE].kasse = welt->firmen[0].kasse;
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        for (k = (uint8_t)(i + 1); k < EB_MAX_BAHNHOEFE; k++) {
            uint16_t von, nach;
            uint8_t a, z;

            if (welt->bahnhoefe[i].besitzer != 1 || welt->bahnhoefe[k].besitzer != 1) {
                continue;
            }
            von = bauplatz(welt, welt->bahnhoefe[i].stadt);
            nach = bauplatz(welt, welt->bahnhoefe[k].stadt);
            if (von == EB_KEIN_FELD || nach == EB_KEIN_FELD
                || !eb_wegsuche_start(&suche, welt, ZWEITE, von, nach)
                || eb_wegsuche_weiter(&suche, welt, 65535) != EB_SUCHE_FERTIG
                || weg_ablaufen(welt, &suche, von, nach, 0) < 1) {
                continue;
            }
            if (weg_ablaufen(welt, &suche, von, nach, 1) < 0
                || befehl(welt, b, EB_BEFEHL_BAHNHOF, von) != EB_OK
                || befehl(welt, b, EB_BEFEHL_BAHNHOF, nach) != EB_OK) {
                return 0;
            }
            a = eb_welt_bahnhof(welt, von);
            for (z = 0; welt->zuege[z].besitzer != 0; z++) {
            }
            return zug(welt, ZWEITE, z, a, eb_welt_bahnhof(welt, nach));
        }
    }
    return 0;
}
