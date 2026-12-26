#include "eb_boersenfenster.h"

#include "eb_aufgabenfenster.h"
#include "eb_boerse.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_uebernahme.h"

#define RAND 5
#define RECHTS (EB_FENSTER_BREITE - RAND)
#define KOPF_Y 30
#define LISTE_Y 43
#define LISTE_ZEILE 13
#define S_KURS 160 /* rechte Ränder der Spalten */
#define S_DEINE 230
#define S_FREI RECHTS
#define UNTEN_Y 102
#define ZEILE 10
#define SPALTE_X 158 /* rechte Hälfte unten */
#define KAUF_Y 112
#define VERKAUF_Y 137
#define FUSS_Y 152
#define KNOPF_BREITE 76

#define REITER_ENDE 286
#define REITER_BREITE 58

#define A_WAEHLEN 1
#define A_KAUFEN 2
#define A_VERKAUFEN 3
#define A_UEBERNEHMEN 4

/* --- Reiter --- */

/* Die Aufgaben gibt es nur im Szenario, dann beginnen die Reiter weiter links */
static uint8_t reiter_anzahl(const eb_spiel *s)
{
    return (uint8_t)(3 + eb_aufgaben_vorhanden(s));
}

static const struct {
    uint16_t text;
    uint8_t fenster;
} reiter[4] = {
    {TXT_BANK, EB_FENSTER_BANK},
    {TXT_BOERSE, EB_FENSTER_BOERSE},
    {TXT_RANG, EB_FENSTER_RANG},
    {TXT_AUFGABEN, EB_FENSTER_AUFGABEN},
};

static int16_t reiter_x(const eb_spiel *s, uint8_t nummer)
{
    return (int16_t)(REITER_ENDE - (reiter_anzahl(s) - nummer) * REITER_BREITE);
}

uint8_t eb_boersenreiter_klick(eb_spiel *s)
{
    eb_knopfliste l;
    const eb_knopf *k;
    uint8_t i;

    l.anzahl = 0;
    for (i = 0; i < reiter_anzahl(s); i++) {
        eb_knopf_neu(&l, reiter_x(s, i), 0, REITER_BREITE, reiter[i].text, 1, reiter[i].fenster)
            ->hoehe = EB_TITEL_HOEHE + 1;
    }
    k = eb_knopf_klick(s, &l);
    if (k == 0) {
        return 0;
    }
    s->fenster = k->wert;
    return 1;
}

void eb_boersenreiter_zeichnen(const eb_blatt *b)
{
    uint8_t i;

    for (i = 0; i < reiter_anzahl(b->s); i++) {
        eb_blatt_reiter(b, reiter_x(b->s, i), REITER_BREITE, eb_blatt_txt(b, reiter[i].text),
                        (uint8_t)(b->s->fenster == reiter[i].fenster));
    }
}

/* --- Was geht? --- */

/* Fährt noch oder hinterließ Strecken, die zu haben sind */
static uint8_t gelistet(const eb_spiel *s, uint8_t firma)
{
    return (uint8_t)(s->welt->firmen[firma].aktiv || eb_uebernahme_moeglich(s->welt, firma));
}

static uint8_t gewaehlt(const eb_spiel *s)
{
    return gelistet(s, s->fenster_firma) ? s->fenster_firma : s->firma;
}

static const uint8_t *name(const eb_spiel *s, uint8_t firma)
{
    return firma == s->firma ? eb_text(&s->texte, TXT_DEINE_FIRMA) : eb_spiel_firmenname(s, firma);
}

/* Ergebnis wie eb_welt_vorschau, der Befehl steht danach in b */
static uint8_t vorschau(const eb_spiel *s, uint8_t art, uint8_t anzahl, eb_befehl *b,
                        int32_t *kosten)
{
    static const eb_befehl leer = {0};

    *b = leer;
    b->tick = s->welt->tick;
    b->firma = s->firma;
    b->art = art;
    b->nummer = gewaehlt(s);
    b->anzahl = anzahl;
    return eb_welt_vorschau(s->welt, b, kosten);
}

/* Wer die Mehrheit hat oder wessen Strecken zu haben sind */
static uint8_t zu_haben(const eb_spiel *s)
{
    const eb_firma *f = &s->welt->firmen[gewaehlt(s)];

    return (uint8_t)(gewaehlt(s) != s->firma
                     && (!f->aktiv || f->aktien[s->firma] > EB_AKTIEN / 2));
}

static void handelsknopf(const eb_spiel *s, eb_knopfliste *l, uint8_t kauf, uint8_t anzahl)
{
    const uint8_t aktion = kauf ? A_KAUFEN : A_VERKAUFEN;
    const uint8_t befehl = kauf ? EB_BEFEHL_AKTIEN_KAUFEN : EB_BEFEHL_AKTIEN_VERKAUFEN;
    int32_t kosten;
    eb_befehl b;

    eb_knopf_neu(l, (int16_t)(anzahl == 1 ? SPALTE_X : SPALTE_X + 23), kauf ? KAUF_Y : VERKAUF_Y,
                 20, anzahl == 1 ? TXT_AKTIEN_1 : TXT_AKTIEN_10, aktion, anzahl)
        ->geht = (uint8_t)(vorschau(s, befehl, anzahl, &b, &kosten) == EB_OK);
}

static void knoepfe_sammeln(const eb_spiel *s, eb_knopfliste *l)
{
    int32_t kosten;
    eb_befehl b;
    int16_t y = LISTE_Y;
    uint8_t i;

    l->anzahl = 0;
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        if (gelistet(s, i)) {
            eb_knopf_neu(l, RAND, y, RECHTS - RAND, EB_ZEILENKNOPF, A_WAEHLEN, i);
            y = (int16_t)(y + LISTE_ZEILE);
        }
    }
    if (s->welt->firmen[gewaehlt(s)].aktiv) {
        handelsknopf(s, l, 1, 1);
        handelsknopf(s, l, 1, 10);
        handelsknopf(s, l, 0, 1);
        handelsknopf(s, l, 0, 10);
    }
    if (zu_haben(s)) {
        eb_knopf_neu(l, RECHTS - KNOPF_BREITE, FUSS_Y, KNOPF_BREITE, TXT_UEBERNEHMEN,
                     A_UEBERNEHMEN, 0)
            ->geht = (uint8_t)(vorschau(s, EB_BEFEHL_UEBERNEHMEN, 0, &b, &kosten) == EB_OK);
    }
}

void eb_boersenfenster_klick(eb_spiel *s)
{
    eb_knopfliste l;
    const eb_knopf *k;
    int32_t kosten;
    eb_befehl b;

    if (eb_boersenreiter_klick(s)) {
        return;
    }
    knoepfe_sammeln(s, &l);
    k = eb_knopf_klick(s, &l);
    if (k == 0 || !k->geht) {
        return;
    }
    if (k->aktion == A_WAEHLEN) {
        s->fenster_firma = k->wert;
        return;
    }
    if (vorschau(s,
                 k->aktion == A_KAUFEN      ? EB_BEFEHL_AKTIEN_KAUFEN
                 : k->aktion == A_VERKAUFEN ? EB_BEFEHL_AKTIEN_VERKAUFEN
                                            : EB_BEFEHL_UEBERNEHMEN,
                 k->wert, &b, &kosten)
        == EB_OK) {
        eb_klang(s, eb_welt_befehl(s->welt, &b) == EB_OK ? EB_KLANG_KASSE : EB_KLANG_NEIN);
    }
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

static void liste_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    int16_t y = LISTE_Y;
    uint8_t i;

    eb_blatt_text(b, RAND + 2, KOPF_Y, eb_blatt_txt(b, TXT_SPALTE_FIRMA), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_KURS, KOPF_Y, eb_blatt_txt(b, TXT_SPALTE_KURS), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_DEINE, KOPF_Y, eb_blatt_txt(b, TXT_SPALTE_DEINE), EB_FARBE_GRAU);
    eb_blatt_rechts(b, S_FREI - 2, KOPF_Y, eb_blatt_txt(b, TXT_SPALTE_FREI), EB_FARBE_GRAU);
    eb_blatt_flaeche(b, RAND, KOPF_Y + 10, RECHTS - RAND, 1, EB_FARBE_TEXT);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        const eb_firma *f = &s->welt->firmen[i];

        if (!gelistet(s, i)) {
            continue;
        }
        if (i == gewaehlt(s)) {
            eb_blatt_flaeche(b, RAND, y, RECHTS - RAND, LISTE_ZEILE - 1, EB_FARBE_LEISTE);
        }
        eb_blatt_text(b, RAND + 2, (int16_t)(y + 2), name(s, i), EB_FARBE_TEXT);
        if (f->aktiv) {
            eb_blatt_zahl(b, S_KURS, (int16_t)(y + 2), f->kurs, EB_FARBE_TEXT);
            eb_blatt_zahl(b, S_DEINE, (int16_t)(y + 2), f->aktien[s->firma], EB_FARBE_TEXT);
            eb_blatt_zahl(b, S_FREI - 2, (int16_t)(y + 2), eb_boerse_frei(s->welt, i),
                          EB_FARBE_TEXT);
        } else {
            eb_blatt_rechts(b, S_KURS, (int16_t)(y + 2), eb_blatt_txt(b, TXT_FIRMA_PLEITE),
                            EB_FARBE_DACH);
        }
        y = (int16_t)(y + LISTE_ZEILE);
    }
    eb_blatt_flaeche(b, RAND, UNTEN_Y - 5, RECHTS - RAND, 1, EB_FARBE_TEXT);
}

/* Wem gehört die gewählte Firma? */
static void aktionaere_zeichnen(const eb_blatt *b)
{
    const eb_firma *f = &b->s->welt->firmen[gewaehlt(b->s)];
    int16_t y = UNTEN_Y + ZEILE;
    uint8_t i;

    eb_blatt_text(b, RAND, UNTEN_Y, eb_blatt_txt(b, TXT_AKTIONAERE), EB_FARBE_GRAU);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        const uint8_t gefahr = (uint8_t)(gewaehlt(b->s) == b->s->firma && i != b->s->firma);

        if (f->aktien[i] > 0) {
            eb_blatt_text(b, RAND, y, name(b->s, i), gefahr ? EB_FARBE_DACH : EB_FARBE_TEXT);
            eb_blatt_zahl(b, SPALTE_X - 20, y, f->aktien[i],
                          gefahr ? EB_FARBE_DACH : EB_FARBE_TEXT);
            y = (int16_t)(y + ZEILE);
        }
    }
    if (y == UNTEN_Y + ZEILE) {
        eb_blatt_text(b, RAND, y, eb_blatt_txt(b, TXT_AKTIONAERE_KEINE), EB_FARBE_TEXT);
    }
}

/* Preis für zehn Aktien, sonst für eine, sonst der Grund, warum es nicht geht */
static void handel_zeichnen(const eb_blatt *b, uint8_t kauf)
{
    const uint8_t befehl = kauf ? EB_BEFEHL_AKTIEN_KAUFEN : EB_BEFEHL_AKTIEN_VERKAUFEN;
    const int16_t y = kauf ? KAUF_Y : VERKAUF_Y;
    uint8_t anzahl = 10;
    uint8_t ergebnis;
    int32_t kosten;
    eb_befehl bef;

    ergebnis = vorschau(b->s, befehl, anzahl, &bef, &kosten);
    if (ergebnis != EB_OK) {
        anzahl = 1;
        ergebnis = vorschau(b->s, befehl, anzahl, &bef, &kosten);
    }
    if (ergebnis == EB_OK) {
        satz(b, SPALTE_X + 48, y + 2, TXT_AKTIEN_PREIS, anzahl, kosten < 0 ? -kosten : kosten,
             EB_FARBE_TEXT);
    }
    if (kauf && ergebnis != EB_OK) {
        eb_blatt_text(b, SPALTE_X, y - ZEILE,
                      eb_blatt_txt(b, (uint16_t)(TXT_GRUND_01 + ergebnis - 1)), EB_FARBE_DACH);
    } else {
        eb_blatt_text(b, SPALTE_X, y - ZEILE,
                      eb_blatt_txt(b, kauf ? TXT_AKTIEN_KAUFEN : TXT_AKTIEN_VERKAUFEN),
                      EB_FARBE_GRAU);
    }
}

static void fuss_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    int32_t kosten = 0;
    uint8_t ergebnis;
    eb_befehl bef;

    if (gewaehlt(s) == s->firma) {
        satz(b, RAND, FUSS_Y + 2, TXT_EIGENE_SICHER, EB_AKTIEN / 2, 0, EB_FARBE_TEXT);
    } else if (!zu_haben(s)) {
        satz(b, RAND, FUSS_Y + 2, TXT_UEBERNAHME_AB, EB_AKTIEN / 2 + 1, 0, EB_FARBE_TEXT);
    } else {
        ergebnis = vorschau(s, EB_BEFEHL_UEBERNEHMEN, 0, &bef, &kosten);
        if (ergebnis == EB_OK || ergebnis == EB_ZU_WENIG_GELD) {
            satz(b, RAND, FUSS_Y + 2,
                 s->welt->firmen[gewaehlt(s)].aktiv ? TXT_UEBERNAHME_PREIS : TXT_STRECKEN_PREIS,
                 kosten, 0, ergebnis == EB_OK ? EB_FARBE_TEXT : EB_FARBE_DACH);
        } else {
            eb_blatt_text(b, RAND, FUSS_Y + 2,
                          eb_blatt_txt(b, (uint16_t)(TXT_GRUND_01 + ergebnis - 1)), EB_FARBE_DACH);
        }
    }
}

void eb_boersenfenster_zeichnen(const eb_blatt *b)
{
    const eb_spieldaten *d = b->s->welt->daten;
    eb_knopfliste l;

    eb_blatt_rahmen(b, EB_FENSTER_BREITE, EB_FENSTER_HOEHE, eb_blatt_txt(b, TXT_BOERSE));
    satz(b, RAND, 17, TXT_BOERSE_REGEL, EB_AKTIEN, d->aktien_jahr, EB_FARBE_TEXT);
    liste_zeichnen(b);
    if (b->s->welt->firmen[gewaehlt(b->s)].aktiv) {
        aktionaere_zeichnen(b);
        handel_zeichnen(b, 1);
        handel_zeichnen(b, 0);
    }
    fuss_zeichnen(b);
    knoepfe_sammeln(b->s, &l);
    eb_knoepfe_zeichnen(b, &l);
    eb_boersenreiter_zeichnen(b);
}
