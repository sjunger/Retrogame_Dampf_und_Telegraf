#include "eb_menue.h"

#include "eb_aufgabenfenster.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_spielstand.h"

#define RAND 5
#define ZEILE 10
#define LISTE_Y 32
#define UNTEN_Y 150

#define A_WEITER 1
#define A_NEU 2
#define A_SPEICHERN 3
#define A_LADEN 4
#define A_BEENDEN 5
#define A_PLATZ 6
#define A_ZURUECK 7
#define A_GEGNER 8
#define A_SZENARIO 9
#define A_LAUT 10 /* wert = Lautstärke */
#define A_STUFE 11

/* Lautstärke, unter den Knöpfen des Menüs */
#define LAUT_Y 143
#define BALKEN_X 175
#define BALKEN_ABSTAND 6

static void fragen_vergessen(eb_spiel *s)
{
    s->nachfrage = 0;
    s->meldung = 0;
    s->meldung_gut = 0;
}

void eb_menue_oeffnen(eb_spiel *s, uint8_t art)
{
    s->fenster = art;
    fragen_vergessen(s);
    s->baut = 0;
    s->ansicht.zieht = 0;
    if (art == EB_FENSTER_MENUE) {
        eb_spielstand_liste_kennen(s);
    } else {
        eb_spielstand_liste(s); /* vielleicht liegt eine andere Diskette darin */
    }
}

void eb_menue_start(eb_spiel *s)
{
    s->kein_spiel = 1;
    eb_klang(s, EB_KLANG_MELODIE);
    eb_menue_oeffnen(s, EB_FENSTER_MENUE);
}

void eb_menue_zurueck(eb_spiel *s)
{
    if (s->fenster != EB_FENSTER_MENUE) {
        eb_menue_oeffnen(s, EB_FENSTER_MENUE);
    } else if (!s->kein_spiel) {
        s->fenster = EB_FENSTER_KEINES;
        fragen_vergessen(s);
    }
}

static uint16_t warnung(const eb_spiel *s)
{
    return s->ablage != 0 && !s->ablage->ohne_auto ? TXT_NICHT_GESICHERT : TXT_UNGESICHERT;
}

/* Sichert das laufende Spiel, bevor ein anderes beginnt. Geht das nicht, muss
   der Spieler denselben Knopf noch einmal drücken. Ebenso, wenn es gar keinen
   Speicherplatz gibt. */
static uint8_t darf_weg(eb_spiel *s, uint8_t knopf)
{
    if (s->nachfrage == knopf || eb_spielstand_sicher(s)) {
        return 1;
    }
    s->nachfrage = knopf;
    s->meldung = warnung(s);
    s->meldung_gut = 0;
    return 0;
}

uint8_t eb_menue_beenden(eb_spiel *s)
{
    if (darf_weg(s, A_BEENDEN)) {
        return 1;
    }
    if (s->fenster < EB_FENSTER_MENUE || s->fenster >= EB_FENSTER_ZEITUNG) {
        eb_menue_oeffnen(s, EB_FENSTER_MENUE);
        s->nachfrage = A_BEENDEN;
        s->meldung = warnung(s);
    }
    return 0;
}

static void neues_spiel(eb_spiel *s)
{
    const uint8_t englisch = s->englisch;
    const int16_t x = s->ansicht.maus_x;
    const int16_t y = s->ansicht.maus_y;

    (void)eb_spielstand_neue_welt(s->welt, s->welt->daten, s->firma, s->gegner, s->stufe);
    if (!s->frei) {
        (void)eb_spielstand_szenario(s->welt, s->firma);
    }
    (void)eb_spiel_start(s, s->welt, s->firma, s->ansicht.breite, s->ansicht.hoehe);
    (void)eb_spiel_sprache(s, englisch);
    s->kein_spiel = 0;
    s->auto_fehler = 0;
    s->auto_aus = 0;
    eb_spielstand_merken(s); /* ein leeres Spiel braucht keinen Platz */
    eb_spielstand_auto_waehlen(s);
    if (eb_aufgaben_vorhanden(s)) {
        s->fenster_davor = EB_FENSTER_KEINES;
        eb_etappe_oeffnen(s);
    }
    eb_spiel_maus(s, x, y);
}

static void laden(eb_spiel *s, uint8_t platz)
{
    const eb_spieldaten *daten = s->welt->daten;
    uint8_t welt_weg;
    const uint8_t ergebnis = eb_spielstand_laden(s, platz, &welt_weg);

    if (ergebnis == EB_STAND_OK) {
        s->auto_aus = 0;
        return;
    }
    if (welt_weg) {
        /* Sehr selten: Die Datei änderte sich zwischen Prüfen und Laden */
        s->welt->daten = daten;
        (void)eb_spielstand_neue_welt(s->welt, daten, s->firma, s->gegner, s->stufe);
        neues_spiel(s);
        eb_menue_start(s);
    }
    s->meldung = (uint16_t)(TXT_STAND_1 + ergebnis - 1);
    s->meldung_gut = 0;
}

/* --- Knöpfe --- */

static uint8_t platz_brauchbar(const eb_spiel *s, uint8_t platz)
{
    return (uint8_t)(s->plaetze[platz].zustand == EB_PLATZ_GUT);
}

static void knoepfe_sammeln(const eb_spiel *s, eb_knopfliste *l)
{
    const uint8_t neuester = eb_spielstand_neuester(s);
    uint8_t i;

    l->anzahl = 0;
    if (s->fenster == EB_FENSTER_MENUE) {
        static const uint8_t aktionen[5] = {A_WEITER, A_NEU, A_SPEICHERN, A_LADEN, A_BEENDEN};
        uint16_t texte[5];
        eb_knopf *k;

        texte[0] = TXT_WEITERSPIELEN;
        texte[1] = TXT_NEUES_SPIEL;
        texte[2] = TXT_SPEICHERN;
        texte[3] = TXT_LADEN;
        texte[4] = TXT_SPIEL_BEENDEN;
        for (i = 0; i < 5; i++) {
            k = eb_knopf_neu(l, 85, (int16_t)(38 + i * 20), 130, texte[i], aktionen[i], 0);
            k->hoehe = 16;
        }
        l->k[0].geht = (uint8_t)(!s->kein_spiel || neuester != EB_KEIN_PLATZ);
        l->k[2].geht = (uint8_t)(!s->kein_spiel && s->ablage != 0);
        /* Auf langsamen Geräten zeigt erst das Fenster, was auf der Diskette ist */
        l->k[3].geht = (uint8_t)(neuester != EB_KEIN_PLATZ || (s->ablage != 0 && s->ablage->traege));
        /* Neben "Neues Spiel": links die Art, rechts die Gegner. Jeder Klick
           schaltet eins weiter. */
        eb_knopf_neu(l, 5, 58, 75, s->frei ? TXT_FREIES_SPIEL : TXT_SZENARIO, A_SZENARIO, 0)->hoehe =
            16;
        eb_knopf_neu(l, 220, 58, 75, (uint16_t)(TXT_GEGNER_0 + s->gegner), A_GEGNER, 0)->hoehe = 16;
        k = eb_knopf_neu(l, 220, 76, 75, (uint16_t)(TXT_STUFE_0 + s->stufe), A_STUFE, 0);
        k->hoehe = 16;
        k->geht = (uint8_t)(s->gegner > 0);
        if (s->mit_ton) {
            const uint8_t laut = s->lautstaerke;

            eb_knopf_neu(l, BALKEN_X - 20, LAUT_Y, 16, TXT_ZEICHEN_MINUS, A_LAUT,
                         (uint8_t)(laut > 0 ? laut - 1 : 0))->geht = (uint8_t)(laut > 0);
            eb_knopf_neu(l, BALKEN_X + EB_LAUTSTAERKEN * BALKEN_ABSTAND + 3, LAUT_Y, 16,
                         TXT_ZEICHEN_PLUS, A_LAUT, (uint8_t)(laut + 1))->geht =
                (uint8_t)(laut < EB_LAUTSTAERKEN);
            for (i = 0; i < EB_LAUTSTAERKEN; i++) {
                eb_knopf_neu(l, (int16_t)(BALKEN_X + i * BALKEN_ABSTAND), LAUT_Y, BALKEN_ABSTAND,
                             EB_ZEILENKNOPF, A_LAUT, (uint8_t)(i + 1));
            }
        }
        return;
    }
    eb_knopf_neu(l, 201, UNTEN_Y, 94, TXT_ZURUECK, A_ZURUECK, 0);
    for (i = 0; i < (s->fenster == EB_FENSTER_LADEN ? eb_spielstand_plaetze(s) : EB_PLAETZE_HAND); i++) {
        eb_knopf *k = eb_knopf_neu(l, 2, (int16_t)(LISTE_Y - 1 + i * ZEILE), EB_FENSTER_BREITE - 4,
                                   EB_ZEILENKNOPF, A_PLATZ, i);

        k->hoehe = ZEILE;
        k->geht = (uint8_t)(s->fenster == EB_FENSTER_SPEICHERN || platz_brauchbar(s, i));
    }
}

static void platz_waehlen(eb_spiel *s, uint8_t platz)
{
    if (s->fenster == EB_FENSTER_LADEN) {
        const uint8_t frage = (uint8_t)(100 + platz);

        if (darf_weg(s, frage)) {
            laden(s, platz);
        }
        return;
    }
    /* Einen belegten Platz erst beim zweiten Klick überschreiben */
    if (s->plaetze[platz].zustand != EB_PLATZ_LEER && s->nachfrage != 100 + platz) {
        s->nachfrage = (uint8_t)(100 + platz);
        s->meldung = TXT_UEBERSCHREIBEN;
        s->meldung_gut = 0;
        return;
    }
    s->nachfrage = 0;
    s->meldung_gut = (uint8_t)(eb_spielstand_speichern(s, platz) == EB_STAND_OK);
    s->meldung = s->meldung_gut           ? TXT_GESPEICHERT
                 : s->ablage->ohne_auto ? TXT_DISKETTE_FEHLER
                                        : TXT_SPEICHERN_FEHLER;
}

void eb_menue_klick(eb_spiel *s)
{
    eb_knopfliste l;
    const eb_knopf *k;

    knoepfe_sammeln(s, &l);
    k = eb_knopf_klick(s, &l);
    if (k == 0 || !k->geht) {
        return;
    }
    /* Eine offene Frage gilt nur für denselben Knopf */
    if (s->nachfrage != (k->aktion == A_PLATZ ? 100 + k->wert : k->aktion)) {
        fragen_vergessen(s);
    }
    switch (k->aktion) {
    case A_WEITER:
        if (s->kein_spiel) {
            laden(s, eb_spielstand_neuester(s));
        } else {
            eb_menue_zurueck(s);
        }
        break;
    case A_NEU:
        if (darf_weg(s, A_NEU)) {
            neues_spiel(s);
        }
        break;
    case A_GEGNER:
        s->gegner = (uint8_t)((s->gegner + 1) % EB_MAX_FIRMEN);
        break;
    case A_STUFE: /* leicht, mittel, schwer */
        s->stufe = (uint8_t)((s->stufe + EB_STUFEN - 1) % EB_STUFEN);
        break;
    case A_SZENARIO:
        s->frei = (uint8_t)!s->frei;
        break;
    case A_LAUT:
        s->lautstaerke = k->wert;
        eb_klang(s, EB_KLANG_KASSE); /* zum Vergleichen */
        break;
    case A_SPEICHERN:
        eb_menue_oeffnen(s, EB_FENSTER_SPEICHERN);
        break;
    case A_LADEN:
        eb_menue_oeffnen(s, EB_FENSTER_LADEN);
        break;
    case A_BEENDEN:
        s->beenden = eb_menue_beenden(s);
        break;
    case A_PLATZ:
        platz_waehlen(s, k->wert);
        break;
    case A_ZURUECK:
        eb_menue_zurueck(s);
        break;
    default:
        break;
    }
}

/* --- Zeichnen --- */

static void datum_schreiben(const eb_blatt *b, const eb_platz *p, uint8_t *ziel, uint16_t groesse)
{
    const uint8_t *werte[3];
    uint8_t tag[8];
    uint8_t jahr[8];

    eb_text_nummer(p->tag, tag, sizeof(tag));
    eb_text_nummer(p->jahr, jahr, sizeof(jahr));
    werte[0] = tag;
    werte[1] = eb_blatt_txt(b, (uint16_t)(TXT_MONAT_01 + p->monat - 1));
    werte[2] = jahr;
    eb_text_einsetzen(eb_blatt_txt(b, TXT_DATUM), werte, 3, ziel, groesse);
}

static void meldung_zeichnen(const eb_blatt *b, int16_t y)
{
    const eb_spiel *s = b->s;

    if (s->meldung != 0) {
        eb_blatt_text(b, RAND, y, eb_blatt_txt(b, s->meldung),
                      s->meldung_gut ? EB_FARBE_LAUB : EB_FARBE_DACH);
    }
}

static void lautstaerke_zeichnen(const eb_blatt *b)
{
    uint8_t i;

    eb_blatt_text(b, 85, LAUT_Y + 2, eb_blatt_txt(b, TXT_LAUTSTAERKE), EB_FARBE_TEXT);
    for (i = 0; i < EB_LAUTSTAERKEN; i++) {
        const int16_t hoehe = (int16_t)(4 + 2 * i);

        eb_blatt_flaeche(b, (int16_t)(BALKEN_X + i * BALKEN_ABSTAND),
                         (int16_t)(LAUT_Y + 12 - hoehe), BALKEN_ABSTAND - 2, hoehe,
                         i < b->s->lautstaerke ? EB_FARBE_LAUB : EB_FARBE_GRAU);
    }
}

/* Unter dem Titel: womit "Weiterspielen" weitergeht */
static void menue_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    const uint8_t neuester = eb_spielstand_neuester(s);
    const uint8_t *werte[1];
    uint8_t datum[40];
    uint8_t t[80];

    if (s->meldung != 0) {
        meldung_zeichnen(b, 21);
    } else if (s->kein_spiel && neuester != EB_KEIN_PLATZ) {
        datum_schreiben(b, &s->plaetze[neuester], datum, sizeof(datum));
        werte[0] = datum;
        eb_text_einsetzen(eb_blatt_txt(b, TXT_LETZTER_STAND), werte, 1, t, sizeof(t));
        eb_blatt_text(b, RAND, 21, t, EB_FARBE_TEXT);
    }
}

static void plaetze_zeichnen(const eb_blatt *b, uint8_t anzahl)
{
    const eb_spiel *s = b->s;
    uint8_t i;

    eb_blatt_text(b, RAND, 18, eb_blatt_txt(b, TXT_SPALTE_PLATZ), EB_FARBE_TEXT);
    eb_blatt_text(b, 100, 18, eb_blatt_txt(b, TXT_SPALTE_DATUM), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 243, 18, eb_blatt_txt(b, TXT_SPALTE_KASSE), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 290, 18, eb_blatt_txt(b, TXT_SPALTE_ZUEGE), EB_FARBE_TEXT);
    eb_blatt_flaeche(b, RAND, 28, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
    for (i = 0; i < anzahl; i++) {
        const eb_platz *p = &s->plaetze[i];
        const int16_t y = (int16_t)(LISTE_Y + i * ZEILE);
        const uint8_t von_hand = (uint8_t)(i < EB_PLAETZE_HAND);
        const uint8_t farbe = platz_brauchbar(s, i) ? EB_FARBE_TEXT : EB_FARBE_GRAU;
        const uint8_t *werte[1];
        uint8_t nummer[8];
        uint8_t t[40];

        if ((i & 1) == 0) {
            eb_blatt_flaeche(b, 2, (int16_t)(y - 1), EB_FENSTER_BREITE - 4, ZEILE, EB_FARBE_WEISS);
        }
        eb_text_nummer((uint16_t)(von_hand ? i + 1 : i - EB_PLAETZE_HAND + 1), nummer,
                       sizeof(nummer));
        werte[0] = nummer;
        eb_text_einsetzen(eb_blatt_txt(b, von_hand ? TXT_PLATZ : TXT_PLATZ_AUTO), werte, 1, t,
                          sizeof(t));
        eb_blatt_text(b, RAND, y, t, farbe);
        if (p->zustand == EB_PLATZ_LEER) {
            eb_blatt_text(b, 100, y, eb_blatt_txt(b, TXT_PLATZ_LEER), farbe);
        } else if (p->zustand != EB_PLATZ_GUT) {
            eb_blatt_text(b, 100, y, eb_blatt_txt(b, (uint16_t)(TXT_STAND_1 + p->zustand - 1)),
                          farbe);
        } else {
            datum_schreiben(b, p, t, sizeof(t));
            eb_blatt_text(b, 100, y, t, farbe);
            eb_blatt_zahl(b, 243, y, p->kasse, farbe);
            eb_blatt_zahl(b, 290, y, p->zuege, farbe);
        }
    }
    meldung_zeichnen(b, UNTEN_Y + 2);
}

void eb_menue_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    uint16_t titel = TXT_TITEL_GANZ;
    eb_knopfliste l;

    if (s->fenster == EB_FENSTER_SPEICHERN) {
        titel = TXT_SPEICHERN;
    } else if (s->fenster == EB_FENSTER_LADEN) {
        titel = TXT_LADEN;
    }
    eb_blatt_rahmen(b, EB_FENSTER_BREITE, eb_fenster_hoehe(s), eb_blatt_txt(b, titel));
    if (s->fenster == EB_FENSTER_MENUE) {
        menue_zeichnen(b);
        if (s->mit_ton) {
            lautstaerke_zeichnen(b);
        }
    } else {
        plaetze_zeichnen(b, s->fenster == EB_FENSTER_LADEN ? eb_spielstand_plaetze(s) : EB_PLAETZE_HAND);
    }
    knoepfe_sammeln(s, &l);
    eb_knoepfe_zeichnen(b, &l);
}
