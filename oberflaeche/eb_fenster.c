#include "eb_fenster.h"

#include "eb_aufgabenfenster.h"
#include "eb_bankfenster.h"
#include "eb_boersenfenster.h"
#include "eb_blatt.h"
#include "eb_daten_texte.h"
#include "eb_geld.h"
#include "eb_kacheln.h"
#include "eb_menue.h"
#include "eb_rangfenster.h"
#include "eb_nachricht.h"
#include "eb_symbole.h"
#include "eb_zeichnen.h"
#include "eb_zeitung.h"
#include "eb_zugfenster.h"

#define RAND 5
#define REITER_BREITE 58
#define ZEILE 10
#define KAUFKNOPF_X 203
#define KAUFKNOPF_Y 16
#define KAUFKNOPF_BREITE 92
#define TABELLE_Y 48 /* Kopfzeile der Tabelle */

int16_t eb_fenster_x(const eb_spiel *s)
{
    if (s->fenster >= EB_FENSTER_FAHRPLAN && s->ansicht.breite >= EB_FENSTER_BREITE + 40) {
        return (int16_t)((s->ansicht.breite - EB_FENSTER_BREITE) / 2);
    }
    return (int16_t)(s->ansicht.breite - EB_FENSTER_BREITE - 2);
}

int16_t eb_fenster_hoehe(const eb_spiel *s)
{
    return s->fenster == EB_FENSTER_FAHRPLAN ? EB_FAHRPLAN_HOEHE : EB_FENSTER_HOEHE;
}

uint8_t eb_fenster_mit_bild(const eb_spiel *s)
{
    return (uint8_t)(s->ansicht.hoehe
                     >= EB_FENSTER_HOEHE + EB_ZEITUNG_OBEN + EB_ZEITUNG_UNTEN + 2 * EB_LEISTE_HOEHE);
}

int16_t eb_fenster_bildabstand(const eb_spiel *s)
{
    return eb_fenster_mit_bild(s) ? EB_BILD_ABSTAND : 0;
}

int16_t eb_fenster_bildhoehe(const eb_spiel *s)
{
    const int16_t frei = (int16_t)(s->ansicht.hoehe - EB_LEISTE_HOEHE - eb_fenster_y(s)
                                   - EB_FENSTER_HOEHE);

    if (eb_fenster_mit_bild(s)) {
        return s->fenster == EB_FENSTER_ZUG || s->fenster == EB_FENSTER_KAUF ? EB_BILDHOEHE : 0;
    }
    /* Beim Kauf steht das kleinere Bild im Fenster selbst */
    return s->fenster == EB_FENSTER_ZUG && frei >= EB_BILDHOEHE_KLEIN ? EB_BILDHOEHE_KLEIN : 0;
}

int16_t eb_fenster_y(const eb_spiel *s)
{
    /* Der Fahrplan ist ein Streifen am unteren Rand, damit die Karte frei bleibt */
    if (s->fenster == EB_FENSTER_FAHRPLAN) {
        return (int16_t)(s->ansicht.hoehe - EB_LEISTE_HOEHE - EB_FAHRPLAN_HOEHE - 2);
    }
    if (s->fenster >= EB_FENSTER_MENUE) {
        return (int16_t)((s->ansicht.hoehe - EB_FENSTER_HOEHE) / 2);
    }
    return EB_LEISTE_HOEHE + 3;
}

/* --- Öffnen, schließen, anklicken --- */

void eb_fenster_schliessen(eb_spiel *s)
{
    if (s->fenster == EB_FENSTER_ZEITUNG) {
        eb_zeitung_schliessen(s);
        return;
    }
    if (s->fenster == EB_FENSTER_ZIEL) {
        eb_ziel_schliessen(s);
        return;
    }
    if (s->fenster == EB_FENSTER_ETAPPE) {
        eb_etappe_schliessen(s);
        return;
    }
    if (s->fenster >= EB_FENSTER_MENUE) {
        eb_menue_zurueck(s);
        return;
    }
    s->fenster = s->fenster == EB_FENSTER_FAHRPLAN ? EB_FENSTER_ZUG : EB_FENSTER_KEINES;
    s->meldung = 0;
    s->verkauf_fragen = 0;
}

/* Rückt die Karte, damit die Stadt nicht unter dem Fenster liegt */
static void sichtbar_machen(eb_spiel *s, uint8_t x, uint8_t y)
{
    eb_ansicht *a = &s->ansicht;
    const int16_t frei = eb_fenster_x(s);
    const int16_t bild_x = (int16_t)((x << a->stufe) - a->karte_x);
    const int16_t bild_y = (int16_t)((y << a->stufe) - a->karte_y);

    /* Nur, wenn neben dem Fenster überhaupt Karte zu sehen ist */
    if (frei > 100 && bild_x > frei - 50 && bild_y < EB_FENSTER_HOEHE + 10) {
        eb_ansicht_schieben(a, (int16_t)(bild_x - frei / 2), 0);
    }
}

void eb_fenster_oeffnen(eb_spiel *s, uint8_t art, uint8_t stadt, uint8_t bahnhof)
{
    const eb_welt *w = s->welt;

    s->fenster = art;
    s->fenster_stadt = stadt;
    s->fenster_bahnhof = bahnhof;
    s->fenster_seite = 0;
    s->meldung = 0;
    s->verkauf_fragen = 0;
    eb_fenster_pruefen(s);
    if (stadt != EB_KEINE_STADT) {
        sichtbar_machen(s, w->staedte[stadt].ort.x, w->staedte[stadt].ort.y);
    }
}

static uint8_t eigener(const eb_spiel *s, uint8_t bahnhof)
{
    return (uint8_t)(bahnhof < EB_MAX_BAHNHOEFE
                     && s->welt->bahnhoefe[bahnhof].besitzer == s->firma + 1);
}

void eb_fenster_pruefen(eb_spiel *s)
{
    uint8_t i;

    if (s->fenster >= EB_FENSTER_MENUE) {
        return;
    }
    if (s->fenster >= EB_FENSTER_ZUEGE) {
        eb_zugfenster_pruefen(s);
        return;
    }
    if (s->fenster == EB_FENSTER_KEINES || s->fenster == EB_FENSTER_BANK
        || s->fenster == EB_FENSTER_BOERSE || s->fenster == EB_FENSTER_RANG
        || s->fenster == EB_FENSTER_AUFGABEN) {
        return;
    }
    if (!eigener(s, s->fenster_bahnhof)
        || s->welt->bahnhoefe[s->fenster_bahnhof].stadt != s->fenster_stadt) {
        /* Hat die Stadt einen anderen eigenen Bahnhof? */
        s->fenster_bahnhof = EB_MAX_BAHNHOEFE;
        for (i = 0; i < EB_MAX_BAHNHOEFE && s->fenster_stadt != EB_KEINE_STADT; i++) {
            if (eigener(s, i) && s->welt->bahnhoefe[i].stadt == s->fenster_stadt) {
                s->fenster_bahnhof = i;
                break;
            }
        }
    }
    if (s->fenster_bahnhof == EB_MAX_BAHNHOEFE) {
        s->fenster = s->fenster_stadt == EB_KEINE_STADT ? EB_FENSTER_KEINES : EB_FENSTER_STADT;
    } else if (s->fenster_stadt == EB_KEINE_STADT) {
        s->fenster = EB_FENSTER_BAHNHOF;
    }
}

uint8_t eb_fenster_getroffen(const eb_spiel *s)
{
    const int16_t x = (int16_t)(s->ansicht.maus_x - eb_fenster_x(s));
    const int16_t y = (int16_t)(s->ansicht.maus_y - eb_fenster_y(s));
    int16_t hoehe = eb_fenster_hoehe(s);

    if (eb_fenster_bildhoehe(s) > 0) {
        hoehe = (int16_t)(hoehe + eb_fenster_bildabstand(s) + eb_fenster_bildhoehe(s));
    }
    /* Das Menü sperrt alles unter der oberen Leiste */
    if (s->fenster >= EB_FENSTER_MENUE) {
        return (uint8_t)(s->ansicht.maus_y >= EB_LEISTE_HOEHE);
    }
    return (uint8_t)(s->fenster != EB_FENSTER_KEINES && x >= 0 && x < EB_FENSTER_BREITE && y >= 0
                     && y < hoehe);
}

/* Linker Rand eines Reiters im Fenster */
static int16_t reiter_x(uint8_t art)
{
    return (int16_t)(EB_FENSTER_BREITE - EB_SCHLUSS_BREITE
                     - (art == EB_FENSTER_STADT ? 2 : 1) * REITER_BREITE);
}

static uint8_t beide_reiter(const eb_spiel *s)
{
    return (uint8_t)(s->fenster_stadt != EB_KEINE_STADT && s->fenster_bahnhof < EB_MAX_BAHNHOEFE);
}

void eb_fenster_klick(eb_spiel *s)
{
    const int16_t x = (int16_t)(s->ansicht.maus_x - eb_fenster_x(s));
    const int16_t y = (int16_t)(s->ansicht.maus_y - eb_fenster_y(s));

    if (x < 0 || y < 0 || x >= EB_FENSTER_BREITE || y >= eb_fenster_hoehe(s)) {
        return; /* neben dem Menü */
    }
    if (y < EB_TITEL_HOEHE && x >= EB_FENSTER_BREITE - EB_SCHLUSS_BREITE) {
        eb_fenster_schliessen(s);
    } else if (s->fenster == EB_FENSTER_ZEITUNG) {
        eb_zeitung_klick(s);
    } else if (s->fenster == EB_FENSTER_ZIEL) {
        eb_ziel_klick(s);
    } else if (s->fenster == EB_FENSTER_ETAPPE || s->fenster == EB_FENSTER_AUFGABEN) {
        eb_aufgabenfenster_klick(s);
    } else if (s->fenster >= EB_FENSTER_MENUE) {
        eb_menue_klick(s);
    } else if (s->fenster >= EB_FENSTER_ZUEGE) {
        eb_zugfenster_klick(s);
    } else if (s->fenster == EB_FENSTER_BANK) {
        eb_bankfenster_klick(s);
    } else if (s->fenster == EB_FENSTER_BOERSE) {
        eb_boersenfenster_klick(s);
    } else if (s->fenster == EB_FENSTER_RANG) {
        eb_rangfenster_klick(s);
    } else if (y >= EB_TITEL_HOEHE) {
        if (s->fenster == EB_FENSTER_BAHNHOF && x >= KAUFKNOPF_X && y >= KAUFKNOPF_Y
            && x < KAUFKNOPF_X + KAUFKNOPF_BREITE && y < KAUFKNOPF_Y + EB_KNOPFHOEHE) {
            eb_fenster_oeffnen(s, EB_FENSTER_KAUF, EB_KEINE_STADT, s->fenster_bahnhof);
        }
    } else if (beide_reiter(s) && x >= reiter_x(EB_FENSTER_BAHNHOF)) {
        s->fenster = EB_FENSTER_BAHNHOF;
    } else if (beide_reiter(s) && x >= reiter_x(EB_FENSTER_STADT)) {
        s->fenster = EB_FENSTER_STADT;
    }
}

/* --- Was lohnt sich? --- */

/* Schnellste Lok, die man in diesem Jahr kaufen kann, km/h */
static uint8_t bestes_tempo(const eb_welt *w)
{
    uint8_t tempo = 1;
    uint8_t i;

    for (i = 0; i < w->daten->anzahl_lokarten; i++) {
        const eb_lokart *lok = &w->daten->lokarten[i];

        if (lok->ab_jahr <= w->datum.jahr && lok->bis_jahr >= w->datum.jahr && lok->tempo > tempo) {
            tempo = lok->tempo;
        }
    }
    return tempo;
}

/* Tage für den direkten Weg, gerade und schräg */
static uint16_t fahrtage(const eb_welt *w, const eb_ort *a, const eb_ort *b, uint8_t tempo)
{
    const uint16_t dx = (uint16_t)(a->x > b->x ? a->x - b->x : b->x - a->x);
    const uint16_t dy = (uint16_t)(a->y > b->y ? a->y - b->y : b->y - a->y);
    const uint16_t gross = dx > dy ? dx : dy;
    const uint16_t klein = dx > dy ? dy : dx;
    const uint32_t weg = ((uint32_t)gross << 8) + (uint32_t)klein * 106;
    const uint32_t je_tag = (uint32_t)tempo * w->daten->tempo_massstab * 4;

    return (uint16_t)(1 + weg / (je_tag > 0 ? je_tag : 1));
}

uint8_t eb_fenster_preis_alt(const eb_spiel *s, uint8_t stadt)
{
    return (uint8_t)(eb_nachricht_alter(s->welt, s->firma, stadt) >= EB_ALTE_PREISE);
}

uint8_t eb_fenster_bestes_ziel(const eb_spiel *s, uint8_t von, uint8_t ware, int32_t *erloes)
{
    const eb_welt *w = s->welt;
    const uint8_t tempo = bestes_tempo(w);
    uint8_t bestes = EB_KEINE_STADT;
    uint8_t i;

    *erloes = 0;
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const uint8_t nach = w->bahnhoefe[i].stadt;
        int32_t e;

        if (!eigener(s, i) || nach == EB_KEINE_STADT || nach == von
            || w->staedte[nach].bedarf[ware] == 0) {
            continue;
        }
        e = eb_geld_erloes(w, ware, 100, von, nach,
                           fahrtage(w, &w->staedte[von].ort, &w->staedte[nach].ort, tempo),
                           eb_nachricht_preis(w, s->firma, nach, ware));
        if (e > *erloes) {
            *erloes = e;
            bestes = nach;
        }
    }
    return bestes;
}

/* --- Zeichnen. Alle Orte innerhalb des Fensters. --- */

static void strich(const eb_blatt *b, int16_t x, int16_t y)
{
    eb_blatt_flaeche(b, (int16_t)(x - 5), (int16_t)(y + 4), 4, 1, EB_FARBE_GRAU);
}

static void menge_rechts(const eb_blatt *b, int16_t x, int16_t y, uint16_t hundertstel)
{
    uint8_t zahl[12];

    if (hundertstel == 0) {
        strich(b, x, y);
        return;
    }
    eb_text_menge(&b->s->texte, hundertstel, zahl, sizeof(zahl));
    eb_blatt_rechts(b, x, y, zahl, EB_FARBE_TEXT);
}

static void rahmen_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;

    eb_blatt_rahmen(b, EB_FENSTER_BREITE, EB_FENSTER_HOEHE,
                    s->fenster_stadt != EB_KEINE_STADT ? eb_spiel_stadtname(s, s->fenster_stadt)
                                                       : eb_blatt_txt(b, TXT_REITER_BAHNHOF));
    if (beide_reiter(s)) {
        eb_blatt_reiter(b, reiter_x(EB_FENSTER_STADT), REITER_BREITE, eb_blatt_txt(b, TXT_REITER_STADT),
                        (uint8_t)(s->fenster == EB_FENSTER_STADT));
        eb_blatt_reiter(b, reiter_x(EB_FENSTER_BAHNHOF), REITER_BREITE,
                        eb_blatt_txt(b, TXT_REITER_BAHNHOF), (uint8_t)(s->fenster == EB_FENSTER_BAHNHOF));
    }
}

static void werte_text(const eb_blatt *b, int16_t y, uint16_t nummer, int32_t eins, int32_t zwei)
{
    const uint8_t *werte[2];
    uint8_t a[16];
    uint8_t c[16];
    uint8_t zeile[80];

    eb_text_zahl(&b->s->texte, eins, a, sizeof(a));
    eb_text_zahl(&b->s->texte, zwei, c, sizeof(c));
    werte[0] = a;
    werte[1] = c;
    eb_text_einsetzen(eb_blatt_txt(b, nummer), werte, 2, zeile, sizeof(zeile));
    eb_blatt_text(b, RAND, y, zeile, EB_FARBE_TEXT);
}

/* Zeile der Tabelle, jede zweite leicht hinterlegt */
static int16_t tabellenzeile(const eb_blatt *b, uint8_t nummer)
{
    const int16_t y = (int16_t)(TABELLE_Y + 13 + nummer * ZEILE);

    if ((nummer & 1) == 0) {
        eb_blatt_flaeche(b, 2, (int16_t)(y - 1), EB_FENSTER_BREITE - 4, ZEILE, EB_FARBE_WEISS);
    }
    return y;
}

static void kopfzeile(const eb_blatt *b)
{
    eb_blatt_text(b, RAND, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_WARE), EB_FARBE_TEXT);
    eb_blatt_flaeche(b, RAND, TABELLE_Y + 10, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
}

/* Pfeil nach oben: Hier wird mehr bezahlt als üblich, nach unten: weniger */
static void preispfeil(const eb_blatt *b, int16_t x, int16_t y, uint8_t hoch)
{
    uint8_t i;

    for (i = 0; i < 3; i++) {
        eb_blatt_flaeche(b, (int16_t)(x + (hoch ? 2 - i : i)), (int16_t)(y + 2 + i),
                (int16_t)(hoch ? 1 + 2 * i : 5 - 2 * i), 1, hoch ? EB_FARBE_LAUB : EB_FARBE_DACH);
    }
}

/* Wie alt die Preise der Stadt sind, rechts neben den Einwohnern */
static void preisalter(const eb_blatt *b, uint8_t stadt)
{
    const uint16_t tage = eb_nachricht_alter(b->s->welt, b->s->firma, stadt);
    const uint8_t *werte[1];
    uint8_t zahl[12];
    uint8_t zeile[40];

    eb_text_zahl(&b->s->texte, tage, zahl, sizeof(zahl));
    werte[0] = zahl;
    eb_text_einsetzen(eb_blatt_txt(b, tage == 0 ? TXT_PREISE_HEUTE
                                                : eb_text_mehrzahl(TXT_PREISE_VOR_EINS, tage)),
                      werte, 1, zeile, sizeof(zeile));
    eb_blatt_rechts(b, EB_FENSTER_BREITE - RAND, 18, zeile,
                    tage >= EB_ALTE_PREISE ? EB_FARBE_DACH : EB_FARBE_TEXT);
}

#define S_ANGEBOT 142
#define S_VORRAT 190
#define S_BEDARF 238
#define S_PREIS 284

static void stadt_zeichnen(const eb_blatt *b)
{
    const eb_welt *w = b->s->welt;
    const eb_stadt *stadt = &w->staedte[b->s->fenster_stadt];
    const uint8_t alt = eb_fenster_preis_alt(b->s, b->s->fenster_stadt);
    int16_t x = RAND;
    uint8_t i, zx, zy;

    werte_text(b, 18, TXT_FENSTER_EINWOHNER, stadt->einwohner, stadt->versorgung);
    preisalter(b, b->s->fenster_stadt);
    for (i = 0; i < w->daten->anzahl_betriebsarten; i++) {
        if ((((uint32_t)stadt->betriebe >> i) & 1) != 0) {
            const uint8_t *bild = eb_symbol_betrieb(i);
            const uint8_t *name = eb_blatt_txt(b, eb_texte_betriebe[i]);

            for (zy = 0; !eb_zeichne_schmuck(EB_SCHMUCK_BETRIEB, (int16_t)(b->x + x - 1),
                                             (int16_t)(b->y + 32), 9, 9, i)
                         && zy < EB_SYMBOL_SEITE;
                 zy++) {
                for (zx = 0; zx < EB_SYMBOL_SEITE; zx++) {
                    if ((bild[zy] & (0x40 >> zx)) != 0) {
                        eb_blatt_flaeche(b, (int16_t)(x + zx), (int16_t)(33 + zy), 1, 1, EB_FARBE_TEXT);
                    }
                }
            }
            eb_blatt_text(b, (int16_t)(x + 11), 32, name, EB_FARBE_TEXT);
            x = (int16_t)(x + 11 + eb_text_breite(name) + 12);
        }
    }

    kopfzeile(b);
    eb_blatt_rechts(b, S_ANGEBOT, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_ANGEBOT), EB_FARBE_TEXT);
    eb_blatt_rechts(b, S_VORRAT, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_VORRAT), EB_FARBE_TEXT);
    eb_blatt_rechts(b, S_BEDARF, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_BEDARF), EB_FARBE_TEXT);
    eb_blatt_rechts(b, S_PREIS, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_PREIS), EB_FARBE_TEXT);
    for (i = 0; i < w->daten->anzahl_waren && i < 10; i++) {
        const int16_t y = tabellenzeile(b, i);
        const uint16_t ueblich = w->daten->waren[i].preis;
        const uint16_t preis = eb_nachricht_preis(w, b->s->firma, b->s->fenster_stadt, i);
        const uint8_t leer = (uint8_t)(stadt->angebot[i] == 0 && stadt->bedarf[i] == 0);

        eb_blatt_text(b, RAND, y, eb_blatt_txt(b, eb_texte_waren[i]), leer ? EB_FARBE_GRAU : EB_FARBE_TEXT);
        menge_rechts(b, S_ANGEBOT, y, stadt->angebot[i]);
        menge_rechts(b, S_VORRAT, y, stadt->bedarf[i] != 0 ? stadt->vorrat[i] : 0);
        menge_rechts(b, S_BEDARF, y, stadt->bedarf[i]);
        if (stadt->bedarf[i] == 0) {
            strich(b, S_PREIS, y);
            continue;
        }
        eb_blatt_zahl(b, S_PREIS, y, preis, alt ? EB_FARBE_GRAU : EB_FARBE_TEXT);
        if (preis != ueblich) {
            preispfeil(b, S_PREIS + 4, y, (uint8_t)(preis > ueblich));
        }
    }
}

#define S_ZIEL 162
#define S_ERLOES 290

static uint8_t zuege_hier(const eb_spiel *s, uint8_t bahnhof)
{
    uint8_t anzahl = 0;
    uint8_t i, k;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &s->welt->zuege[i];

        for (k = 0; zug->besitzer != 0 && k < zug->anzahl_halte; k++) {
            if (zug->halte[k] == bahnhof) {
                anzahl++;
                break;
            }
        }
    }
    return anzahl;
}

static void bahnhof_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    const eb_welt *w = s->welt;
    const uint8_t von = s->fenster_stadt;
    const uint8_t zuege = zuege_hier(s, s->fenster_bahnhof);
    uint8_t i;

    werte_text(b, 18, eb_text_mehrzahl(TXT_ZUEGE_HIER_EINS, zuege), zuege, 0);
    eb_blatt_knopf(b, KAUFKNOPF_X, KAUFKNOPF_Y, KAUFKNOPF_BREITE, EB_KNOPFHOEHE,
                   eb_blatt_txt(b, TXT_ZUG_KAUFEN), 1);
    if (von == EB_KEINE_STADT) {
        eb_blatt_text(b, RAND, 32, eb_blatt_txt(b, TXT_BAHNHOF_LEER), EB_FARBE_DACH);
        return;
    }
    eb_blatt_text(b, RAND, 32, eb_blatt_txt(b, TXT_ERLOES_HINWEIS), EB_FARBE_TEXT);
    kopfzeile(b);
    eb_blatt_rechts(b, S_ANGEBOT, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_ANGEBOT), EB_FARBE_TEXT);
    eb_blatt_text(b, S_ZIEL, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_ZIEL), EB_FARBE_TEXT);
    eb_blatt_rechts(b, S_ERLOES, TABELLE_Y, eb_blatt_txt(b, TXT_SPALTE_ERLOES), EB_FARBE_TEXT);
    for (i = 0; i < w->daten->anzahl_waren && i < 10; i++) {
        const int16_t y = tabellenzeile(b, i);
        const uint8_t da = (uint8_t)(w->staedte[von].angebot[i] != 0);
        int32_t erloes;
        uint8_t ziel;

        eb_blatt_text(b, RAND, y, eb_blatt_txt(b, eb_texte_waren[i]), da ? EB_FARBE_TEXT : EB_FARBE_GRAU);
        menge_rechts(b, S_ANGEBOT, y, w->staedte[von].angebot[i]);
        if (!da) {
            continue; /* wird hier nicht hergestellt */
        }
        ziel = eb_fenster_bestes_ziel(s, von, i, &erloes);
        if (ziel == EB_KEINE_STADT) {
            eb_blatt_text(b, S_ZIEL, y, eb_blatt_txt(b, TXT_KEIN_ZIEL), EB_FARBE_GRAU);
        } else {
            eb_blatt_text(b, S_ZIEL, y, eb_spiel_stadtname(s, ziel), EB_FARBE_TEXT);
            eb_blatt_zahl(b, S_ERLOES, y, erloes,
                          eb_fenster_preis_alt(s, ziel) ? EB_FARBE_GRAU : EB_FARBE_TEXT);
        }
    }
}

void eb_fenster_zeichnen(const eb_spiel *s)
{
    eb_blatt b;

    if (s->fenster == EB_FENSTER_KEINES) {
        return;
    }
    b.s = s;
    b.x = eb_fenster_x(s);
    b.y = eb_fenster_y(s);
    if (s->fenster == EB_FENSTER_ZEITUNG) {
        eb_zeitung_zeichnen(&b);
        return;
    }
    if (s->fenster == EB_FENSTER_ETAPPE || s->fenster == EB_FENSTER_AUFGABEN) {
        eb_aufgabenfenster_zeichnen(&b);
        return;
    }
    if (s->fenster == EB_FENSTER_ZIEL || s->fenster == EB_FENSTER_RANG) {
        eb_rangfenster_zeichnen(&b);
        return;
    }
    if (s->fenster >= EB_FENSTER_MENUE) {
        eb_menue_zeichnen(&b);
        return;
    }
    if (s->fenster >= EB_FENSTER_ZUEGE) {
        eb_zugfenster_zeichnen(&b);
        return;
    }
    if (s->fenster == EB_FENSTER_BANK) {
        eb_bankfenster_zeichnen(&b);
        return;
    }
    if (s->fenster == EB_FENSTER_BOERSE) {
        eb_boersenfenster_zeichnen(&b);
        return;
    }
    rahmen_zeichnen(&b);
    if (s->fenster == EB_FENSTER_STADT) {
        stadt_zeichnen(&b);
    } else {
        bahnhof_zeichnen(&b);
    }
}
