#include "eb_zeitung.h"

#include "eb_aufgabenfenster.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_menue.h"
#include "eb_rang.h"
#include "eb_rangfenster.h"
#include "eb_szenario.h"
#include "eb_zeichnen.h"
#include "eb_zugfenster.h"

#define RAND 5
#define ZEILE 10
#define TABELLE_Y 48
#define TABELLE_RECHTS 160
#define SPALTE_X 176 /* rechte Spalte */
#define UNTEN_Y 150
#define KLEINES_BILD_Y 96
#define KLEINES_BILD_HOEHE 40

static const eb_firma *firma(const eb_spiel *s)
{
    return &s->welt->firmen[s->firma];
}

/* Alles, was die Kasse verändert hat */
static int32_t summe(const int32_t *posten)
{
    int32_t wert = 0;
    uint8_t i;

    for (i = 0; i < EB_POSTEN; i++) {
        wert += posten[i];
    }
    return wert;
}

/* Geliehenes und der Handel mit Aktien sind kein Gewinn */
static int32_t ergebnis(const eb_firma *f)
{
    return summe(f->letztes_jahr) - f->letztes_jahr[EB_POSTEN_ANLEIHEN]
           - f->letztes_jahr[EB_POSTEN_AKTIEN];
}

uint8_t eb_zeitung_pleite(const eb_spiel *s)
{
    return (uint8_t)(firma(s)->minusjahre >= EB_PLEITE_JAHRE || firma(s)->uebernommen);
}

uint8_t eb_zeitung_vorhanden(const eb_spiel *s)
{
    return (uint8_t)(s->welt->datum.jahr > s->welt->daten->startjahr);
}

uint8_t eb_zeitung_lohnt(const eb_spiel *s)
{
    uint8_t i;

    for (i = 0; i < EB_POSTEN; i++) {
        if (firma(s)->letztes_jahr[i] != 0) {
            return 1;
        }
    }
    return firma(s)->minusjahre;
}

void eb_zeitung_oeffnen(eb_spiel *s)
{
    s->fenster_davor = s->fenster;
    s->fenster = EB_FENSTER_ZEITUNG;
    s->zeitung_faellig = 0;
    eb_klang(s, EB_KLANG_ZEITUNG);
    s->baut = 0;
    s->ansicht.zieht = 0;
}

void eb_zeitung_schliessen(eb_spiel *s)
{
    if (eb_zeitung_pleite(s)) {
        eb_menue_start(s);
        return;
    }
    if (s->etappe_faellig) {
        eb_etappe_oeffnen(s);
        return;
    }
    if (s->ziel_faellig) {
        eb_ziel_oeffnen(s);
        return;
    }
    s->fenster = s->fenster_davor;
    eb_fenster_pruefen(s);
}

static void knoepfe_sammeln(const eb_spiel *s, eb_knopfliste *l)
{
    l->anzahl = 0;
    (void)eb_knopf_neu(l, 201, UNTEN_Y, 94, eb_zeitung_pleite(s) ? TXT_ZUM_MENUE : TXT_WEITER, 1, 0);
}

void eb_zeitung_klick(eb_spiel *s)
{
    eb_knopfliste l;

    knoepfe_sammeln(s, &l);
    if (eb_knopf_klick(s, &l) != 0) {
        eb_zeitung_schliessen(s);
    }
}

/* --- Zeichnen --- */

/* Was die eigene Firma bedroht, steht vor dem, was in der Welt geschah */
static uint16_t schlagzeile(const eb_welt *w, const eb_firma *f)
{
    const uint8_t ereignis = eb_szenario_ereignis(w);
    const int32_t gesamt = ergebnis(f);
    /* Was der Betrieb ohne Bauen und Kaufen gebracht hat */
    const int32_t betrieb =
        gesamt - f->letztes_jahr[EB_POSTEN_BAU] - f->letztes_jahr[EB_POSTEN_FAHRZEUGE];

    if (f->uebernommen) {
        return TXT_ZEILE_UEBERNOMMEN;
    }
    if (f->minusjahre >= EB_PLEITE_JAHRE) {
        return TXT_ZEILE_PLEITE;
    }
    if (f->minusjahre > 0) {
        return TXT_ZEILE_WARNUNG;
    }
    if (ereignis != EB_KEIN_EREIGNIS) {
        return eb_texte_ereignisse[ereignis];
    }
    if (gesamt >= 0) {
        return TXT_ZEILE_GEWINN;
    }
    return betrieb >= 0 ? TXT_ZEILE_BAU : TXT_ZEILE_VERLUST;
}

static void jahr_text(const eb_blatt *b, uint16_t text, uint16_t jahr, uint8_t *ziel,
                      uint16_t groesse)
{
    const uint8_t *werte[1];
    uint8_t zahl[8];

    eb_text_nummer(jahr, zahl, sizeof(zahl));
    werte[0] = zahl;
    eb_text_einsetzen(eb_blatt_txt(b, text), werte, 1, ziel, groesse);
}

static void kopf_zeichnen(const eb_blatt *b)
{
    const uint8_t *zeile = eb_blatt_txt(b, schlagzeile(b->s->welt, firma(b->s)));
    const int16_t x = (int16_t)((EB_FENSTER_BREITE - (int16_t)eb_text_breite(zeile)) / 2);
    uint8_t t[60];

    jahr_text(b, TXT_ZEITUNG_DATUM, b->s->welt->datum.jahr, t, sizeof(t));
    eb_blatt_text(b, RAND, 16, t, EB_FARBE_GRAU);
    jahr_text(b, TXT_ABSCHLUSS, (uint16_t)(b->s->welt->datum.jahr - 1), t, sizeof(t));
    eb_blatt_rechts(b, EB_FENSTER_BREITE - RAND, 16, t, EB_FARBE_GRAU);
    eb_blatt_flaeche(b, RAND, 26, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
    eb_blatt_text(b, x, 31, zeile, 
                  firma(b->s)->minusjahre > 0 || firma(b->s)->uebernommen ? EB_FARBE_DACH
                                                                          : EB_FARBE_TEXT);
    eb_blatt_flaeche(b, RAND, 42, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
}

static void betrag_zeile(const eb_blatt *b, int16_t y, uint16_t text, int32_t wert)
{
    eb_blatt_text(b, RAND, y, eb_blatt_txt(b, text), EB_FARBE_TEXT);
    eb_blatt_zahl(b, TABELLE_RECHTS, y, wert, wert < 0 ? EB_FARBE_DACH : EB_FARBE_TEXT);
}

static void tabelle_zeichnen(const eb_blatt *b)
{
    const eb_firma *f = firma(b->s);
    int16_t y = TABELLE_Y;
    uint8_t i;

    for (i = 0; i < EB_POSTEN_ANLEIHEN; i++, y = (int16_t)(y + ZEILE)) {
        betrag_zeile(b, y, (uint16_t)(TXT_POSTEN_0 + i), f->letztes_jahr[i] + (i == EB_POSTEN_ZINSEN ? f->letztes_jahr[EB_POSTEN_DIVIDENDEN] : 0));
    }
    eb_blatt_flaeche(b, RAND, y, TABELLE_RECHTS - RAND, 1, EB_FARBE_TEXT);
    betrag_zeile(b, (int16_t)(y + 3), TXT_ERGEBNIS, ergebnis(f));
    betrag_zeile(b, (int16_t)(y + 3 + ZEILE), TXT_ANLEIHEN_AKTIEN,
                 f->letztes_jahr[EB_POSTEN_ANLEIHEN] + f->letztes_jahr[EB_POSTEN_AKTIEN]);
    /* Kasse am Jahresende, auch wenn die Zeitung später noch einmal gelesen wird */
    betrag_zeile(b, (int16_t)(y + 3 + 2 * ZEILE), TXT_KASSE_JAHRESENDE,
                 f->kasse - summe(f->dieses_jahr));
}

static int16_t zug_zeile(const eb_blatt *b, int16_t y, uint16_t text, uint8_t zug)
{
    const int32_t gewinn = b->s->welt->zuege[zug].gewinn_vorjahr;
    const uint8_t *werte[1];
    uint8_t zahl[8];
    uint8_t t[40];

    eb_text_nummer((uint16_t)(zug + 1), zahl, sizeof(zahl));
    werte[0] = zahl;
    eb_text_einsetzen(eb_blatt_txt(b, TXT_ZUG_NUMMER), werte, 1, t, sizeof(t));
    eb_blatt_text(b, SPALTE_X, y, eb_blatt_txt(b, text), EB_FARBE_GRAU);
    eb_blatt_text(b, SPALTE_X, (int16_t)(y + ZEILE), t, EB_FARBE_TEXT);
    eb_blatt_zahl(b, EB_FENSTER_BREITE - RAND, (int16_t)(y + ZEILE), gewinn,
                  gewinn < 0 ? EB_FARBE_DACH : EB_FARBE_TEXT);
    return (int16_t)(y + 2 * ZEILE + 4);
}

/* Bild zur Schlagzeile: zuerst eine neue Lok, dann schlechte Nachrichten */
static uint16_t motiv(const eb_spiel *s)
{
    const eb_welt *w = s->welt;
    const uint16_t zeile = schlagzeile(w, firma(s));
    uint8_t i;

    if (firma(s)->minusjahre > 0 || firma(s)->uebernommen) {
        return EB_DRUCK_KRISE;
    }
    for (i = 0; i < w->daten->anzahl_lokarten; i++) {
        if (w->daten->lokarten[i].ab_jahr == w->datum.jahr) {
            return i;
        }
    }
    if (w->konjunktur < EB_KONJUNKTUR_NORMAL || zeile == TXT_ZEILE_VERLUST) {
        return EB_DRUCK_KRISE;
    }
    return zeile == TXT_ZEILE_BAU ? EB_DRUCK_BAU : EB_DRUCK_FAHRT;
}

/* Warnungen stehen über die ganze Breite, dann bleibt es beim Text */
static uint8_t mit_kleinem_bild(const eb_blatt *b)
{
    return (uint8_t)(!eb_fenster_mit_bild(b->s) && firma(b->s)->minusjahre == 0
                     && !firma(b->s)->uebernommen);
}

/* Kleines Bild in der rechten Spalte, wenn neben der Seite kein Platz für ein großes
   ist. Eine neue Lok steht mit Namen darin. Ergebnis 0 = kein Bild */
static uint8_t kleines_bild(const eb_blatt *b, int16_t y, uint8_t lok)
{
    const uint8_t *name;

    if (!mit_kleinem_bild(b) || y > KLEINES_BILD_Y
        || !eb_zeichne_schmuck(EB_SCHMUCK_DRUCK, (int16_t)(b->x + SPALTE_X),
                               (int16_t)(b->y + KLEINES_BILD_Y),
                               EB_FENSTER_BREITE - RAND - SPALTE_X, KLEINES_BILD_HOEHE,
                               motiv(b->s))) {
        return 0;
    }
    if (lok != EB_KEINE_LOK) {
        name = eb_blatt_txt(b, eb_texte_loks[lok]);
        eb_blatt_flaeche(b, SPALTE_X + 1, KLEINES_BILD_Y + 1, (int16_t)(eb_text_breite(name) + 5), 10,
                         EB_FARBE_PAPIER);
        eb_blatt_text(b, SPALTE_X + 3, KLEINES_BILD_Y + 2, name, EB_FARBE_TEXT);
    }
    return 1;
}

static void spalte_zeichnen(const eb_blatt *b)
{
    const eb_welt *w = b->s->welt;
    uint8_t bester = EB_MAX_ZUEGE;
    uint8_t schlechtester = EB_MAX_ZUEGE;
    uint8_t anzahl = 0;
    uint8_t neue = EB_KEINE_LOK;
    int16_t y = TABELLE_Y;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        /* Erst im neuen Jahr gekaufte Züge haben noch keinen Abschluss */
        if (w->zuege[i].besitzer != b->s->firma + 1 || w->zuege[i].kaufjahr >= w->datum.jahr) {
            continue;
        }
        if (anzahl == 0 || w->zuege[i].gewinn_vorjahr > w->zuege[bester].gewinn_vorjahr) {
            bester = i;
        }
        if (anzahl == 0 || w->zuege[i].gewinn_vorjahr < w->zuege[schlechtester].gewinn_vorjahr) {
            schlechtester = i;
        }
        anzahl++;
    }
    eb_blatt_flaeche(b, SPALTE_X - 8, TABELLE_Y, 1, 90, EB_FARBE_GRAU);
    if (anzahl > 0) {
        y = zug_zeile(b, y, TXT_BESTER_ZUG, bester);
    }
    if (bester != schlechtester) {
        y = zug_zeile(b, y, TXT_SCHLECHTESTER_ZUG, schlechtester);
    }
    anzahl = 0;
    for (i = 0; i < w->daten->anzahl_lokarten; i++) {
        if (w->daten->lokarten[i].ab_jahr == w->datum.jahr) {
            neue = anzahl == 0 ? i : neue;
            anzahl++;
        }
    }
    if (anzahl < 2 && kleines_bild(b, y, neue)) {
        return;
    }
    anzahl = 0;
    for (i = 0; i < w->daten->anzahl_lokarten; i++) {
        if (w->daten->lokarten[i].ab_jahr != w->datum.jahr || anzahl == 2) {
            continue; /* mehr als zwei passen nicht */
        }
        if (anzahl == 0) {
            eb_blatt_text(b, SPALTE_X, y, eb_blatt_txt(b, TXT_NEUE_LOK), EB_FARBE_GRAU);
        }
        anzahl++;
        eb_blatt_text(b, SPALTE_X, (int16_t)(y + anzahl * ZEILE),
                      eb_blatt_txt(b, eb_texte_loks[i]), EB_FARBE_TEXT);
    }
}

/* Mit Gegnern: der Platz in der Rangliste */
static void platz_zeichnen(const eb_blatt *b)
{
    const uint8_t *werte[2];
    uint8_t platz[8];
    uint8_t anzahl[8];
    uint8_t t[60];

    if (eb_rang_anzahl(b->s->welt) < 2) {
        return;
    }
    eb_text_nummer(eb_rang_platz(b->s->welt, b->s->firma), platz, sizeof(platz));
    eb_text_nummer(eb_rang_anzahl(b->s->welt), anzahl, sizeof(anzahl));
    werte[0] = platz;
    werte[1] = anzahl;
    eb_text_einsetzen(eb_blatt_txt(b, TXT_ZEITUNG_PLATZ), werte, 2, t, sizeof(t));
    eb_blatt_text(b, RAND, 141, t, EB_FARBE_TEXT);
}

/* Firmenwert zu Neujahr, wie ihn auch die Bank nennt */
static void wert_zeichnen(const eb_blatt *b)
{
    const uint8_t *werte[1];
    uint8_t zahl[16];
    uint8_t t[60];

    platz_zeichnen(b);
    eb_text_zahl(&b->s->texte, firma(b->s)->wert_neujahr, zahl, sizeof(zahl));
    werte[0] = zahl;
    eb_text_einsetzen(eb_blatt_txt(b, TXT_ZEITUNG_WERT), werte, 1, t, sizeof(t));
    eb_blatt_text(b, RAND, UNTEN_Y + 2, t, EB_FARBE_TEXT);
}

static void lage_zeichnen(const eb_blatt *b)
{
    const uint8_t stufe = b->s->welt->konjunktur;
    const uint8_t *werte[1];
    uint8_t t[60];

    werte[0] = eb_blatt_txt(b, (uint16_t)(TXT_KONJUNKTUR_0 + stufe));
    eb_text_einsetzen(eb_blatt_txt(b, TXT_LAGE), werte, 1, t, sizeof(t));
    eb_blatt_text(b, SPALTE_X, mit_kleinem_bild(b) ? 139 : 130, t,
                  stufe < EB_KONJUNKTUR_NORMAL ? EB_FARBE_DACH : EB_FARBE_TEXT);
}

/* Eine ganze Seite mit großem Titel und Bild. Ergebnis 0 = dafür fehlt der Platz */
static uint8_t seite_zeichnen(const eb_blatt *b)
{
    int16_t i;

    if (!eb_fenster_mit_bild(b->s)
        || !eb_zeichne_schmuck(EB_SCHMUCK_ZEITUNG, (int16_t)(b->x - 6),
                               (int16_t)(b->y - EB_ZEITUNG_OBEN), EB_FENSTER_BREITE + 12,
                               EB_FENSTER_HOEHE + EB_ZEITUNG_OBEN + EB_ZEITUNG_UNTEN, 0)) {
        return 0;
    }
    eb_blatt_text_gross(b, EB_FENSTER_BREITE / 2, 19 - EB_ZEITUNG_OBEN, eb_blatt_txt(b, TXT_ZEITUNG),
                        EB_FARBE_TEXT);
    for (i = -EB_ZEITUNG_OBEN + 6; i <= 9; i = (int16_t)(i + 43)) { /* doppelte Linien */
        eb_blatt_flaeche(b, RAND, i, EB_FENSTER_BREITE - 2 * RAND, 2, EB_FARBE_TEXT);
        eb_blatt_flaeche(b, RAND, (int16_t)(i + 3), EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
    }
    (void)eb_zeichne_schmuck(EB_SCHMUCK_DRUCK, (int16_t)(b->x + RAND),
                             (int16_t)(b->y + EB_FENSTER_HOEHE + 3), EB_FENSTER_BREITE - 2 * RAND,
                             EB_ZEITUNG_UNTEN - 10, motiv(b->s));
    return 1;
}

void eb_zeitung_zeichnen(const eb_blatt *b)
{
    const uint8_t minus = firma(b->s)->minusjahre;
    eb_knopfliste l;

    if (!seite_zeichnen(b)) {
        eb_blatt_rahmen(b, EB_FENSTER_BREITE, EB_FENSTER_HOEHE, eb_blatt_txt(b, TXT_ZEITUNG));
    }
    kopf_zeichnen(b);
    tabelle_zeichnen(b);
    spalte_zeichnen(b);
    lage_zeichnen(b);
    if (firma(b->s)->uebernommen) {
        const uint8_t *werte[1];
        uint8_t t[80];

        werte[0] = eb_spiel_firmenname(b->s, (uint8_t)(firma(b->s)->uebernommen - 1));
        eb_text_einsetzen(eb_blatt_txt(b, TXT_UEBERNOMMEN), werte, 1, t, sizeof(t));
        eb_blatt_text(b, RAND, 141, t, EB_FARBE_DACH);
        eb_blatt_text(b, RAND, UNTEN_Y + 2, eb_blatt_txt(b, TXT_PLEITE_2), EB_FARBE_DACH);
    } else if (minus > 0) {
        const uint8_t pleite = (uint8_t)(minus >= EB_PLEITE_JAHRE);

        eb_blatt_text(b, RAND, 141, eb_blatt_txt(b, pleite ? TXT_PLEITE_1 : TXT_WARNUNG_1),
                      EB_FARBE_DACH);
        eb_blatt_text(b, RAND, UNTEN_Y + 2,
                      eb_blatt_txt(b, pleite ? TXT_PLEITE_2 : TXT_WARNUNG_2), EB_FARBE_DACH);
    } else {
        wert_zeichnen(b);
    }
    knoepfe_sammeln(b->s, &l);
    eb_knoepfe_zeichnen(b, &l);
}
