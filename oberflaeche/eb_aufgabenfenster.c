#include "eb_aufgabenfenster.h"

#include "eb_boersenfenster.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_rangfenster.h"
#include "eb_szenario.h"

#define RAND 5
#define RECHTS (EB_FENSTER_BREITE - RAND)
#define LISTE_Y 28
#define ZEILE 10
#define S_TEXT 17
#define S_STAND 254 /* rechte Ränder der Spalten */
#define S_PUNKTE (RECHTS - 2)
#define FUSS_Y 153
#define NOTEN 4

uint8_t eb_aufgaben_vorhanden(const eb_spiel *s)
{
    return (uint8_t)(s->welt->szenario == s->firma + 1);
}

void eb_etappe_oeffnen(eb_spiel *s)
{
    s->fenster = EB_FENSTER_ETAPPE;
    s->etappe_faellig = 0;
    s->baut = 0;
    s->ansicht.zieht = 0;
}

void eb_etappe_schliessen(eb_spiel *s)
{
    if (s->ziel_faellig) {
        eb_ziel_oeffnen(s);
        return;
    }
    s->fenster = s->fenster_davor;
    eb_fenster_pruefen(s);
}

static void knoepfe_sammeln(eb_knopfliste *l)
{
    l->anzahl = 0;
    (void)eb_knopf_neu(l, 189, FUSS_Y - 3, 106, TXT_WEITERSPIELEN, 1, 0);
}

void eb_aufgabenfenster_klick(eb_spiel *s)
{
    eb_knopfliste l;

    if (s->fenster == EB_FENSTER_AUFGABEN) {
        (void)eb_boersenreiter_klick(s);
        return;
    }
    knoepfe_sammeln(&l);
    if (eb_knopf_klick(s, &l) != 0) {
        eb_etappe_schliessen(s);
    }
}

/* --- Zeichnen --- */

static void zwei_zahlen(const eb_spiel *s, uint16_t text, int32_t eins, int32_t zwei,
                        uint8_t *ziel, uint16_t groesse)
{
    const uint8_t *werte[2];
    uint8_t a[16];
    uint8_t c[16];

    eb_text_zahl(&s->texte, eins, a, sizeof(a));
    eb_text_zahl(&s->texte, zwei, c, sizeof(c));
    werte[0] = a;
    werte[1] = c;
    eb_text_einsetzen(eb_text(&s->texte, text), werte, 2, ziel, groesse);
}

void eb_aufgabe_text(const eb_spiel *s, uint8_t aufgabe, uint8_t *ziel, uint16_t groesse)
{
    const eb_aufgabe *a = &s->welt->daten->szenario->aufgaben[aufgabe];
    const uint16_t text = (uint16_t)(TXT_AUFGABE_0 + a->art);

    if (a->art == EB_AUFGABE_VERBINDEN) {
        const uint8_t *werte[2];

        werte[0] = eb_spiel_stadtname(s, a->von);
        werte[1] = eb_spiel_stadtname(s, a->nach);
        eb_text_einsetzen(eb_text(&s->texte, text), werte, 2, ziel, groesse);
    } else {
        zwei_zahlen(s, text, a->ziel, a->ziel, ziel, groesse);
    }
}

/* Kästchen: leer = offen, grün = erledigt, rot = verpasst */
static void kaestchen(const eb_blatt *b, int16_t y, uint8_t zustand)
{
    eb_blatt_flaeche(b, RAND, y, 7, 7, EB_FARBE_TEXT);
    eb_blatt_flaeche(b, RAND + 1, (int16_t)(y + 1), 5, 5,
                     zustand == EB_AUFGABE_ERLEDIGT   ? EB_FARBE_LAUB
                     : zustand == EB_AUFGABE_VERPASST ? EB_FARBE_DACH
                                                      : EB_FARBE_WEISS);
}

static void aufgabe_zeichnen(const eb_blatt *b, int16_t y, uint8_t nummer)
{
    eb_welt *w = b->s->welt;
    const eb_aufgabe *a = &w->daten->szenario->aufgaben[nummer];
    const uint8_t zustand = w->aufgaben[nummer];
    const uint8_t farbe = zustand == EB_AUFGABE_VERPASST ? EB_FARBE_GRAU : EB_FARBE_TEXT;
    uint8_t t[80];

    kaestchen(b, y, zustand);
    eb_aufgabe_text(b->s, nummer, t, sizeof(t));
    eb_blatt_text(b, S_TEXT, y, t, farbe);
    if (zustand == EB_AUFGABE_VERPASST) {
        eb_blatt_rechts(b, S_STAND, y, eb_blatt_txt(b, TXT_AUFGABE_VERPASST), farbe);
    } else if (zustand == EB_AUFGABE_OFFEN && a->art == EB_AUFGABE_WERT) {
        eb_blatt_zahl(b, S_STAND, y, eb_szenario_stand(w, nummer), farbe);
    } else if (zustand == EB_AUFGABE_OFFEN
               && (a->art == EB_AUFGABE_STAEDTE || a->art == EB_AUFGABE_TELEGRAF)) {
        zwei_zahlen(b->s, TXT_AUFGABE_STAND, eb_szenario_stand(w, nummer), a->ziel, t, sizeof(t));
        eb_blatt_rechts(b, S_STAND, y, t, farbe);
    }
    eb_blatt_zahl(b, S_PUNKTE, y, a->punkte, farbe);
}

static void liste_zeichnen(const eb_blatt *b)
{
    const eb_szenario *z = b->s->welt->daten->szenario;
    int16_t y = LISTE_Y;
    uint8_t etappe, i;

    eb_blatt_rechts(b, S_STAND, y, eb_blatt_txt(b, TXT_SPALTE_STAND), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_PUNKTE, y, eb_blatt_txt(b, TXT_SPALTE_PUNKTE), EB_FARBE_GRAU);
    for (etappe = 0; etappe < EB_ETAPPEN; etappe++) {
        const uint8_t *werte[2];
        uint8_t nummer[8];
        uint8_t jahr[8];
        uint8_t t[60];

        eb_text_nummer((uint16_t)(etappe + 1), nummer, sizeof(nummer));
        eb_text_nummer(z->ende[etappe], jahr, sizeof(jahr));
        werte[0] = nummer;
        werte[1] = jahr;
        eb_text_einsetzen(eb_blatt_txt(b, TXT_ETAPPE), werte, 2, t, sizeof(t));
        eb_blatt_text(b, RAND, y, t, EB_FARBE_GRAU);
        eb_blatt_flaeche(b, RAND, (int16_t)(y + 8), RECHTS - RAND, 1, EB_FARBE_GRAU);
        y = (int16_t)(y + ZEILE);
        for (i = 0; i < z->anzahl_aufgaben; i++) {
            if (z->aufgaben[i].etappe == etappe) {
                aufgabe_zeichnen(b, y, i);
                y = (int16_t)(y + ZEILE);
            }
        }
    }
}

/* 0 = bis 39 Prozent der Punkte, 3 = ab 90 */
static uint8_t note(uint16_t punkte, uint16_t alle)
{
    static const uint8_t ab[NOTEN] = {0, 40, 70, 90};
    const uint16_t prozent = (uint16_t)((uint32_t)punkte * 100 / alle);
    uint8_t n = NOTEN - 1;

    while (n > 0 && prozent < ab[n]) {
        n--;
    }
    return n;
}

void eb_aufgabenfenster_zeichnen(const eb_blatt *b)
{
    const eb_welt *w = b->s->welt;
    const uint16_t punkte = eb_szenario_punkte(w);
    const uint16_t alle = eb_szenario_punkte_alle(w->daten->szenario);
    const uint8_t zu_ende = (uint8_t)(w->datum.jahr >= eb_szenario_zieljahr(w));
    const uint8_t etappe = (uint8_t)(b->s->fenster == EB_FENSTER_ETAPPE);
    eb_knopfliste l;
    uint8_t t[80];

    eb_blatt_rahmen(b, EB_FENSTER_BREITE, EB_FENSTER_HOEHE,
                    eb_blatt_txt(b, etappe && zu_ende ? TXT_ZIEL_TITEL : TXT_AUFGABEN));
    zwei_zahlen(b->s, TXT_AUFGABEN_PUNKTE, punkte, alle, t, sizeof(t));
    eb_blatt_text(b, RAND, 17, t, zu_ende ? EB_FARBE_LAUB : EB_FARBE_TEXT);
    liste_zeichnen(b);
    eb_blatt_text(b, RAND, FUSS_Y,
                  eb_blatt_txt(b, zu_ende ? (uint16_t)(TXT_NOTE_0 + note(punkte, alle))
                                  : w->tick == 0 ? (uint16_t)TXT_AUFGABEN_START
                                                 : (uint16_t)TXT_AUFGABEN_FUSS),
                  EB_FARBE_TEXT);
    if (etappe) {
        knoepfe_sammeln(&l);
        eb_knoepfe_zeichnen(b, &l);
    } else {
        eb_boersenreiter_zeichnen(b);
    }
}
