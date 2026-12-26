/* Leisten der Spielansicht. Entworfen für 320 Punkte Breite, auf breiteren
   Bildschirmen steht unten zusätzlich ein Hinweis auf die Tasten. */
#include "eb_blatt.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_hinweis.h"
#include "eb_kacheln.h"
#include "eb_overlay.h"
#include "eb_spiel.h"
#include "eb_stadt.h"
#include "eb_symbole.h"
#include "eb_zeichnen.h"
#include "eb_zeitung.h"
#include "eb_zugfenster.h"

#define RAND 4
#define TEXT_Y 2

/* Ergebnis: Farbe für Text darauf */
static uint8_t leiste(int16_t y, int16_t strich_y, int16_t breite)
{
    if (eb_zeichne_schmuck(EB_SCHMUCK_LEISTE, 0, y, breite, EB_LEISTE_HOEHE, 0)) {
        return EB_FARBE_WEISS;
    }
    eb_zeichne_flaeche(0, y, breite, EB_LEISTE_HOEHE, EB_FARBE_LEISTE);
    eb_zeichne_flaeche(0, strich_y, breite, 1, EB_FARBE_TEXT);
    return EB_FARBE_TEXT;
}

static void datum_schreiben(const eb_spiel *s, uint8_t *ziel, uint16_t groesse)
{
    const eb_datum *d = &s->welt->datum;
    const uint8_t *monat = eb_text(&s->texte, (uint16_t)(TXT_MONAT_01 + d->monat - 1));
    const uint8_t *werte[3];
    uint8_t tag[4];
    uint8_t jahr[8];

    eb_text_nummer(d->tag, tag, sizeof(tag));
    eb_text_nummer(d->jahr, jahr, sizeof(jahr));
    /* Reihenfolge in beiden Sprachen: Tag, Monat, Jahr */
    werte[0] = tag;
    werte[1] = monat;
    werte[2] = jahr;
    eb_text_einsetzen(eb_text(&s->texte, TXT_DATUM), werte, 3, ziel, groesse);
}

/* Dreieck nach rechts, 4 breit und 7 hoch */
static void dreieck(int16_t x, int16_t y)
{
    static const uint8_t breite[7] = {1, 2, 3, 4, 3, 2, 1};
    uint8_t i;

    for (i = 0; i < 7; i++) {
        eb_zeichne_flaeche(x, (int16_t)(y + i), breite[i], 1, EB_FARBE_TEXT);
    }
}

static void knopf_zeichnen(const eb_spiel *s, uint8_t knopf)
{
    const int16_t x = eb_spiel_knopf_x(s, knopf);
    const int16_t breite =
        knopf == EB_KNOPF_SPRACHE ? (int16_t)(s->ansicht.breite - x) : EB_KNOPF_BREITE;
    const uint8_t aktiv = (uint8_t)(knopf == s->tempo);
    uint8_t i;

    /* Der Rand gehört zugleich zum nächsten Knopf */
    if (!eb_zeichne_schmuck(EB_SCHMUCK_KNOPF, x, 0,
                            (int16_t)(breite + (knopf != EB_KNOPF_SPRACHE)), EB_LEISTE_HOEHE,
                            (uint16_t)(1 + aktiv))) {
        eb_zeichne_flaeche(x, 0, breite, EB_LEISTE_HOEHE - 1,
                           aktiv ? EB_FARBE_WEISS : EB_FARBE_PAPIER);
        eb_zeichne_flaeche(x, 0, 1, EB_LEISTE_HOEHE - 1, EB_FARBE_TEXT);
        if (knopf == EB_KNOPF_NAEHER || knopf == eb_spiel_tempo_grenze(s)) {
            eb_zeichne_flaeche((int16_t)(x + breite), 0, 1, EB_LEISTE_HOEHE - 1, EB_FARBE_TEXT);
        }
    }
    if (aktiv) {
        eb_zeichne_flaeche((int16_t)(x + 1), EB_LEISTE_HOEHE - 3, (int16_t)(breite - 1), 2,
                           EB_FARBE_DACH);
    }
    switch (knopf) {
    case EB_KNOPF_PAUSE:
        eb_zeichne_flaeche((int16_t)(x + 5), 2, 2, 7, EB_FARBE_TEXT);
        eb_zeichne_flaeche((int16_t)(x + 9), 2, 2, 7, EB_FARBE_TEXT);
        break;
    case EB_KNOPF_NAEHER:
        eb_zeichne_flaeche((int16_t)(x + 7), 3, 1, 7, EB_FARBE_TEXT);
        eb_zeichne_flaeche((int16_t)(x + 4), 6, 7, 1, EB_FARBE_TEXT);
        break;
    case EB_KNOPF_WEITER:
        eb_zeichne_flaeche((int16_t)(x + 4), 6, 7, 1, EB_FARBE_TEXT);
        break;
    case EB_KNOPF_SPRACHE:
        eb_zeichne_text((int16_t)(x + RAND), TEXT_Y, eb_text(&s->texte, TXT_SPRACHE_KURZ),
                        EB_FARBE_TEXT);
        break;
    default: /* ein bis drei Dreiecke */
        for (i = 0; i < knopf; i++) {
            dreieck((int16_t)(x + 8 - 2 * knopf + 4 * i), 2);
        }
        break;
    }
}

/* breite: so weit wird der Untergrund gezeichnet */
static void werte_schreiben(const eb_spiel *s, int16_t breite)
{
    const int32_t kasse = s->welt->firmen[s->firma].kasse;
    const uint8_t *werte[1];
    uint8_t zahl[16];
    uint8_t zeile[40];
    uint8_t textfarbe;
    int16_t kasse_x;

    textfarbe = leiste(0, EB_LEISTE_HOEHE - 1, breite);
    datum_schreiben(s, zeile, sizeof(zeile));
    eb_zeichne_text(RAND, TEXT_Y, zeile, textfarbe);

    eb_text_zahl(&s->texte, kasse, zahl, sizeof(zahl));
    werte[0] = zahl;
    eb_text_einsetzen(eb_text(&s->texte, eb_text_mehrzahl(TXT_TALER_EINS, kasse)), werte, 1, zeile,
                      sizeof(zeile));
    kasse_x = (int16_t)(EB_KASSE_RECHTS - eb_text_breite(zeile));
    if (kasse < 0 && textfarbe != EB_FARBE_TEXT) {
        /* Rot auf Holz ist schlecht zu lesen */
        eb_zeichne_flaeche((int16_t)(kasse_x - 3), 1, (int16_t)(EB_KASSE_RECHTS - kasse_x + 5),
                           EB_LEISTE_HOEHE - 2, EB_FARBE_WEISS);
    }
    eb_zeichne_text(kasse_x, TEXT_Y, zeile, kasse < 0 ? EB_FARBE_DACH : textfarbe);
}

void eb_spiel_leiste_werte(const eb_spiel *s)
{
    werte_schreiben(s, eb_spiel_knopf_x(s, EB_KNOPF_PAUSE));
}

void eb_spiel_leiste_oben(const eb_spiel *s)
{
    uint8_t i;

    werte_schreiben(s, s->ansicht.breite);
    for (i = 0; i < EB_KNOEPFE; i++) {
        if (i <= eb_spiel_tempo_grenze(s) || i >= EB_KNOPF_WEITER) {
            knopf_zeichnen(s, i);
        }
    }
}

/* Schreibt einen Text und danach einen Abstand. Ergebnis: x für den nächsten */
static int16_t schreiben(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    eb_zeichne_text(x, y, text, farbe);
    return (int16_t)(x + eb_text_breite(text) + 8);
}

static int16_t stadt_schreiben(const eb_spiel *s, uint8_t nummer, int16_t y, uint8_t farbe)
{
    const eb_stadt *stadt = &s->welt->staedte[nummer];
    const uint8_t *werte[2];
    uint8_t zahl[16];
    uint8_t zeile[60];
    int16_t x;
    uint8_t i;

    eb_text_zahl(&s->texte, stadt->einwohner, zahl, sizeof(zahl));
    werte[0] = eb_spiel_stadtname(s, nummer);
    werte[1] = zahl;
    eb_text_einsetzen(eb_text(&s->texte, TXT_EINWOHNER), werte, 2, zeile, sizeof(zeile));
    x = schreiben(RAND, y, zeile, farbe);
    for (i = 0; i < s->welt->daten->anzahl_betriebsarten; i++) {
        if (((uint16_t)(stadt->betriebe >> i) & 1) != 0) {
            x = schreiben(x, y, eb_text(&s->texte, eb_texte_betriebe[i]), farbe);
        }
    }
    return x;
}

static int16_t feld_schreiben(const eb_spiel *s, uint8_t feld_x, uint8_t feld_y, int16_t y,
                              uint8_t farbe)
{
    /* Reihenfolge wie EB_EBENE bis EB_STADT */
    static const uint8_t namen[EB_GELAENDE_ARTEN] = {TXT_EBENE, TXT_WALD,  TXT_HUEGEL,
                                                     TXT_BERG,  TXT_FLUSS, TXT_STADT};
    const uint8_t art = eb_karte_art(&s->welt->karte, eb_karte_feld(feld_x, feld_y));
    const uint8_t *werte[2];
    uint8_t zahl_x[8];
    uint8_t zahl_y[8];
    uint8_t zeile[40];

    eb_text_nummer(feld_x, zahl_x, sizeof(zahl_x));
    eb_text_nummer(feld_y, zahl_y, sizeof(zahl_y));
    werte[0] = zahl_x;
    werte[1] = zahl_y;
    eb_text_einsetzen(eb_text(&s->texte, TXT_ORT), werte, 2, zeile, sizeof(zeile));
    eb_zeichne_text(RAND, y, zeile, farbe);
    /* Feste Spalte, damit der Name beim Bewegen nicht springt */
    if (s->overlay == EB_OVERLAY_AUSLASTUNG
        && s->welt->karte.gleise[eb_karte_feld(feld_x, feld_y)] != 0) {
        eb_text_nummer(eb_auslastung_feld(s->auslastung, &s->welt->karte,
                                          eb_karte_feld(feld_x, feld_y)),
                       zahl_x, sizeof(zahl_x));
        eb_text_einsetzen(eb_text(&s->texte, TXT_STRECKE_BELEGT), werte, 1, zeile, sizeof(zeile));
        return schreiben(RAND + 90, y, zeile, farbe);
    }
    schreiben(RAND + 90, y, eb_text(&s->texte, namen[art]), farbe);
    return RAND + 90 + 60;
}

/* Hinweis zum Werkzeug, ohne Werkzeug zu den Tasten */
static void hilfe_schreiben(const eb_spiel *s, uint8_t *ziel, uint16_t groesse)
{
    const uint16_t nummer = s->fenster >= EB_FENSTER_ZEITUNG ? (uint16_t)TXT_ZEITUNG_HILFE
                            : s->fenster >= EB_FENSTER_MENUE ? (uint16_t)TXT_MENUE_HILFE
                            : eb_overlay_getroffen(s) ? (uint16_t)TXT_OVERLAY_HILFE
                            : eb_hinweis_getroffen(s) ? (uint16_t)TXT_HINWEIS_HILFE
                            : eb_spiel_kasse_getroffen(s) && eb_zeitung_vorhanden(s)
                                ? (uint16_t)TXT_KASSE_HILFE
                            : s->auto_fehler ? (uint16_t)TXT_AUTO_FEHLER
                            : s->fenster == EB_FENSTER_FAHRPLAN ? (uint16_t)TXT_FAHRPLAN_HILFE
                            : s->fenster == EB_FENSTER_BANK && eb_fenster_getroffen(s)
                                ? (uint16_t)TXT_BANK_HILFE
                            : s->fenster == EB_FENSTER_BOERSE && eb_fenster_getroffen(s)
                                ? (uint16_t)TXT_BOERSE_HILFE
                            : (s->fenster == EB_FENSTER_RANG || s->fenster == EB_FENSTER_AUFGABEN) && eb_fenster_getroffen(s)
                                ? (uint16_t)TXT_RANG_HILFE
                            : eb_fenster_getroffen(s)
                                ? (uint16_t)(s->fenster >= EB_FENSTER_ZUEGE ? TXT_ZUEGE_HILFE
                                                                            : TXT_FENSTER_HILFE)
                            : s->werkzeug == EB_WERKZEUG_HAND
                                ? (uint16_t)TXT_TASTEN
                                : (uint16_t)(TXT_HILFE_1 + s->werkzeug - 1);
    const uint8_t *werte[1];
    uint8_t weite[8];

    eb_text_nummer(s->welt->daten->einzugsgebiet, weite, sizeof(weite));
    werte[0] = weite;
    eb_text_einsetzen(eb_text(&s->texte, nummer), werte, 1, ziel, groesse);
}

void eb_spiel_leiste_unten(const eb_spiel *s)
{
    const int16_t oben = (int16_t)(s->ansicht.hoehe - EB_LEISTE_HOEHE);
    const int16_t y = (int16_t)(oben + TEXT_Y + 1);
    const uint8_t knopf = eb_spiel_bauknopf(s);
    uint8_t hilfe[80];
    int16_t hilfe_x;
    int16_t ende = RAND;
    uint8_t farbe;
    eb_ort feld;

    hilfe_schreiben(s, hilfe, sizeof(hilfe));
    hilfe_x = (int16_t)(s->ansicht.breite - eb_text_breite(hilfe) - RAND);

    farbe = leiste(oben, oben, s->ansicht.breite);
    if (knopf != EB_KEIN_KNOPF) {
        ende = schreiben(RAND, y, eb_text(&s->texte, (uint16_t)(TXT_WERKZEUG_0 + knopf)), farbe);
    } else if (eb_fenster_getroffen(s)) {
        uint8_t zeile[90];

        if (eb_zugfenster_hinweis(s, zeile, sizeof(zeile))) {
            ende = schreiben(RAND, y, zeile, farbe);
        }
    } else if (eb_spiel_feld(s, &feld)) {
        const uint8_t stadt = eb_spiel_stadt_bei_maus(s);

        ende = stadt != EB_KEINE_STADT ? stadt_schreiben(s, stadt, y, farbe)
                                       : feld_schreiben(s, feld.x, feld.y, y, farbe);
    }
    if (hilfe_x >= ende) {
        eb_zeichne_text(hilfe_x, y, hilfe, farbe);
    }
}

void eb_spiel_bauleiste(const eb_spiel *s)
{
    const uint8_t rueck = eb_spiel_rueck_moeglich(s);
    uint8_t i;

    for (i = 0; i < EB_BAUKNOEPFE; i++) {
        const int16_t y = (int16_t)(EB_LEISTE_HOEHE + i * EB_BAUKNOPF_HOEHE);
        const uint16_t *bild = eb_symbol_werkzeug(i);
        const uint8_t aktiv = (uint8_t)(i == s->werkzeug);
        const uint8_t geht = (uint8_t)(i != EB_BAUKNOPF_RUECK || rueck);
        const uint8_t schmuck =
            eb_zeichne_schmuck(EB_SCHMUCK_KNOPF, 0, y, EB_BAUKNOPF_BREITE, EB_BAUKNOPF_HOEHE,
                               (uint16_t)(aktiv ? 2 : geht));
        uint8_t zx, zy;

        if (!schmuck) {
            eb_zeichne_flaeche(0, y, EB_BAUKNOPF_BREITE, EB_BAUKNOPF_HOEHE, EB_FARBE_TEXT);
            eb_zeichne_flaeche(0, y, EB_BAUKNOPF_BREITE - 1, EB_BAUKNOPF_HOEHE - 1,
                               aktiv ? EB_FARBE_WEISS : geht ? EB_FARBE_PAPIER : EB_FARBE_LEISTE);
        }
        if (aktiv) {
            eb_zeichne_flaeche(0, y, 2, EB_BAUKNOPF_HOEHE - 1, EB_FARBE_DACH);
        }
        if (schmuck
            && eb_zeichne_schmuck(EB_SCHMUCK_WERKZEUG, 3, (int16_t)(y + 2), EB_WERKZEUGBILD_SEITE,
                                  EB_WERKZEUGBILD_SEITE, (uint16_t)(i | (geht ? 0 : 256)))) {
            continue;
        }
        for (zy = 0; zy < EB_WERKZEUGBILD_SEITE; zy++) {
            uint8_t lang = 0;

            /* Punkte nebeneinander auf einmal, einzeln dauert es auf dem 68000 */
            for (zx = 0; zx <= EB_WERKZEUGBILD_SEITE; zx++) {
                if (zx < EB_WERKZEUGBILD_SEITE
                    && ((bild[zy] >> (EB_WERKZEUGBILD_SEITE - 1 - zx)) & 1) != 0) {
                    lang++;
                } else if (lang > 0) {
                    eb_zeichne_flaeche((int16_t)(3 + zx - lang), (int16_t)(y + 2 + zy), lang, 1,
                                       geht ? EB_FARBE_TEXT : EB_FARBE_GRAU);
                    lang = 0;
                }
            }
        }
    }
}

/* Beim Bahnhof steht dabei, welche Stadt er bedient */
static void preis_schreiben(const eb_spiel *s, uint8_t *ziel, uint16_t groesse)
{
    const uint8_t *werte[2];
    uint8_t zahl[16];
    uint16_t nummer = eb_text_mehrzahl(TXT_TALER_EINS, s->plan.kosten);

    eb_text_zahl(&s->texte, s->plan.kosten, zahl, sizeof(zahl));
    werte[0] = zahl;
    werte[1] = zahl;
    if (s->plan.ergebnis != EB_OK) {
        nummer = (uint16_t)(TXT_GRUND_01 + s->plan.ergebnis - 1);
        if (s->plan.ergebnis == EB_NOCH_NICHT) {
            eb_text_nummer(s->welt->daten->telegraf_ab, zahl, sizeof(zahl));
        }
    } else if (s->werkzeug == EB_WERKZEUG_BAHNHOF) {
        const uint8_t stadt = eb_stadt_nahe(s->welt, eb_karte_feld(s->ziel.x, s->ziel.y));

        nummer = TXT_OHNE_STADT;
        if (stadt != EB_KEINE_STADT) {
            nummer = TXT_FUER_STADT;
            werte[0] = eb_spiel_stadtname(s, stadt);
        }
    }
    eb_text_einsetzen(eb_text(&s->texte, nummer), werte, 2, ziel, groesse);
}

void eb_spiel_preisschild(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;
    const uint8_t geht = (uint8_t)(s->plan.ergebnis == EB_OK);
    uint8_t zeile[60];
    int16_t x, y, breite;

    if (s->plan.anzahl == 0 && geht) {
        return;
    }
    preis_schreiben(s, zeile, sizeof(zeile));
    breite = (int16_t)(eb_text_breite(zeile) + 7);
    x = (int16_t)(a->maus_x + 14);
    y = (int16_t)(a->maus_y + 14);
    if (x + breite > a->breite) {
        x = (int16_t)(a->breite - breite);
    }
    if (y + 13 > a->hoehe - EB_LEISTE_HOEHE) {
        y = (int16_t)(a->maus_y - 18);
    }
    eb_schild(x, y, breite, 13, geht ? EB_FARBE_TEXT : EB_FARBE_DACH);
    eb_zeichne_text((int16_t)(x + 4), (int16_t)(y + 2), zeile,
                    geht ? EB_FARBE_TEXT : EB_FARBE_DACH);
}
