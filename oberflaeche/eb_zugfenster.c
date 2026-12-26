#include "eb_zugfenster.h"

#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_geld.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_kreuzung.h"
#include "eb_zeichnen.h"
#include "eb_zug.h"

#define RAND 5
#define KNOPF_Y 150
#define ZEILE 10
#define LISTE_Y 32
#define LISTE_ZEILEN 11
#define KAUF_Y 47
#define KAUF_ZEILE 12
#define KAUF_ZEILEN 8
#define KAUF_ZEILEN_MIT_BILD 4 /* so viele Loks gibt es höchstens zugleich */
#define WAGEN_Y 67
#define WAGEN_ZEILE 11
#define WAREN_ZEILEN 5 /* in zwei Spalten */
#define KEINE_MELDUNG 0

/* Was die Knöpfe tun */

#define A_ZUEGE 1
#define A_STRECKEN 2
#define A_KAUFFENSTER 3
#define A_SEITE 4
#define A_ZUG 5
#define A_BAHNHOF 6
#define A_KAUFEN 7
#define A_MEHR 8
#define A_WENIGER 9
#define A_UMSTELLEN 10
#define A_VERGESSEN 11
#define A_FAHRPLAN 12
#define A_VERKAUFEN 13
#define A_FERTIG 14
#define A_LETZTEN 15
#define A_ABBRECHEN 16

/* --- Züge und Bahnhöfe --- */

static uint8_t eigener_zug(const eb_spiel *s, uint8_t zug)
{
    return (uint8_t)(zug < EB_MAX_ZUEGE && s->welt->zuege[zug].besitzer == s->firma + 1);
}

static uint8_t eigener_bahnhof(const eb_spiel *s, uint8_t bahnhof)
{
    return (uint8_t)(bahnhof < EB_MAX_BAHNHOEFE
                     && s->welt->bahnhoefe[bahnhof].besitzer == s->firma + 1);
}

/* Nächster eigener Bahnhof nach (vor = 0) oder vor diesem, reihum */
static uint8_t anderer_bahnhof(const eb_spiel *s, uint8_t bahnhof, uint8_t vor)
{
    uint8_t b = bahnhof < EB_MAX_BAHNHOEFE ? bahnhof : EB_MAX_BAHNHOEFE - 1;
    uint8_t i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (vor) {
            b = (uint8_t)(b == 0 ? EB_MAX_BAHNHOEFE - 1 : b - 1);
        } else {
            b = (uint8_t)(b == EB_MAX_BAHNHOEFE - 1 ? 0 : b + 1);
        }
        if (eigener_bahnhof(s, b)) {
            return b;
        }
    }
    return EB_MAX_BAHNHOEFE;
}

static void bahnhofsname(const eb_spiel *s, uint8_t bahnhof, uint8_t *ziel, uint16_t groesse)
{
    const eb_bahnhof *bf = &s->welt->bahnhoefe[bahnhof];
    const uint8_t *werte[2];
    uint8_t x[8];
    uint8_t y[8];

    if (bf->stadt != EB_KEINE_STADT) {
        eb_text_einsetzen(eb_spiel_stadtname(s, bf->stadt), werte, 0, ziel, groesse);
        return;
    }
    eb_text_nummer((uint16_t)(bf->feld & 255), x, sizeof(x));
    eb_text_nummer((uint16_t)(bf->feld >> 8), y, sizeof(y));
    werte[0] = x;
    werte[1] = y;
    eb_text_einsetzen(eb_text(&s->texte, TXT_BAHNHOF_ORT), werte, 2, ziel, groesse);
}

static int32_t gewinn(const eb_zug *zug)
{
    return zug->einnahmen - zug->kosten;
}

static uint8_t gleicher_fahrplan(const eb_zug *a, const eb_zug *b)
{
    uint8_t ab, i;

    if (a->anzahl_halte != b->anzahl_halte) {
        return 0;
    }
    if (a->anzahl_halte == 0) {
        return 1;
    }
    for (ab = 0; ab < a->anzahl_halte; ab++) {
        for (i = 0; i < a->anzahl_halte; i++) {
            const uint8_t k = (uint8_t)(ab + i);

            if (a->halte[i] != b->halte[k < b->anzahl_halte ? k : k - b->anzahl_halte]) {
                break;
            }
        }
        if (i == a->anzahl_halte) {
            return 1;
        }
    }
    return 0;
}

uint8_t eb_zugfenster_strecken(const eb_spiel *s, eb_strecke *liste)
{
    const eb_zug *zuege = s->welt->zuege;
    uint8_t anzahl = 0;
    uint8_t i, k;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (!eigener_zug(s, i)) {
            continue;
        }
        for (k = 0; k < anzahl; k++) {
            if (gleicher_fahrplan(&zuege[i], &zuege[liste[k].erster])) {
                break;
            }
        }
        if (k == anzahl) {
            liste[k].gewinn = 0;
            liste[k].vorjahr = 0;
            liste[k].zuege = 0;
            liste[k].erster = i;
            anzahl++;
        }
        liste[k].gewinn += gewinn(&zuege[i]);
        liste[k].vorjahr += zuege[i].gewinn_vorjahr;
        liste[k].zuege++;
    }
    return anzahl;
}

/* Nummern der eigenen Züge der Reihe nach */
static uint8_t zuege_sammeln(const eb_spiel *s, uint8_t *liste)
{
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (eigener_zug(s, i)) {
            liste[anzahl++] = i;
        }
    }
    return anzahl;
}

/* --- Wagen: der Entwurf zählt je Ware --- */

static uint8_t warenzahl(const eb_spiel *s)
{
    const uint8_t anzahl = s->welt->daten->anzahl_waren;

    return anzahl < 2 * WAREN_ZEILEN ? anzahl : 2 * WAREN_ZEILEN;
}

static void entwurf_laden(eb_spiel *s)
{
    const eb_zug *zug = &s->welt->zuege[s->fenster_zug];
    const eb_auftrag *auftrag = &s->auftraege[s->fenster_zug];
    const uint8_t wartet = (uint8_t)(auftrag->art == EB_BEFEHL_ZUG_WAGEN);
    const uint8_t anzahl = wartet ? auftrag->anzahl : zug->anzahl_wagen;
    uint8_t i;

    for (i = 0; i < EB_MAX_WAREN; i++) {
        s->entwurf[i] = 0;
    }
    for (i = 0; i < anzahl; i++) {
        s->entwurf[wartet ? auftrag->liste[i] : zug->wagen[i]]++;
    }
}

static uint8_t entwurf_wagen(const eb_spiel *s)
{
    uint8_t summe = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_WAREN; i++) {
        summe = (uint8_t)(summe + s->entwurf[i]);
    }
    return summe;
}

/* Kosten des Umbaus. Ergebnis 0 = der Zug sieht schon so aus. Rechnet selbst,
   weil der Kern unterwegs keinen Preis nennt. */
static uint8_t entwurf_kosten(const eb_spiel *s, int32_t *kosten)
{
    const eb_zug *zug = &s->welt->zuege[s->fenster_zug];
    uint8_t anders = 0;
    uint8_t i, k;

    *kosten = 0;
    for (i = 0; i < s->welt->daten->anzahl_waren; i++) {
        uint8_t da = 0;

        for (k = 0; k < zug->anzahl_wagen; k++) {
            da = (uint8_t)(da + (zug->wagen[k] == i));
        }
        anders = (uint8_t)(anders | (da != s->entwurf[i]));
        if (s->entwurf[i] > da) {
            *kosten += (int32_t)(s->entwurf[i] - da) * s->welt->daten->waren[i].wagenpreis;
        }
    }
    return anders;
}

static uint16_t entwurf_tonnen(const eb_spiel *s)
{
    uint16_t summe = 0;
    uint8_t i;

    for (i = 0; i < s->welt->daten->anzahl_waren; i++) {
        summe = (uint16_t)(summe + (uint16_t)s->entwurf[i] * s->welt->daten->waren[i].gewicht);
    }
    return summe;
}

/* Bringt diese Ware auf dem Fahrplan Geld? Dazu muss ein Halt sie anbieten
   und ein anderer sie brauchen. Ohne Fahrplan gilt jede als möglich. */
static uint8_t ware_passt(const eb_spiel *s, const eb_zug *zug, uint8_t ware)
{
    const eb_welt *w = s->welt;
    uint8_t i, k;

    if (zug->anzahl_halte == 0) {
        return 1;
    }
    for (i = 0; i < zug->anzahl_halte; i++) {
        const uint8_t von = w->bahnhoefe[zug->halte[i]].stadt;

        for (k = 0; von != EB_KEINE_STADT && k < zug->anzahl_halte; k++) {
            const uint8_t nach = w->bahnhoefe[zug->halte[k]].stadt;

            if (nach != EB_KEINE_STADT && nach != von && w->staedte[von].angebot[ware] > 0
                && w->staedte[nach].bedarf[ware] > 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* --- Aufträge, die bis zum nächsten Halt warten --- */

/* In diesen Zuständen verliert der Zug beim Umstellen keine frische Ladung */
static uint8_t bereit(const eb_zug *zug)
{
    return (uint8_t)(zug->zustand == EB_ZUG_STEHT || zug->zustand == EB_ZUG_HAELT
                     || zug->zustand == EB_ZUG_OHNE_WEG);
}

static uint8_t auftrag_geben(eb_spiel *s, uint8_t zug)
{
    const eb_auftrag *a = &s->auftraege[zug];
    eb_befehl b = {0};
    uint8_t i;

    if (!bereit(&s->welt->zuege[zug])) {
        return EB_ZUG_UNTERWEGS;
    }
    b.tick = s->welt->tick;
    b.firma = s->firma;
    b.art = a->art;
    b.nummer = zug;
    b.anzahl = a->anzahl;
    for (i = 0; i < a->anzahl; i++) {
        b.liste[i] = a->liste[i];
    }
    return eb_welt_befehl(s->welt, &b);
}

static void auftrag_versuchen(eb_spiel *s, uint8_t zug)
{
    const uint8_t ergebnis = auftrag_geben(s, zug);

    if (ergebnis == EB_ZUG_UNTERWEGS) {
        return; /* bleibt vorgemerkt */
    }
    if (s->auftraege[zug].art == EB_BEFEHL_ZUG_VERKAUFEN && ergebnis == EB_OK) {
        eb_klang(s, EB_KLANG_KASSE);
        eb_spiel_zug_neu(s, zug);
    }
    s->auftraege[zug].art = 0;
    if (ergebnis != EB_OK && s->fenster_zug == zug) {
        s->meldung = (uint16_t)(TXT_GRUND_01 + ergebnis - 1);
    }
}

void eb_zugfenster_auftraege(eb_spiel *s)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (s->auftraege[i].art != 0) {
            if (eigener_zug(s, i)) {
                auftrag_versuchen(s, i);
            } else {
                s->auftraege[i].art = 0;
            }
            eb_fenster_pruefen(s);
        }
    }
}

static void umstellen(eb_spiel *s)
{
    eb_auftrag *a = &s->auftraege[s->fenster_zug];
    uint8_t i, k;

    a->art = EB_BEFEHL_ZUG_WAGEN;
    a->anzahl = 0;
    for (i = 0; i < EB_MAX_WAREN; i++) {
        for (k = 0; k < s->entwurf[i] && a->anzahl < EB_MAX_WAGEN; k++) {
            a->liste[a->anzahl++] = i;
        }
    }
    auftrag_versuchen(s, s->fenster_zug);
}

/* --- Öffnen und prüfen --- */

/* Holt ein Feld in die Mitte des freien Teils neben dem Fenster */
static void karte_zeigen(eb_spiel *s, uint8_t x, uint8_t y)
{
    const int16_t frei = eb_fenster_x(s);

    eb_ansicht_zentrieren(&s->ansicht, x, y);
    if (frei > 100) {
        eb_ansicht_schieben(&s->ansicht, (int16_t)((s->ansicht.breite - frei) / 2), 0);
    }
}

void eb_zugfenster_zug(eb_spiel *s, uint8_t zug, uint8_t zeigen)
{
    if (!eigener_zug(s, zug)) {
        return;
    }
    s->fenster = EB_FENSTER_ZUG;
    s->fenster_zug = zug;
    s->meldung = KEINE_MELDUNG;
    s->verkauf_fragen = 0;
    entwurf_laden(s);
    if (zeigen) {
        const uint16_t feld = s->welt->zuege[zug].feld;

        karte_zeigen(s, (uint8_t)(feld & 255), (uint8_t)(feld >> 8));
    }
}

void eb_zugfenster_pruefen(eb_spiel *s)
{
    uint8_t i;

    if ((s->fenster == EB_FENSTER_ZUG || s->fenster == EB_FENSTER_FAHRPLAN)
        && !eigener_zug(s, s->fenster_zug)) {
        s->fenster = EB_FENSTER_ZUEGE;
        s->fenster_seite = 0;
    }
    for (i = 0; i < s->anzahl_halte; i++) {
        if (!eigener_bahnhof(s, s->halte[i])) {
            s->anzahl_halte = 0; /* abgerissen: von vorn beginnen */
        }
    }
    if (s->fenster == EB_FENSTER_KAUF && !eigener_bahnhof(s, s->fenster_bahnhof)) {
        s->fenster_bahnhof = anderer_bahnhof(s, s->fenster_bahnhof, 0);
        if (s->fenster_bahnhof == EB_MAX_BAHNHOEFE) {
            s->fenster = EB_FENSTER_ZUEGE;
            s->fenster_seite = 0;
        }
    }
}

/* --- Fahrplan --- */

/* Führt ein Gleis dorthin? Vom letzten gewählten Halt, sonst vom Zug aus */
static uint8_t erreichbar(eb_spiel *s, uint8_t bahnhof)
{
    eb_welt *w = s->welt;
    const uint16_t ziel = w->bahnhoefe[bahnhof].feld;
    const uint16_t von = s->anzahl_halte > 0 ? w->bahnhoefe[s->halte[s->anzahl_halte - 1]].feld
                                             : w->zuege[s->fenster_zug].bis;

    /* Füllt höchstens den Zwischenspeicher der Wege, nie den Spielzustand */
    return (uint8_t)(von == ziel
                     || eb_netz_richtung(&w->netz, &w->karte, von, bahnhof, ziel)
                            != EB_KEINE_RICHTUNG);
}

/* 1 = Von diesem Feld führen eigene Gleise zum eigenen Bahnhof */
static uint8_t verbunden(eb_spiel *s, uint16_t feld, uint8_t bahnhof)
{
    eb_welt *w = s->welt;
    const uint16_t ziel = w->bahnhoefe[bahnhof].feld;
    uint8_t gleise = eb_kreuzung_gleise(w, feld, s->firma);
    uint8_t richtung = 0;
    uint16_t schritte;

    if (gleise == 0) {
        return 0;
    }
    while ((gleise >> richtung & 1) == 0) {
        richtung++;
    }
    /* Wege kennt das Netz nur ab Knoten: dem Gleis bis zum nächsten folgen */
    for (schritte = 0; schritte < 2000 && !eb_netz_feld_ist_knoten(&w->karte, feld); schritte++) {
        uint8_t weiter;

        feld = eb_netz_schritt(feld, richtung);
        weiter = eb_netz_weiter(w->karte.gleise[feld], richtung);
        richtung = weiter != 0 ? (uint8_t)(weiter - 1) : richtung; /* sonst Kreuzung */
    }
    return (uint8_t)(feld == ziel
                     || (eb_netz_feld_ist_knoten(&w->karte, feld)
                         && eb_netz_richtung(&w->netz, &w->karte, feld, bahnhof, ziel)
                                != EB_KEINE_RICHTUNG));
}

/* Endet ein eigenes Gleis direkt neben einem anderen, und nur eines von beiden führt
   zum Bahnhof? Ergebnis: das Gleisende oder EB_KEIN_FELD */
static uint16_t luecke_suchen(eb_spiel *s, uint8_t bahnhof)
{
    const eb_welt *w = s->welt;
    uint16_t i;
    uint8_t r;

    for (i = 0; i < w->netz.anzahl; i++) {
        const uint16_t feld = w->netz.feld[i];
        const uint8_t gleise = eb_kreuzung_gleise(w, feld, s->firma);
        uint8_t hin;

        if (gleise == 0 || (gleise & (gleise - 1)) != 0) {
            continue;
        }
        hin = verbunden(s, feld, bahnhof);
        for (r = 0; r < 8; r++) {
            const uint16_t nachbar = eb_karte_nachbar(feld, r);

            if (nachbar != EB_KEIN_FELD && eb_kreuzung_gleise(w, nachbar, s->firma) != 0
                && verbunden(s, nachbar, bahnhof) != hin) {
                return feld;
            }
        }
    }
    return EB_KEIN_FELD;
}

/* Endet direkt neben dem Bahnhof ein eigenes Gleis, das nicht an ihn anschließt? Dann
   nimmt der Zug vielleicht einen anderen Weg als gedacht */
static uint8_t loses_ende(const eb_spiel *s, uint8_t bahnhof)
{
    const eb_welt *w = s->welt;
    const uint16_t feld = w->bahnhoefe[bahnhof].feld;
    const uint8_t hier = eb_kreuzung_gleise(w, feld, s->firma);
    uint8_t r;

    for (r = 0; r < 8; r++) {
        const uint16_t nachbar = eb_karte_nachbar(feld, r);
        uint8_t gleise;

        if (nachbar == EB_KEIN_FELD || (hier >> r & 1) != 0) {
            continue;
        }
        gleise = eb_kreuzung_gleise(w, nachbar, s->firma);
        if (gleise != 0 && (gleise & (gleise - 1)) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Zeigt die Lücke ganz nah, von weitem ist sie nicht zu erkennen */
static void ohne_gleis(eb_spiel *s, uint8_t bahnhof)
{
    const uint16_t feld = luecke_suchen(s, bahnhof);

    s->meldung = TXT_KEIN_GLEIS_HIN;
    if (feld != EB_KEIN_FELD) {
        s->meldung = TXT_GLEISLUECKE;
        while (s->ansicht.stufe < EB_STUFE_NAH) {
            eb_ansicht_zoom(&s->ansicht, 1);
        }
        /* Das Fenster liegt am unteren Rand, die Mitte ist frei */
        eb_ansicht_zentrieren(&s->ansicht, (uint8_t)(feld & 255), (uint8_t)(feld >> 8));
    }
}

void eb_zugfenster_halt(eb_spiel *s, uint8_t bahnhof)
{
    s->meldung = KEINE_MELDUNG;
    if (!eigener_bahnhof(s, bahnhof)) {
        return;
    }
    if (s->anzahl_halte > 0 && s->halte[s->anzahl_halte - 1] == bahnhof) {
        s->meldung = TXT_HALT_DOPPELT;
    } else if (s->anzahl_halte >= EB_MAX_HALTE) {
        s->meldung = TXT_HALTE_VOLL;
    } else if (!erreichbar(s, bahnhof)) {
        ohne_gleis(s, bahnhof);
    } else {
        s->halte[s->anzahl_halte++] = bahnhof;
        if (loses_ende(s, bahnhof)) {
            s->meldung = TXT_LOSES_ENDE; /* nur ein Hinweis, der Halt gilt */
        }
    }
}

static void fahrplan_fertig(eb_spiel *s)
{
    eb_befehl b = {0};
    uint8_t ergebnis, i;

    b.tick = s->welt->tick;
    b.firma = s->firma;
    b.art = EB_BEFEHL_ZUG_FAHRPLAN;
    b.nummer = s->fenster_zug;
    b.anzahl = s->anzahl_halte;
    /* Der Fahrplan beginnt ohnehin von vorn. Wer zum Schluss wieder den ersten
       Halt anklickt, meint dasselbe. */
    if (b.anzahl > 1 && s->halte[0] == s->halte[b.anzahl - 1]) {
        b.anzahl--;
    }
    if (b.anzahl < 2) {
        s->meldung = TXT_FAHRPLAN_KURZ;
        return;
    }
    for (i = 0; i < b.anzahl; i++) {
        b.liste[i] = s->halte[i];
    }
    ergebnis = eb_welt_befehl(s->welt, &b);
    if (ergebnis == EB_OK) {
        eb_zugfenster_zug(s, s->fenster_zug, 0);
    } else {
        s->meldung = (uint16_t)(TXT_GRUND_01 + ergebnis - 1);
    }
}

uint8_t eb_zugfenster_halte(const eb_spiel *s, const uint8_t **halte)
{
    if (s->fenster == EB_FENSTER_FAHRPLAN) {
        *halte = s->halte;
        return s->anzahl_halte;
    }
    if (s->fenster == EB_FENSTER_ZUG) {
        *halte = s->welt->zuege[s->fenster_zug].halte;
        return s->welt->zuege[s->fenster_zug].anzahl_halte;
    }
    return 0;
}

/* --- Knöpfe der einzelnen Fenster --- */

static uint8_t kauf_vorschau(const eb_spiel *s, uint8_t lok, eb_befehl *b)
{
    const uint16_t feld = s->welt->bahnhoefe[s->fenster_bahnhof].feld;
    const eb_befehl leer = {0};
    int32_t kosten;

    *b = leer;
    b->tick = s->welt->tick;
    b->firma = s->firma;
    b->art = EB_BEFEHL_ZUG_KAUFEN;
    b->x = (uint8_t)(feld & 255);
    b->y = (uint8_t)(feld >> 8);
    b->wert = lok;
    return eb_welt_vorschau(s->welt, b, &kosten);
}

/* Loks, die es in diesem Jahr gibt */
static uint8_t loks_sammeln(const eb_spiel *s, uint8_t *liste)
{
    const eb_spieldaten *d = s->welt->daten;
    const uint16_t jahr = s->welt->datum.jahr;
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < d->anzahl_lokarten && anzahl < KAUF_ZEILEN; i++) {
        if (d->lokarten[i].ab_jahr <= jahr && d->lokarten[i].bis_jahr >= jahr) {
            liste[anzahl++] = i;
        }
    }
    return anzahl;
}

static void knoepfe_liste(const eb_spiel *s, eb_knopfliste *l)
{
    uint8_t nummern[EB_MAX_ZUEGE];
    eb_strecke strecken[EB_MAX_ZUEGE];
    const uint8_t anzahl = s->fenster == EB_FENSTER_ZUEGE ? zuege_sammeln(s, nummern)
                                                          : eb_zugfenster_strecken(s, strecken);
    const uint8_t ab = (uint8_t)(s->fenster_seite * LISTE_ZEILEN);
    uint8_t i;

    eb_knopf_neu(l, RAND, KNOPF_Y, 92, TXT_ZUG_KAUFEN, A_KAUFFENSTER, 0)->geht =
        (uint8_t)(anderer_bahnhof(s, 0, 0) != EB_MAX_BAHNHOEFE);
    if (anzahl > LISTE_ZEILEN) {
        eb_knopf_neu(l, 262, KNOPF_Y, 15, TXT_ZEICHEN_ZURUECK, A_SEITE, (uint8_t)(s->fenster_seite - 1))
            ->geht = (uint8_t)(s->fenster_seite > 0);
        eb_knopf_neu(l, 280, KNOPF_Y, 15, TXT_ZEICHEN_VOR, A_SEITE, (uint8_t)(s->fenster_seite + 1))->geht =
            (uint8_t)(anzahl > ab + LISTE_ZEILEN);
    }
    for (i = 0; s->fenster == EB_FENSTER_ZUEGE && i < LISTE_ZEILEN && ab + i < anzahl; i++) {
        eb_knopf_neu(l, 2, (int16_t)(LISTE_Y - 1 + i * ZEILE), EB_FENSTER_BREITE - 4, EB_ZEILENKNOPF, A_ZUG,
            nummern[ab + i])
            ->hoehe = ZEILE;
    }
}

static void knoepfe_kauf(const eb_spiel *s, eb_knopfliste *l)
{
    uint8_t loks[KAUF_ZEILEN];
    const uint8_t anzahl = loks_sammeln(s, loks);
    eb_befehl b;
    uint8_t i;

    if (anderer_bahnhof(s, s->fenster_bahnhof, 0) != s->fenster_bahnhof) {
        eb_knopf_neu(l, 262, 16, 15, TXT_ZEICHEN_ZURUECK, A_BAHNHOF, 1);
        eb_knopf_neu(l, 280, 16, 15, TXT_ZEICHEN_VOR, A_BAHNHOF, 0);
    }
    for (i = 0; i < anzahl; i++) {
        eb_knopf *k = eb_knopf_neu(l, 247, (int16_t)(KAUF_Y - 2 + i * KAUF_ZEILE), 48, TXT_KAUFEN, A_KAUFEN,
                       loks[i]);

        k->hoehe = KAUF_ZEILE;
        k->geht = (uint8_t)(kauf_vorschau(s, loks[i], &b) == EB_OK);
    }
}

static void knoepfe_zug(const eb_spiel *s, eb_knopfliste *l)
{
    const uint8_t voll = (uint8_t)(entwurf_wagen(s) >= EB_MAX_WAGEN);
    const uint8_t wartet = (uint8_t)(s->auftraege[s->fenster_zug].art != 0);
    int32_t kosten;
    uint8_t i;

    for (i = 0; i < warenzahl(s); i++) {
        const int16_t x = i < WAREN_ZEILEN ? 88 : 236;
        const int16_t y =
            (int16_t)(WAGEN_Y + (i < WAREN_ZEILEN ? i : i - WAREN_ZEILEN) * WAGEN_ZEILE);
        eb_knopf *k = eb_knopf_neu(l, x, y, 15, TXT_ZEICHEN_MINUS, A_WENIGER, i);

        k->hoehe = WAGEN_ZEILE;
        k->geht = (uint8_t)(s->entwurf[i] > 0);
        k = eb_knopf_neu(l, (int16_t)(x + 32), y, 15, TXT_ZEICHEN_PLUS, A_MEHR, i);
        k->hoehe = WAGEN_ZEILE;
        k->geht = (uint8_t)!voll;
    }
    if (wartet) {
        eb_knopf_neu(l, RAND, KNOPF_Y, 94, TXT_AUFTRAG_VERGESSEN, A_VERGESSEN, 0);
    } else {
        eb_knopf_neu(l, RAND, KNOPF_Y, 94, TXT_WAGEN_UMSTELLEN, A_UMSTELLEN, 0)->geht =
            entwurf_kosten(s, &kosten);
    }
    eb_knopf_neu(l, 103, KNOPF_Y, 94, TXT_FAHRPLAN_AENDERN, A_FAHRPLAN, 0);
    eb_knopf_neu(l, 201, KNOPF_Y, 94, s->verkauf_fragen ? TXT_WIRKLICH_VERKAUFEN : TXT_VERKAUFEN,
        A_VERKAUFEN, 0)
        ->geht = (uint8_t)(s->auftraege[s->fenster_zug].art != EB_BEFEHL_ZUG_VERKAUFEN);
}

static void knoepfe_sammeln(const eb_spiel *s, eb_knopfliste *l)
{
    l->anzahl = 0;
    switch (s->fenster) {
    case EB_FENSTER_ZUEGE:
    case EB_FENSTER_STRECKEN:
        knoepfe_liste(s, l);
        break;
    case EB_FENSTER_KAUF:
        knoepfe_kauf(s, l);
        break;
    case EB_FENSTER_ZUG:
        knoepfe_zug(s, l);
        break;
    default:
        eb_knopf_neu(l, RAND, 41, 94, TXT_FERTIG, A_FERTIG, 0)->geht = (uint8_t)(s->anzahl_halte > 1);
        eb_knopf_neu(l, 103, 41, 94, TXT_LETZTEN_ENTFERNEN, A_LETZTEN, 0)->geht =
            (uint8_t)(s->anzahl_halte > 0);
        eb_knopf_neu(l, 201, 41, 94, TXT_ABBRECHEN, A_ABBRECHEN, 0);
        break;
    }
    /* Reiter im Titel: überall außer beim Fahrplan */
    if (s->fenster != EB_FENSTER_FAHRPLAN) {
        eb_knopf_neu(l, 170, 0, 58, TXT_REITER_ZUEGE, A_ZUEGE, 0)->hoehe = EB_TITEL_HOEHE + 1;
        eb_knopf_neu(l, 228, 0, 58, TXT_REITER_STRECKEN, A_STRECKEN, 0)->hoehe = EB_TITEL_HOEHE + 1;
    }
}

/* --- Anklicken --- */

static void lok_kaufen(eb_spiel *s, uint8_t lok)
{
    eb_befehl b;
    uint8_t frei = 0;

    if (kauf_vorschau(s, lok, &b) != EB_OK) {
        return;
    }
    /* Der Kern nimmt den ersten freien Platz */
    while (frei < EB_MAX_ZUEGE - 1 && s->welt->zuege[frei].besitzer != 0) {
        frei++;
    }
    if (eb_welt_befehl(s->welt, &b) == EB_OK) {
        eb_klang(s, EB_KLANG_KASSE);
        s->auftraege[frei].art = 0;
        eb_spiel_zug_neu(s, frei);
        eb_zugfenster_zug(s, frei, 1);
    }
}

static void verkaufen(eb_spiel *s)
{
    if (!s->verkauf_fragen) {
        s->verkauf_fragen = 1;
        return;
    }
    s->verkauf_fragen = 0;
    s->auftraege[s->fenster_zug].art = EB_BEFEHL_ZUG_VERKAUFEN;
    s->auftraege[s->fenster_zug].anzahl = 0;
    auftrag_versuchen(s, s->fenster_zug);
    eb_fenster_pruefen(s);
}

void eb_zugfenster_klick(eb_spiel *s)
{
    eb_knopfliste l;
    const eb_knopf *k;

    knoepfe_sammeln(s, &l);
    k = eb_knopf_klick(s, &l);
    if (k == 0 || !k->geht) {
        return;
    }
    s->meldung = KEINE_MELDUNG;
    if (k->aktion != A_VERKAUFEN) {
        s->verkauf_fragen = 0;
    }
    switch (k->aktion) {
    case A_ZUEGE:
    case A_STRECKEN:
        s->fenster = k->aktion == A_ZUEGE ? EB_FENSTER_ZUEGE : EB_FENSTER_STRECKEN;
        s->fenster_seite = 0;
        break;
    case A_KAUFFENSTER:
        eb_fenster_oeffnen(s, EB_FENSTER_KAUF, EB_KEINE_STADT, s->fenster_bahnhof);
        break;
    case A_SEITE:
        s->fenster_seite = k->wert;
        break;
    case A_ZUG:
        eb_zugfenster_zug(s, k->wert, 1);
        break;
    case A_BAHNHOF:
        s->fenster_bahnhof = anderer_bahnhof(s, s->fenster_bahnhof, k->wert);
        break;
    case A_KAUFEN:
        lok_kaufen(s, k->wert);
        break;
    case A_MEHR:
    case A_WENIGER:
        s->auftraege[s->fenster_zug].art = 0; /* neuer Entwurf, alter Auftrag weg */
        s->entwurf[k->wert] =
            (uint8_t)(k->aktion == A_MEHR ? s->entwurf[k->wert] + 1 : s->entwurf[k->wert] - 1);
        break;
    case A_UMSTELLEN:
        umstellen(s);
        break;
    case A_VERGESSEN:
        s->auftraege[s->fenster_zug].art = 0;
        entwurf_laden(s);
        break;
    case A_FAHRPLAN:
        s->fenster = EB_FENSTER_FAHRPLAN;
        s->anzahl_halte = 0;
        break;
    case A_VERKAUFEN:
        verkaufen(s);
        break;
    case A_FERTIG:
        fahrplan_fertig(s);
        break;
    case A_LETZTEN:
        s->anzahl_halte--;
        break;
    case A_ABBRECHEN:
        s->fenster = EB_FENSTER_ZUG;
        break;
    default:
        break;
    }
}

/* --- Zeichnen --- */

static void zeile(const eb_blatt *b, int16_t y, uint16_t nummer, const uint8_t *eins,
                  const uint8_t *zwei, const uint8_t *drei, uint8_t farbe)
{
    const uint8_t *werte[3];
    uint8_t t[90];

    werte[0] = eins;
    werte[1] = zwei;
    werte[2] = drei;
    eb_text_einsetzen(eb_blatt_txt(b, nummer), werte, 3, t, sizeof(t));
    eb_blatt_text(b, RAND, y, t, farbe);
}

/* Anfang und erstes Ziel, bei mehr Halten steht dahinter, wie viele noch kommen */
static void strecke_schreiben(const eb_blatt *b, int16_t y, const eb_zug *zug)
{
    uint8_t von[40];
    uint8_t nach[40];
    uint8_t mehr[4];
    uint8_t t[90];
    const uint8_t *werte[3];

    if (zug->anzahl_halte < 2) {
        eb_blatt_text(b, 32, y, eb_blatt_txt(b, TXT_OHNE_FAHRPLAN), EB_FARBE_GRAU);
        return;
    }
    bahnhofsname(b->s, zug->halte[0], von, sizeof(von));
    bahnhofsname(b->s, zug->halte[1], nach, sizeof(nach));
    eb_text_nummer((uint16_t)(zug->anzahl_halte - 2), mehr, sizeof(mehr));
    werte[0] = von;
    werte[1] = nach;
    werte[2] = mehr;
    eb_text_einsetzen(eb_blatt_txt(b, zug->anzahl_halte > 2 ? TXT_STRECKE_WEITER : TXT_STRECKE),
                      werte, 3, t, sizeof(t));
    eb_blatt_text(b, 32, y, t, EB_FARBE_TEXT);
}

static uint8_t geldfarbe(int32_t betrag)
{
    return betrag < 0 ? EB_FARBE_DACH : EB_FARBE_TEXT;
}

static uint8_t zustandsfarbe(const eb_zug *zug)
{
    if (zug->zustand == EB_ZUG_STEHT || zug->zustand == EB_ZUG_OHNE_WEG) {
        return EB_FARBE_DACH;
    }
    return zug->zustand == EB_ZUG_WARTET ? EB_FARBE_GRAU : EB_FARBE_LAUB;
}

static void liste_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    const uint8_t zuege = (uint8_t)(s->fenster == EB_FENSTER_ZUEGE);
    uint8_t nummern[EB_MAX_ZUEGE];
    eb_strecke strecken[EB_MAX_ZUEGE];
    const uint8_t anzahl =
        zuege ? zuege_sammeln(s, nummern) : eb_zugfenster_strecken(s, strecken);
    const uint8_t ab = (uint8_t)(s->fenster_seite * LISTE_ZEILEN);
    uint8_t i;

    eb_blatt_text(b, RAND, 18, eb_blatt_txt(b, zuege ? TXT_SPALTE_ZUG : TXT_SPALTE_ZUEGE),
                  EB_FARBE_TEXT);
    eb_blatt_text(b, 32, 18, eb_blatt_txt(b, TXT_SPALTE_STRECKE), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 243, 18, eb_blatt_txt(b, TXT_SPALTE_GEWINN), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 294, 18, eb_blatt_txt(b, TXT_SPALTE_VORJAHR), EB_FARBE_TEXT);
    eb_blatt_flaeche(b, RAND, 28, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
    if (anzahl == 0) {
        eb_blatt_text(b, RAND, LISTE_Y + 4, eb_blatt_txt(b, TXT_KEINE_ZUEGE), EB_FARBE_TEXT);
    }
    for (i = 0; i < LISTE_ZEILEN && ab + i < anzahl; i++) {
        const int16_t y = (int16_t)(LISTE_Y + i * ZEILE);
        const eb_strecke *st = &strecken[ab + i];
        const eb_zug *zug = &s->welt->zuege[zuege ? nummern[ab + i] : st->erster];
        const int32_t jetzt = zuege ? gewinn(zug) : st->gewinn;
        const int32_t vorher = zuege ? zug->gewinn_vorjahr : st->vorjahr;

        if ((i & 1) == 0) {
            eb_blatt_flaeche(b, 2, (int16_t)(y - 1), EB_FENSTER_BREITE - 4, ZEILE, EB_FARBE_WEISS);
        }
        eb_blatt_zahl(b, 18, y, zuege ? nummern[ab + i] + 1 : st->zuege, EB_FARBE_TEXT);
        if (zuege) {
            eb_blatt_flaeche(b, 22, (int16_t)(y + 1), 6, 6, zustandsfarbe(zug));
        }
        strecke_schreiben(b, y, zug);
        eb_blatt_zahl(b, 243, y, jetzt, geldfarbe(jetzt));
        eb_blatt_zahl(b, 294, y, vorher, geldfarbe(vorher));
    }
}

static void kauf_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    uint8_t name[40];
    uint8_t loks[KAUF_ZEILEN];
    const uint8_t anzahl = loks_sammeln(s, loks);
    uint8_t grund = EB_OK;
    uint8_t i;

    bahnhofsname(s, s->fenster_bahnhof, name, sizeof(name));
    zeile(b, 18, TXT_KAUF_BAHNHOF, name, name, name, EB_FARBE_TEXT);
    eb_blatt_text(b, RAND, 33, eb_blatt_txt(b, TXT_SPALTE_LOK), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 98, 33, eb_blatt_txt(b, TXT_SPALTE_TEMPO), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 146, 33, eb_blatt_txt(b, TXT_SPALTE_ZUGKRAFT), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 196, 33, eb_blatt_txt(b, TXT_SPALTE_KOSTEN), EB_FARBE_TEXT);
    eb_blatt_rechts(b, 241, 33, eb_blatt_txt(b, TXT_SPALTE_PREIS), EB_FARBE_TEXT);
    eb_blatt_flaeche(b, RAND, 43, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);
    for (i = 0; i < anzahl; i++) {
        const eb_lokart *lok = &s->welt->daten->lokarten[loks[i]];
        const int16_t y = (int16_t)(KAUF_Y + i * KAUF_ZEILE);
        eb_befehl befehl;

        eb_blatt_text(b, RAND, y, eb_blatt_txt(b, eb_texte_loks[loks[i]]), EB_FARBE_TEXT);
        eb_blatt_zahl(b, 98, y, lok->tempo, EB_FARBE_TEXT);
        eb_blatt_zahl(b, 146, y, lok->zugkraft, EB_FARBE_TEXT);
        eb_blatt_zahl(b, 196, y, lok->unterhalt, EB_FARBE_TEXT);
        eb_blatt_zahl(b, 241, y, lok->preis, EB_FARBE_TEXT);
        if (grund == EB_OK) {
            grund = kauf_vorschau(s, loks[i], &befehl);
        }
    }
    if (grund == EB_ZU_WENIG_GELD) {
        eb_blatt_text(b, RAND, KNOPF_Y + 2, eb_blatt_txt(b, TXT_KASSE_REICHT_NICHT),
                      EB_FARBE_DACH);
    } else if (grund != EB_OK) {
        eb_blatt_text(b, RAND, KNOPF_Y + 2, eb_blatt_txt(b, (uint16_t)(TXT_GRUND_01 + grund - 1)),
                      EB_FARBE_DACH);
    } else {
        eb_blatt_text(b, RAND, KNOPF_Y + 2, eb_blatt_txt(b, TXT_KAUF_HINWEIS), EB_FARBE_TEXT);
    }
}

static void zustand_schreiben(const eb_spiel *s, uint8_t nummer, uint8_t *ziel, uint16_t groesse)
{
    const eb_zug *zug = &s->welt->zuege[nummer];
    const uint8_t *werte[1];
    uint16_t text = (uint16_t)(TXT_ZUSTAND_0 + zug->zustand);
    uint8_t name[40];

    name[0] = 0;
    if (zug->anzahl_halte > 0) {
        bahnhofsname(s, zug->halte[zug->halt], name, sizeof(name));
    } else {
        text = zug->anzahl_wagen == 0 ? TXT_ZUG_NEU : TXT_ZUSTAND_0;
    }
    werte[0] = name;
    eb_text_einsetzen(eb_text(&s->texte, text), werte, 1, ziel, groesse);
}

/* Oberste Zeile: das Wichtigste zuerst */
static void zug_meldung(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    const uint8_t auftrag = s->auftraege[s->fenster_zug].art;
    uint8_t t[90];
    uint8_t zahl[16];

    if (s->verkauf_fragen) {
        eb_text_zahl(&s->texte, eb_geld_zugwert(s->welt, &s->welt->zuege[s->fenster_zug]), zahl,
                     sizeof(zahl));
        zeile(b, 18, TXT_VERKAUF_BRINGT, zahl, zahl, zahl, EB_FARBE_DACH);
    } else if (s->meldung != KEINE_MELDUNG) {
        eb_text_zahl(&s->texte, s->welt->firmen[s->firma].kasse, zahl, sizeof(zahl));
        eb_blatt_text(b, RAND, 18,
                      eb_blatt_txt(b, s->meldung == TXT_GRUND_09 ? TXT_KASSE_REICHT_NICHT
                                                                 : s->meldung),
                      EB_FARBE_DACH);
    } else if (auftrag != 0) {
        eb_blatt_text(b, RAND, 18,
                      eb_blatt_txt(b, auftrag == EB_BEFEHL_ZUG_WAGEN ? TXT_WARTET_UMSTELLEN
                                                                     : TXT_WARTET_VERKAUF),
                      EB_FARBE_LAUB);
    } else {
        zustand_schreiben(s, s->fenster_zug, t, sizeof(t));
        eb_blatt_text(b, RAND, 18, t, EB_FARBE_TEXT);
    }
}

static void geldzeile(const eb_blatt *b, int16_t y, uint16_t text, int32_t eins, int32_t zwei)
{
    uint8_t a[16];
    uint8_t c[16];

    eb_text_zahl(&b->s->texte, eins, a, sizeof(a));
    eb_text_zahl(&b->s->texte, zwei, c, sizeof(c));
    zeile(b, y, text, a, c, c, EB_FARBE_TEXT);
}

/* Halte hintereinander, notfalls in zwei Zeilen */
static void halte_schreiben(const eb_blatt *b, int16_t y, const uint8_t *halte, uint8_t anzahl)
{
    int16_t x = RAND;
    uint8_t i;

    for (i = 0; i < anzahl; i++) {
        uint8_t name[40];
        uint8_t nummer[4];
        uint8_t t[50];
        const uint8_t *werte[2];

        bahnhofsname(b->s, halte[i], name, sizeof(name));
        eb_text_nummer((uint16_t)(i + 1), nummer, sizeof(nummer));
        werte[0] = nummer;
        werte[1] = name;
        eb_text_einsetzen(eb_blatt_txt(b, TXT_HALT), werte, 2, t, sizeof(t));
        if (i == EB_MAX_HALTE / 2) {
            x = RAND;
            y = (int16_t)(y + 10);
        }
        eb_blatt_text(b, x, y, t, EB_FARBE_TEXT);
        x = (int16_t)(x + 98);
    }
}

static void zug_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    const eb_zug *zug = &s->welt->zuege[s->fenster_zug];
    const eb_lokart *lok = &s->welt->daten->lokarten[zug->lokart];
    const uint16_t tonnen = entwurf_tonnen(s);
    uint8_t wagen[16];
    uint8_t last[8];
    uint8_t tempo[8];
    int32_t kosten;
    const uint8_t anders = entwurf_kosten(s, &kosten);
    uint8_t i;

    zug_meldung(b);
    geldzeile(b, 29, TXT_ZUG_JAHR, zug->einnahmen, zug->kosten);
    geldzeile(b, 40, TXT_ZUG_GEWINN, gewinn(zug), zug->gewinn_vorjahr);
    eb_blatt_flaeche(b, RAND, 51, EB_FENSTER_BREITE - 2 * RAND, 1, EB_FARBE_TEXT);

    /* Voll beladen zu schwer? Dann steht das Tempo in Rot. */
    eb_text_zahl(&s->texte, anders ? kosten : entwurf_wagen(s), wagen, sizeof(wagen));
    eb_text_nummer(tonnen, last, sizeof(last));
    eb_text_nummer(eb_zug_tempo(s->welt->daten, lok, tonnen, 0), tempo, sizeof(tempo));
    zeile(b, 55, anders ? TXT_WAGEN_KOSTEN : TXT_WAGEN_STAND, wagen, last, tempo,
          tonnen > lok->zugkraft ? EB_FARBE_DACH : EB_FARBE_TEXT);
    for (i = 0; i < warenzahl(s); i++) {
        const uint8_t rechts = (uint8_t)(i >= WAREN_ZEILEN);
        const int16_t x = rechts ? 153 : RAND;
        const int16_t y =
            (int16_t)(WAGEN_Y + 1 + (rechts ? i - WAREN_ZEILEN : i) * WAGEN_ZEILE);
        const uint8_t farbe = ware_passt(s, zug, i) ? EB_FARBE_TEXT : EB_FARBE_GRAU;

        eb_blatt_text(b, x, y, eb_blatt_txt(b, eb_texte_waren[i]), farbe);
        eb_blatt_zahl(b, (int16_t)(x + 109), y, s->entwurf[i], farbe);
    }
    if (zug->anzahl_halte == 0) {
        eb_blatt_text(b, RAND, 127, eb_blatt_txt(b, TXT_OHNE_FAHRPLAN), EB_FARBE_GRAU);
    } else {
        halte_schreiben(b, 127, zug->halte, zug->anzahl_halte);
    }
}

static void fahrplan_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;

    if (s->meldung != KEINE_MELDUNG) {
        eb_blatt_text(b, RAND, 17, eb_blatt_txt(b, s->meldung), EB_FARBE_DACH);
        if (s->anzahl_halte > EB_MAX_HALTE / 2) {
            return; /* die Zeilen der Halte brauchen denselben Platz */
        }
        halte_schreiben(b, 28, s->halte, s->anzahl_halte);
    } else if (s->anzahl_halte == 0) {
        eb_blatt_text(b, RAND, 17, eb_blatt_txt(b, TXT_FAHRPLAN_HINWEIS), EB_FARBE_TEXT);
    } else {
        halte_schreiben(b, 17, s->halte, s->anzahl_halte);
    }
}

/* Lok in der Zeile unter der Maus, sonst die neueste */
uint8_t eb_zugfenster_lokwahl(const eb_spiel *s)
{
    uint8_t loks[KAUF_ZEILEN];
    const uint8_t anzahl = loks_sammeln(s, loks);
    const int16_t zeile_y = (int16_t)(s->ansicht.maus_y - eb_fenster_y(s) - KAUF_Y + 1);

    if (anzahl == 0) {
        return EB_KEINE_LOK;
    }
    if (s->ansicht.maus_x >= eb_fenster_x(s) && zeile_y >= 0 && zeile_y < anzahl * KAUF_ZEILE) {
        return loks[zeile_y / KAUF_ZEILE];
    }
    return loks[anzahl - 1];
}

static void kaufbild_zeichnen(const eb_blatt *b)
{
    const uint8_t wahl = eb_zugfenster_lokwahl(b->s);
    const int16_t unten = eb_fenster_bildhoehe(b->s);
    int16_t x = b->x;
    int16_t oben = (int16_t)(b->y + EB_FENSTER_HOEHE + eb_fenster_bildabstand(b->s));
    int16_t breite = EB_FENSTER_BREITE;
    int16_t hoehe = unten;

    if (wahl == EB_KEINE_LOK) {
        return;
    }
    if (unten == 0) { /* im Fenster, wenn unter den Zeilen noch Platz ist */
        uint8_t loks[KAUF_ZEILEN];

        if (loks_sammeln(b->s, loks) > KAUF_ZEILEN_MIT_BILD) {
            return;
        }
        x = (int16_t)(x + RAND);
        oben = (int16_t)(b->y + KAUF_Y + KAUF_ZEILEN_MIT_BILD * KAUF_ZEILE);
        breite = EB_FENSTER_BREITE - 2 * RAND;
        hoehe = EB_BILDHOEHE_KLEIN;
    }
    if (!eb_zeichne_schmuck(EB_SCHMUCK_SZENE, x, oben, breite, hoehe, 0)) {
        return;
    }
    (void)eb_zeichne_schmuck(EB_SCHMUCK_LOK, (int16_t)(b->x + 210),
                             (int16_t)(oben + hoehe - (unten > EB_BILDHOEHE_KLEIN ? 12 : 9)), 0, 0,
                             wahl);
    eb_schild((int16_t)(x + 8), (int16_t)(oben + 8),
              (int16_t)(eb_text_breite(eb_blatt_txt(b, eb_texte_loks[wahl])) + 9), 13,
              EB_FARBE_TEXT);
    eb_zeichne_text((int16_t)(x + 12), (int16_t)(oben + 10), eb_blatt_txt(b, eb_texte_loks[wahl]),
                    EB_FARBE_TEXT);
}

/* Unter dem Fenster, wenn Platz ist: der Zug von der Seite */
static void zugbild_zeichnen(const eb_blatt *b)
{
    const eb_zug *zug = &b->s->welt->zuege[b->s->fenster_zug];
    const int16_t oben = (int16_t)(b->y + EB_FENSTER_HOEHE + eb_fenster_bildabstand(b->s));
    const int16_t hoehe = eb_fenster_bildhoehe(b->s);
    const int16_t schiene = (int16_t)(oben + hoehe - (hoehe > EB_BILDHOEHE_KLEIN ? 12 : 9));
    int16_t x = (int16_t)(b->x + EB_FENSTER_BREITE - 12);
    uint8_t i;

    if (hoehe == 0
        || !eb_zeichne_schmuck(EB_SCHMUCK_SZENE, b->x, oben, EB_FENSTER_BREITE, hoehe, 0)) {
        return;
    }
    x = (int16_t)(x - eb_zeichne_schmuck(EB_SCHMUCK_LOK, x, schiene, 0, 0, zug->lokart));
    for (i = 0; i < zug->anzahl_wagen; i++) {
        if (x < b->x + 32) {
            break; /* Der Rest steht außerhalb des Bilds */
        }
        x = (int16_t)(x - eb_zeichne_schmuck(EB_SCHMUCK_WAGEN, x, schiene, 0, 0,
                                             (uint16_t)(zug->wagen[i]
                                                        | (zug->ladung[i] > 0 ? 0 : 256))));
    }
}

void eb_zugfenster_zeichnen(const eb_blatt *b)
{
    const eb_spiel *s = b->s;
    const eb_zug *zug = &s->welt->zuege[s->fenster_zug < EB_MAX_ZUEGE ? s->fenster_zug : 0];
    const uint8_t *werte[2];
    uint8_t nummer[8];
    uint8_t titel[60];
    uint16_t text = TXT_REITER_ZUEGE;
    eb_knopfliste l;
    uint8_t i;

    if (s->fenster == EB_FENSTER_ZUG) {
        text = TXT_ZUG_TITEL;
    } else if (s->fenster == EB_FENSTER_FAHRPLAN) {
        text = TXT_FAHRPLAN_TITEL;
    } else if (s->fenster == EB_FENSTER_KAUF) {
        text = TXT_ZUG_KAUFEN;
    } else if (s->fenster == EB_FENSTER_STRECKEN) {
        text = TXT_REITER_STRECKEN;
    }
    eb_text_nummer((uint16_t)(s->fenster_zug + 1), nummer, sizeof(nummer));
    werte[0] = nummer;
    werte[1] = eb_blatt_txt(b, eb_texte_loks[zug->lokart]);
    eb_text_einsetzen(eb_blatt_txt(b, text), werte, 2, titel, sizeof(titel));
    eb_blatt_rahmen(b, EB_FENSTER_BREITE, eb_fenster_hoehe(s), titel);

    switch (s->fenster) {
    case EB_FENSTER_ZUEGE:
    case EB_FENSTER_STRECKEN:
        liste_zeichnen(b);
        break;
    case EB_FENSTER_KAUF:
        kauf_zeichnen(b);
        break;
    case EB_FENSTER_ZUG:
        zug_zeichnen(b);
        break;
    default:
        fahrplan_zeichnen(b);
        break;
    }
    if (s->fenster == EB_FENSTER_ZUG) {
        zugbild_zeichnen(b);
    } else if (s->fenster == EB_FENSTER_KAUF) {
        kaufbild_zeichnen(b);
    }
    knoepfe_sammeln(s, &l);
    eb_knoepfe_zeichnen(b, &l);
    /* Die Reiter liegen über ihren unsichtbaren Knöpfen */
    for (i = 0; i < l.anzahl; i++) {
        const eb_knopf *k = &l.k[i];

        if (k->aktion == A_ZUEGE || k->aktion == A_STRECKEN) {
            eb_blatt_reiter(b, k->x, k->breite, eb_blatt_txt(b, k->text),
                            (uint8_t)((k->aktion == A_ZUEGE && s->fenster == EB_FENSTER_ZUEGE)
                                      || (k->aktion == A_STRECKEN
                                          && s->fenster == EB_FENSTER_STRECKEN)));
        }
    }
}

uint8_t eb_zugfenster_hinweis(const eb_spiel *s, uint8_t *ziel, uint16_t groesse)
{
    eb_knopfliste l;
    const eb_knopf *k;

    if (s->fenster != EB_FENSTER_ZUEGE) {
        return 0;
    }
    knoepfe_sammeln(s, &l);
    k = eb_knopf_getroffen(s, &l);
    if (k == 0 || k->aktion != A_ZUG) {
        return 0;
    }
    zustand_schreiben(s, k->wert, ziel, groesse);
    return 1;
}
