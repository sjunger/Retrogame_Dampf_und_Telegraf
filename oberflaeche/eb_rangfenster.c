#include "eb_rangfenster.h"

#include "eb_bank.h"
#include "eb_boersenfenster.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_rang.h"
#include "eb_szenario.h"

#define RAND 5
#define RECHTS (EB_FENSTER_BREITE - RAND)
#define KOPF_Y 30
#define LISTE_Y 43
#define LISTE_ZEILE 12
#define S_NAME 32
#define S_WERT 175 /* rechte Ränder der Spalten */
#define S_GEWINN 250
#define S_ZUEGE (RECHTS - 2)
#define VERLAUF_Y 95
#define BILD_OBEN 106
#define BILD_UNTEN 138 /* Höhe der Nulllinie */
#define JAHRE_Y 141
#define FUSS_Y 153
#define WENIGSTENS_JAHRE 10 /* so breit ist die Kurve am Anfang */

/* --- Öffnen, schließen, anklicken --- */

void eb_ziel_oeffnen(eb_spiel *s)
{
    s->fenster = EB_FENSTER_ZIEL;
    s->ziel_faellig = 0;
    s->baut = 0;
    s->ansicht.zieht = 0;
}

void eb_ziel_schliessen(eb_spiel *s)
{
    s->fenster = s->fenster_davor;
    eb_fenster_pruefen(s);
}

static void knoepfe_sammeln(eb_knopfliste *l)
{
    l->anzahl = 0;
    (void)eb_knopf_neu(l, 189, FUSS_Y - 3, 106, TXT_WEITERSPIELEN, 1, 0);
}

void eb_ziel_klick(eb_spiel *s)
{
    eb_knopfliste l;

    knoepfe_sammeln(&l);
    if (eb_knopf_klick(s, &l) != 0) {
        eb_ziel_schliessen(s);
    }
}

void eb_rangfenster_klick(eb_spiel *s)
{
    (void)eb_boersenreiter_klick(s);
}

/* --- Zeichnen --- */

static const eb_firma *firma(const eb_blatt *b, uint8_t nummer)
{
    return &b->s->welt->firmen[nummer];
}

static const uint8_t *name(const eb_blatt *b, uint8_t nummer)
{
    return nummer == b->s->firma ? eb_blatt_txt(b, TXT_DEINE_FIRMA)
                                 : eb_spiel_firmenname(b->s, nummer);
}

/* Gibt es noch oder gab es einmal */
static uint8_t gegruendet(const eb_firma *f)
{
    return (uint8_t)(f->aktiv || f->uebernommen || f->minusjahre >= EB_PLEITE_JAHRE);
}

/* Setzt bis zu drei Werte ein */
static void satz(const eb_blatt *b, int16_t y, uint16_t text, const uint8_t *eins,
                 const uint8_t *zwei, const uint8_t *drei, uint8_t farbe)
{
    const uint8_t *werte[3];
    uint8_t t[100];

    werte[0] = eins;
    werte[1] = zwei;
    werte[2] = drei;
    eb_text_einsetzen(eb_blatt_txt(b, text), werte, 3, t, sizeof(t));
    eb_blatt_text(b, RAND, y, t, farbe);
}

static void zeile_zeichnen(const eb_blatt *b, int16_t y, uint8_t nummer)
{
    const eb_welt *w = b->s->welt;
    const eb_firma *f = firma(b, nummer);
    const int32_t gewinn = eb_bank_gewinn(f);
    uint8_t zuege = 0;
    uint8_t i;

    if (nummer == b->s->firma) {
        eb_blatt_flaeche(b, RAND, (int16_t)(y - 2), RECHTS - RAND, LISTE_ZEILE - 1,
                         EB_FARBE_LEISTE);
    }
    eb_blatt_flaeche(b, 20, y, 7, 7, EB_FARBE_FIRMA(nummer));
    eb_blatt_text(b, S_NAME, y, name(b, nummer), EB_FARBE_TEXT);
    if (!f->aktiv) {
        eb_blatt_rechts(b, S_WERT, y,
                        eb_blatt_txt(b, f->uebernommen ? TXT_FIRMA_UEBERNOMMEN : TXT_FIRMA_PLEITE),
                        EB_FARBE_GRAU);
        return;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege = (uint8_t)(zuege + (w->zuege[i].besitzer == nummer + 1));
    }
    eb_blatt_zahl(b, 15, y, eb_rang_platz(w, nummer), EB_FARBE_TEXT);
    eb_blatt_zahl(b, S_WERT, y, f->wert_neujahr,
                  f->wert_neujahr < 0 ? EB_FARBE_DACH : EB_FARBE_TEXT);
    eb_blatt_zahl(b, S_GEWINN, y, gewinn, gewinn < 0 ? EB_FARBE_DACH : EB_FARBE_TEXT);
    eb_blatt_zahl(b, S_ZUEGE, y, zuege, EB_FARBE_TEXT);
}

static void liste_zeichnen(const eb_blatt *b)
{
    int16_t y = LISTE_Y;
    uint8_t platz, i;

    eb_blatt_text(b, S_NAME, KOPF_Y, eb_blatt_txt(b, TXT_SPALTE_FIRMA), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_WERT, KOPF_Y, eb_blatt_txt(b, TXT_FIRMENWERT), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_GEWINN, KOPF_Y, eb_blatt_txt(b, TXT_SPALTE_GEWINN), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_ZUEGE, KOPF_Y, eb_blatt_txt(b, TXT_REITER_ZUEGE), EB_FARBE_GRAU);
    eb_blatt_flaeche(b, RAND, KOPF_Y + 9, RECHTS - RAND, 1, EB_FARBE_TEXT);
    /* Erst nach Plätzen, zuletzt alle, die es nicht mehr gibt */
    for (platz = 1; platz <= EB_MAX_FIRMEN + 1; platz++) {
        for (i = 0; i < EB_MAX_FIRMEN; i++) {
            const uint8_t ihrer = eb_rang_platz(b->s->welt, i);

            if (gegruendet(firma(b, i)) && (ihrer == 0 ? EB_MAX_FIRMEN + 1 : ihrer) == platz) {
                zeile_zeichnen(b, y, i);
                y = (int16_t)(y + LISTE_ZEILE);
            }
        }
    }
}

/* --- Kurven --- */

typedef struct {
    int32_t hoechster; /* 1000 Taler */
    uint8_t jahre;     /* mit Werten */
    uint8_t breite;    /* so viele Jahre passen in die Breite */
} masse;

static masse messen(const eb_welt *w)
{
    masse m;
    uint8_t i, k;

    m.hoechster = 1;
    m.jahre = eb_rang_jahre(w);
    m.breite = (uint8_t)((m.jahre > WENIGSTENS_JAHRE ? m.jahre : WENIGSTENS_JAHRE) - 1);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        for (k = 0; k < m.jahre; k++) {
            if (w->verlauf[i][k] > m.hoechster) {
                m.hoechster = w->verlauf[i][k];
            }
        }
    }
    return m;
}

/* Spalte im Bild für ein Jahr seit Beginn */
static int16_t spalte(const masse *m, uint8_t jahr)
{
    return (int16_t)(RAND + (int32_t)jahr * (RECHTS - RAND - 1) / m->breite);
}

static int16_t hoehe(const masse *m, int16_t wert)
{
    const int32_t positiv = wert > 0 ? wert : 0;

    return (int16_t)(BILD_UNTEN - positiv * (BILD_UNTEN - BILD_OBEN) / m->hoechster);
}

/* Endet, wenn es die Firma nicht mehr gibt */
static void kurve_zeichnen(const eb_blatt *b, const masse *m, uint8_t nummer)
{
    const int16_t *verlauf = b->s->welt->verlauf[nummer];
    uint8_t ende = m->jahre;
    uint8_t k;

    while (ende > 0 && !firma(b, nummer)->aktiv && verlauf[ende - 1] == 0) {
        ende--;
    }
    for (k = 1; k < ende; k++) {
        const int16_t x0 = spalte(m, (uint8_t)(k - 1));
        const int16_t x1 = spalte(m, k);
        const int16_t y0 = hoehe(m, verlauf[k - 1]);
        const int16_t y1 = hoehe(m, verlauf[k]);
        int16_t davor = y0;
        int16_t x;

        for (x = x0; x <= x1; x++) {
            const int16_t y = (int16_t)(y0 + (int32_t)(y1 - y0) * (x - x0) / (x1 - x0));
            const int16_t oben = y < davor ? y : davor;
            const int16_t unten = y < davor ? davor : y;

            eb_blatt_flaeche(b, x, oben, 1, (int16_t)(unten - oben + 1), EB_FARBE_FIRMA(nummer));
            davor = y;
        }
    }
}

static void verlauf_zeichnen(const eb_blatt *b)
{
    const eb_welt *w = b->s->welt;
    const eb_spieldaten *d = w->daten;
    const uint16_t ziel = eb_szenario_zieljahr(w);
    const masse m = messen(w);
    const uint8_t *werte[1];
    uint8_t zahl[16];
    uint8_t t[60];
    uint8_t i;

    eb_text_nummer(d->startjahr, zahl, sizeof(zahl));
    satz(b, VERLAUF_Y, TXT_RANG_VERLAUF, zahl, zahl, zahl, EB_FARBE_GRAU);
    eb_blatt_text(b, RAND, JAHRE_Y, zahl, EB_FARBE_GRAU);
    eb_text_zahl(&b->s->texte, m.hoechster * 1000, zahl, sizeof(zahl));
    werte[0] = zahl;
    eb_text_einsetzen(eb_blatt_txt(b, TXT_RANG_SKALA), werte, 1, t, sizeof(t));
    eb_blatt_rechts(b, RECHTS, VERLAUF_Y, t, EB_FARBE_GRAU);
    eb_text_nummer((uint16_t)(d->startjahr + m.breite), zahl, sizeof(zahl));
    eb_blatt_rechts(b, RECHTS, JAHRE_Y, zahl, EB_FARBE_GRAU);

    if (ziel - d->startjahr <= m.breite) {
        eb_blatt_flaeche(b, spalte(&m, (uint8_t)(ziel - d->startjahr)), BILD_OBEN, 1,
                         BILD_UNTEN - BILD_OBEN, EB_FARBE_GRAU);
    }
    eb_blatt_flaeche(b, RAND, BILD_UNTEN + 1, RECHTS - RAND, 1, EB_FARBE_TEXT);
    /* Die eigene zuletzt, damit sie oben liegt */
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (i != b->s->firma && gegruendet(firma(b, i))) {
            kurve_zeichnen(b, &m, i);
        }
    }
    kurve_zeichnen(b, &m, b->s->firma);
}

/* --- Beide Fenster --- */

/* Firmen, die am Zieltag dabei waren */
static uint8_t am_ziel(const eb_welt *w)
{
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        anzahl = (uint8_t)(anzahl + (w->firmen[i].platz != 0));
    }
    return anzahl;
}

static void auswertung_zeichnen(const eb_blatt *b)
{
    const eb_welt *w = b->s->welt;
    const eb_firma *f = firma(b, b->s->firma);
    uint8_t gegner = 0;
    uint8_t erster = 0;
    uint8_t eins[16];
    uint8_t zwei[8];
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        gegner = (uint8_t)(gegner + (i != b->s->firma && gegruendet(firma(b, i))));
        if (firma(b, i)->platz == 1) {
            erster = i;
        }
    }
    if (gegner == 0) {
        eb_text_zahl(&b->s->texte, f->wert_neujahr, eins, sizeof(eins));
        satz(b, 17, TXT_ZIEL_ALLEIN, eins, eins, eins, EB_FARBE_TEXT);
    } else if (f->platz == 1) {
        eb_blatt_text(b, RAND, 17, eb_blatt_txt(b, TXT_ZIEL_SIEG), EB_FARBE_LAUB);
    } else {
        eb_text_nummer(f->platz, eins, sizeof(eins));
        eb_text_nummer(am_ziel(w), zwei, sizeof(zwei));
        satz(b, 17, TXT_ZIEL_PLATZ, eins, zwei, name(b, erster), EB_FARBE_DACH);
    }
}

static void fuss_zeichnen(const eb_blatt *b)
{
    const uint8_t platz = firma(b, b->s->firma)->platz;
    uint8_t jahr[8];
    uint8_t eins[8];
    uint8_t zwei[8];

    eb_text_nummer(eb_szenario_zieljahr(b->s->welt), jahr, sizeof(jahr));
    if (platz == 0) {
        satz(b, FUSS_Y, TXT_RANG_ZIEL, jahr, jahr, jahr, EB_FARBE_TEXT);
        return;
    }
    eb_text_nummer(platz, eins, sizeof(eins));
    eb_text_nummer(am_ziel(b->s->welt), zwei, sizeof(zwei));
    satz(b, FUSS_Y, TXT_RANG_ERREICHT, jahr, eins, zwei,
         platz == 1 ? EB_FARBE_LAUB : EB_FARBE_TEXT);
}

void eb_rangfenster_zeichnen(const eb_blatt *b)
{
    const uint8_t ziel = (uint8_t)(b->s->fenster == EB_FENSTER_ZIEL);
    eb_knopfliste l;
    uint8_t jahr[8];

    eb_blatt_rahmen(b, EB_FENSTER_BREITE, EB_FENSTER_HOEHE,
                    eb_blatt_txt(b, ziel ? TXT_ZIEL_TITEL : TXT_RANG));
    if (ziel) {
        auswertung_zeichnen(b);
    } else {
        eb_text_nummer(b->s->welt->datum.jahr, jahr, sizeof(jahr));
        satz(b, 17, TXT_RANG_STAND, jahr, jahr, jahr, EB_FARBE_TEXT);
    }
    liste_zeichnen(b);
    verlauf_zeichnen(b);
    if (ziel) {
        eb_blatt_text(b, RAND, FUSS_Y, eb_blatt_txt(b, TXT_ZIEL_WEITER), EB_FARBE_TEXT);
        knoepfe_sammeln(&l);
        eb_knoepfe_zeichnen(b, &l);
    } else {
        fuss_zeichnen(b);
        eb_boersenreiter_zeichnen(b);
    }
}
