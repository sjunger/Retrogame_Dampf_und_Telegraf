#include "eb_bankfenster.h"

#include "eb_bank.h"
#include "eb_boersenfenster.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_klang.h"

#define RAND 5
#define ZEILE 10
#define KOPF_Y 45
#define LINKS_RECHTS 145 /* rechter Rand der linken Spalte */
#define SPALTE_X 158     /* linker Rand der rechten Spalte */
#define RECHTS (EB_FENSTER_BREITE - RAND)
#define LISTE_Y 58
#define LISTE_ZEILE 14
#define UNTEN_Y 150
#define KNOPF_BREITE 50
#define KNOPF_X (RECHTS - KNOPF_BREITE)

#define A_LEIHEN 1
#define A_TILGEN 2

/* Anleihen mit gleichem Zins stehen in einer Zeile. Es gibt nur so viele
   Zinssätze wie Stufen der Konjunktur. Der höchste steht oben. */
typedef struct {
    uint8_t zins;
    uint8_t anzahl;
    uint8_t erste; /* Stelle in der Liste der Firma */
} posten;

static const eb_firma *firma(const eb_spiel *s)
{
    return &s->welt->firmen[s->firma];
}

static uint8_t sammeln(const eb_firma *f, posten *liste)
{
    uint8_t anzahl = 0;
    uint8_t grenze = 255; /* nur noch Zinssätze darunter */

    while (anzahl < EB_KONJUNKTUR_STUFEN) {
        posten *p = &liste[anzahl];
        uint8_t i;

        p->zins = 0;
        p->anzahl = 0;
        p->erste = 0;
        for (i = 0; i < f->anzahl_anleihen; i++) {
            const uint8_t zins = f->anleihen[i];

            if (zins < grenze && zins > p->zins) {
                p->zins = zins;
                p->anzahl = 0;
                p->erste = i;
            }
            p->anzahl = (uint8_t)(p->anzahl + (zins == p->zins));
        }
        if (p->zins == 0) {
            break;
        }
        grenze = p->zins;
        anzahl++;
    }
    return anzahl;
}

static void knoepfe_sammeln(const eb_spiel *s, eb_knopfliste *l)
{
    posten liste[EB_KONJUNKTUR_STUFEN];
    const uint8_t anzahl = sammeln(firma(s), liste);
    uint8_t i;

    l->anzahl = 0;
    for (i = 0; i < anzahl; i++) {
        eb_knopf_neu(l, KNOPF_X, (int16_t)(LISTE_Y + i * LISTE_ZEILE), KNOPF_BREITE, TXT_TILGEN,
                     A_TILGEN, liste[i].erste)
            ->geht = (uint8_t)(firma(s)->kasse >= (int32_t)s->welt->daten->anleihe);
    }
    eb_knopf_neu(l, KNOPF_X, UNTEN_Y, KNOPF_BREITE, TXT_LEIHEN, A_LEIHEN, 0)->geht =
        (uint8_t)(eb_bank_noch_moeglich(s->welt, s->firma) > 0);
}

void eb_bankfenster_klick(eb_spiel *s)
{
    eb_knopfliste l;
    const eb_knopf *k;
    eb_befehl b = {0};

    if (eb_boersenreiter_klick(s)) {
        return;
    }
    knoepfe_sammeln(s, &l);
    k = eb_knopf_klick(s, &l);
    if (k == 0 || !k->geht) {
        return;
    }
    b.tick = s->welt->tick;
    b.firma = s->firma;
    b.art = k->aktion == A_LEIHEN ? EB_BEFEHL_ANLEIHE : EB_BEFEHL_ANLEIHE_ZURUECK;
    b.nummer = k->wert;
    eb_klang(s, eb_welt_befehl(s->welt, &b) == EB_OK ? EB_KLANG_KASSE : EB_KLANG_NEIN);
}

/* --- Zeichnen --- */

static void satz(const eb_blatt *b, int16_t x, int16_t y, uint16_t text, int32_t eins, int32_t zwei,
                 uint8_t farbe)
{
    const uint8_t *werte[2];
    uint8_t a[16];
    uint8_t c[16];
    uint8_t t[80];

    eb_text_zahl(&b->s->texte, eins, a, sizeof(a));
    eb_text_zahl(&b->s->texte, zwei, c, sizeof(c));
    werte[0] = a;
    werte[1] = c;
    eb_text_einsetzen(eb_blatt_txt(b, text), werte, 2, t, sizeof(t));
    eb_blatt_text(b, x, y, t, farbe);
}

static void lage_zeichnen(const eb_blatt *b)
{
    const uint8_t stufe = b->s->welt->konjunktur;
    const uint8_t *werte[1];
    uint8_t t[80];

    werte[0] = eb_blatt_txt(b, (uint16_t)(TXT_KONJUNKTUR_0 + stufe));
    eb_text_einsetzen(eb_blatt_txt(b, TXT_KONJUNKTUR), werte, 1, t, sizeof(t));
    eb_blatt_text(b, RAND, 17, t,
                  stufe < EB_KONJUNKTUR_NORMAL   ? EB_FARBE_DACH
                  : stufe > EB_KONJUNKTUR_NORMAL ? EB_FARBE_LAUB
                                                 : EB_FARBE_TEXT);
    satz(b, RAND, 28, TXT_BANK_PREISE, eb_bank_preise(b->s->welt), 0, EB_FARBE_TEXT);
}

static void zeile(const eb_blatt *b, int16_t y, uint16_t text, int32_t wert)
{
    satz(b, RAND, y, text, b->s->welt->daten->wert_ertrag, 0, EB_FARBE_TEXT);
    eb_blatt_zahl(b, LINKS_RECHTS, y, wert, wert < 0 ? EB_FARBE_DACH : EB_FARBE_TEXT);
}

static void wert_zeichnen(const eb_blatt *b)
{
    const int16_t y = KOPF_Y + 14;
    eb_firmenwert w;

    eb_bank_wert(b->s->welt, b->s->firma, &w);
    eb_blatt_text(b, RAND, KOPF_Y, eb_blatt_txt(b, TXT_FIRMENWERT), EB_FARBE_GRAU);
    eb_blatt_flaeche(b, RAND, KOPF_Y + 10, LINKS_RECHTS - RAND, 1, EB_FARBE_TEXT);
    zeile(b, y, TXT_KASSE_JAHRESENDE, w.kasse);
    zeile(b, y + ZEILE, TXT_WERT_STRECKE, w.strecke);
    zeile(b, y + 2 * ZEILE, TXT_REITER_ZUEGE, w.zuege);
    zeile(b, y + 3 * ZEILE, TXT_WERT_ERTRAG, w.ertrag);
    zeile(b, y + 4 * ZEILE, TXT_WERT_AKTIEN, w.aktien);
    zeile(b, y + 5 * ZEILE, TXT_POSTEN_6, -w.anleihen);
    eb_blatt_flaeche(b, RAND, y + 6 * ZEILE, LINKS_RECHTS - RAND, 1, EB_FARBE_TEXT);
    zeile(b, y + 6 * ZEILE + 3, TXT_FIRMENWERT, w.summe);
    eb_blatt_text(b, RAND, y + 7 * ZEILE + 6, eb_blatt_txt(b, TXT_WERT_NEUJAHR), EB_FARBE_GRAU);
    eb_blatt_zahl(b, LINKS_RECHTS, y + 7 * ZEILE + 6, firma(b->s)->wert_neujahr, EB_FARBE_GRAU);
}

static void anleihen_zeichnen(const eb_blatt *b)
{
    const eb_welt *w = b->s->welt;
    const uint8_t moeglich = eb_bank_noch_moeglich(w, b->s->firma);
    posten liste[EB_KONJUNKTUR_STUFEN];
    const uint8_t anzahl = sammeln(firma(b->s), liste);
    uint8_t i;

    eb_blatt_text(b, SPALTE_X, KOPF_Y, eb_blatt_txt(b, TXT_POSTEN_6), EB_FARBE_GRAU);
    eb_blatt_flaeche(b, SPALTE_X, KOPF_Y + 10, RECHTS - SPALTE_X, 1, EB_FARBE_TEXT);
    for (i = 0; i < anzahl; i++) {
        satz(b, SPALTE_X, (int16_t)(LISTE_Y + 2 + i * LISTE_ZEILE), TXT_ANLEIHE_ZEILE,
             (int32_t)((uint32_t)w->daten->anleihe * liste[i].anzahl), liste[i].zins,
             EB_FARBE_TEXT);
    }
    if (anzahl == 0) {
        eb_blatt_text(b, SPALTE_X, LISTE_Y + 2, eb_blatt_txt(b, TXT_ANLEIHEN_KEINE),
                      EB_FARBE_GRAU);
    } else {
        eb_blatt_text(b, SPALTE_X, 130, eb_blatt_txt(b, TXT_ANLEIHE_ZINSEN), EB_FARBE_TEXT);
        eb_blatt_zahl(b, RECHTS, 130, (int32_t)eb_bank_jahreszins(w, firma(b->s)), EB_FARBE_TEXT);
    }
    if (moeglich > 0) {
        satz(b, SPALTE_X, 140, TXT_ANLEIHE_MOEGLICH, moeglich, w->daten->anleihe, EB_FARBE_TEXT);
    } else {
        eb_blatt_text(b, SPALTE_X, 140, eb_blatt_txt(b, TXT_GRUND_25), EB_FARBE_DACH);
    }
    satz(b, SPALTE_X, UNTEN_Y + 2, TXT_ANLEIHE_NEU, eb_bank_zins(w), 0, EB_FARBE_TEXT);
}

void eb_bankfenster_zeichnen(const eb_blatt *b)
{
    eb_knopfliste l;

    eb_blatt_rahmen(b, EB_FENSTER_BREITE, EB_FENSTER_HOEHE, eb_blatt_txt(b, TXT_BANK));
    lage_zeichnen(b);
    wert_zeichnen(b);
    anleihen_zeichnen(b);
    knoepfe_sammeln(b->s, &l);
    eb_knoepfe_zeichnen(b, &l);
    eb_boersenreiter_zeichnen(b);
}
