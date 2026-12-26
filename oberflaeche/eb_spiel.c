#include "eb_spiel.h"

#include <stddef.h>

#include "eb_aufgabenfenster.h"
#include "eb_daten_texte.h"
#include "eb_szenario.h"
#include "eb_fenster.h"
#include "eb_hinweis.h"
#include "eb_klang.h"
#include "eb_kreuzung.h"
#include "eb_menue.h"
#include "eb_overlay.h"
#include "eb_rangfenster.h"
#include "eb_spielstand.h"
#include "eb_zeitung.h"
#include "eb_zugfenster.h"

#define HOECHSTENS_MS 250 /* länger wird nach einer Unterbrechung nicht nachgeholt */
#define SPRUNG 1024       /* weiter als 4 Felder je Tick: Zug wurde versetzt */

/* --- Zugspuren --- */

/* Länge einer Strecke ohne Wurzel, für die acht Richtungen fast genau */
static uint16_t entfernung(eb_punkt a, eb_punkt b)
{
    const uint16_t dx = (uint16_t)(a.x > b.x ? a.x - b.x : b.x - a.x);
    const uint16_t dy = (uint16_t)(a.y > b.y ? a.y - b.y : b.y - a.y);
    const uint16_t gross = dx > dy ? dx : dy;
    const uint16_t klein = dx > dy ? dy : dx;
    const uint32_t summe = (uint32_t)gross + (((uint32_t)klein * 106) >> 8);

    return summe > 65535 ? (uint16_t)65535 : (uint16_t)summe;
}

static eb_punkt feldmitte(uint16_t feld)
{
    eb_punkt p;

    p.x = (uint16_t)(((feld & 255) << 8) + 128);
    p.y = (uint16_t)((feld & 0xFF00) + 128);
    return p;
}

static eb_punkt zugspitze(const eb_zug *zug)
{
    eb_punkt p = feldmitte(zug->feld);

    if (zug->zustand == EB_ZUG_FAEHRT && zug->laenge != 0) {
        const eb_punkt n = feldmitte(zug->naechstes);
        /* Bis zum Nachbarfeld sind es in jeder Richtung 256 oder 0. Ein schräges
           Stück ist 362 lang, 46341 / 65536 ist dafür 256 / 362. Eine Division je
           Zug und Tick wäre auf dem 68000 zu langsam. */
        const uint16_t weg = zug->laenge == 256 ? zug->weg
                                                : (uint16_t)(((uint32_t)zug->weg * 46341U) >> 16);

        p.x = (uint16_t)(n.x == p.x ? p.x : n.x > p.x ? p.x + weg : p.x - weg);
        p.y = (uint16_t)(n.y == p.y ? p.y : n.y > p.y ? p.y + weg : p.y - weg);
    }
    return p;
}

/* Zwischen zwei Bahnhöfen fährt das Bild dem Kern um ABZUG hinterher. Nach der
   Abfahrt wächst der Abstand: Der Zug fährt so lange halb so schnell. Im Bahnhof
   rollt er den Rest noch hinein. */
#define ABZUG 160
#define NACHROLLEN 64 /* je Tick */

static void abzug_nachfuehren(const eb_welt *welt, const eb_zug *zug, eb_spur *spur)
{
    uint16_t aenderung;

    if (zug->zustand == EB_ZUG_FAEHRT) {
        aenderung = (uint16_t)(ABZUG - spur->abzug);
        if (aenderung != 0) { /* meistens ist nichts mehr zu tun */
            aenderung = aenderung < spur->schritt / 2 ? aenderung : (uint16_t)(spur->schritt / 2);
            spur->abzug = (uint8_t)(spur->abzug + aenderung);
            spur->schritt = (uint16_t)(spur->schritt - aenderung);
        }
    } else if (spur->abzug != 0 && eb_karte_bahnhof(&welt->karte, zug->feld)) {
        /* Im Tick der Ankunft kommt es zum letzten Stück dazu */
        aenderung = spur->schritt >= NACHROLLEN ? 0 : (uint16_t)(NACHROLLEN - spur->schritt);
        aenderung = aenderung < spur->abzug ? aenderung : spur->abzug;
        spur->abzug = (uint8_t)(spur->abzug - aenderung);
        spur->schritt = (uint16_t)(spur->schritt + aenderung);
    }
}

/* 1 = b liegt auf der geraden Strecke von a nach c */
static uint8_t gerade(eb_punkt a, eb_punkt b, eb_punkt c)
{
    /* Gleise liegen nur in acht Richtungen: Es genügt, die Vorzeichen zu
       vergleichen */
    const uint8_t gerade_x = (uint8_t)(a.x < b.x ? b.x < c.x : a.x > b.x ? b.x > c.x : b.x == c.x);
    const uint8_t gerade_y = (uint8_t)(a.y < b.y ? b.y < c.y : a.y > b.y ? b.y > c.y : b.y == c.y);

    return (uint8_t)(gerade_x && gerade_y);
}

static void spur_verlaengern(eb_spur *spur, eb_punkt p)
{
    uint8_t i;

    if (p.x == spur->punkte[0].x && p.y == spur->punkte[0].y) {
        return;
    }
    if (spur->anzahl < 2 || !gerade(spur->punkte[1], spur->punkte[0], p)) {
        if (spur->anzahl < EB_SPUR_PUNKTE) {
            spur->anzahl++;
        }
        for (i = (uint8_t)(spur->anzahl - 1); i > 0; i--) {
            spur->punkte[i] = spur->punkte[i - 1];
        }
    }
    spur->punkte[0] = p;
}

void eb_spiel_zug_neu(eb_spiel *s, uint8_t zug)
{
    s->spuren[zug].punkte[0] = zugspitze(&s->welt->zuege[zug]);
    s->spuren[zug].feld = s->welt->zuege[zug].feld;
    s->spuren[zug].schritt = 0;
    s->spuren[zug].richtung = 255;
    s->spuren[zug].abzug = 0;
    s->spuren[zug].anzahl = (uint8_t)(s->welt->zuege[zug].besitzer != 0);
}

static void spuren_nachfuehren(eb_spiel *s)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &s->welt->zuege[i];
        eb_spur *spur = &s->spuren[i];
        const eb_punkt spitze = zugspitze(zug);

        if (zug->besitzer == 0) {
            spur->anzahl = 0;
        } else if (zug->zustand == EB_ZUG_FAEHRT && zug->richtung == spur->richtung) {
            /* Geradeaus weiter, der häufigste Fall: nur das vorderste Stück wird
               länger */
            spur->schritt = entfernung(spur->punkte[0], spitze);
            spur->punkte[0] = spitze;
        } else if (spur->anzahl == 0 || entfernung(spur->punkte[0], spitze) > SPRUNG) {
            spur->punkte[0] = spitze;
            spur->anzahl = 1;
            spur->schritt = 0;
            spur->abzug = 0;
        } else {
            const eb_punkt vorher = spur->punkte[0];

            spur->schritt = 0;
            if (zug->feld != spur->feld) {
                /* Erst bis zur Feldmitte, sonst wird die Kurve abgeschnitten */
                const eb_punkt mitte = feldmitte(zug->feld);

                spur->schritt = entfernung(vorher, mitte);
                spur_verlaengern(spur, mitte);
                spur->schritt = (uint16_t)(spur->schritt + entfernung(mitte, spitze));
            } else {
                spur->schritt = entfernung(vorher, spitze);
            }
            spur_verlaengern(spur, spitze);
        }
        /* Erst wenn er die Feldmitte verlassen hat, liegt das vorderste Stück in
           seiner Richtung */
        spur->richtung = zug->zustand == EB_ZUG_FAEHRT && zug->weg > 0 && spur->anzahl > 1
                             ? zug->richtung : (uint8_t)255;
        spur->feld = zug->feld;
        abzug_nachfuehren(s->welt, zug, spur);
    }
}

static uint16_t tickdauer(const eb_spiel *s) /* Millisekunden */
{
    return (uint16_t)(200 >> (s->tempo != EB_TEMPO_PAUSE ? s->tempo : s->tempo_vor_pause));
}

uint8_t eb_spiel_zugort(const eb_spiel *s, uint8_t zug, uint16_t abstand, eb_punkt *ort)
{
    const eb_spur *spur = &s->spuren[zug];
    const uint16_t dauer = tickdauer(s);
    const uint16_t vergangen = s->rest_ms < dauer ? s->rest_ms : dauer;
    uint32_t rest = (uint32_t)abstand + spur->abzug;
    uint8_t i;

    if (spur->anzahl == 0) {
        return 0;
    }
    /* Die Anzeige läuft einen Tick hinterher und bewegt sich gleichmäßig */
    rest += (uint32_t)spur->schritt * (uint16_t)(dauer - vergangen) / dauer;
    *ort = spur->punkte[0];
    for (i = 1; i < spur->anzahl; i++) {
        const eb_punkt a = spur->punkte[i - 1];
        const eb_punkt b = spur->punkte[i];
        const uint16_t laenge = entfernung(a, b);

        if (rest < laenge) {
            ort->x = (uint16_t)((int32_t)a.x
                                + ((int32_t)b.x - (int32_t)a.x) * (int32_t)rest / (int32_t)laenge);
            ort->y = (uint16_t)((int32_t)a.y
                                + ((int32_t)b.y - (int32_t)a.y) * (int32_t)rest / (int32_t)laenge);
            return 1;
        }
        rest -= laenge;
        *ort = b;
    }
    return 1;
}

/* --- Bauen --- */

uint8_t eb_spiel_bauknopf(const eb_spiel *s)
{
    const int16_t y = (int16_t)(s->ansicht.maus_y - EB_LEISTE_HOEHE);

    if (s->ansicht.maus_x >= EB_BAUKNOPF_BREITE || y < 0 || y >= EB_BAUKNOEPFE * EB_BAUKNOPF_HOEHE) {
        return EB_KEIN_KNOPF;
    }
    return (uint8_t)(y / EB_BAUKNOPF_HOEHE);
}

uint8_t eb_spiel_feld(const eb_spiel *s, eb_ort *ort)
{
    return (uint8_t)(eb_spiel_bauknopf(s) == EB_KEIN_KNOPF && !eb_fenster_getroffen(s)
                     && !eb_hinweis_getroffen(s) && !eb_overlay_getroffen(s)
                     && eb_ansicht_feld(&s->ansicht, &ort->x, &ort->y));
}

/* Höchstens zwei Felder entfernt */
static uint8_t nahe(eb_ort ort, uint8_t x, uint8_t y)
{
    const int16_t dx = (int16_t)((int16_t)ort.x - x);
    const int16_t dy = (int16_t)((int16_t)ort.y - y);

    return (uint8_t)(dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2);
}

/* Eigener Bahnhof direkt neben einem Feld ohne eigenes Gleis: Wer dort ein Gleis
   beginnt oder enden lässt, meint den Bahnhof. Sonst bliebe eine Lücke, die auf
   der Karte kaum zu sehen ist. anfang: Hier beginnt das Gleis. Ein Bahnhof gleich
   daneben zählt nicht, sonst ließe sich dort nicht in kleinen Stücken bauen. */
static eb_ort einrasten(const eb_spiel *s, eb_ort ort, const eb_ort *anfang)
{
    static const uint8_t reihenfolge[8] = {0, 2, 4, 6, 1, 3, 5, 7}; /* gerade zuerst */
    const eb_welt *w = s->welt;
    const uint16_t feld = eb_karte_feld(ort.x, ort.y);
    uint8_t i;

    if (eb_kreuzung_gleise(w, feld, s->firma) != 0) {
        return ort;
    }
    for (i = 0; i < 8; i++) {
        const uint16_t nachbar = eb_karte_nachbar(feld, reihenfolge[i]);

        if (nachbar == EB_KEIN_FELD || !eb_karte_bahnhof(&w->karte, nachbar)
            || eb_karte_besitzer(&w->karte, nachbar) != s->firma + 1) {
            continue;
        }
        if (anfang == 0 || !nahe(*anfang, (uint8_t)(nachbar & 255), (uint8_t)(nachbar >> 8))) {
            ort.x = (uint8_t)(nachbar & 255);
            ort.y = (uint8_t)(nachbar >> 8);
            return ort;
        }
    }
    return ort;
}

static void gleis_planen(eb_spiel *s)
{
    const eb_ort a = einrasten(s, s->start, 0);
    const eb_ort b = einrasten(s, s->ziel, &a);

    eb_bauplan_rechnen(&s->plan, s->welt, s->firma, EB_WERKZEUG_GLEIS, a, b);
    if (s->plan.anzahl == 0 || (s->plan.ergebnis != EB_OK && s->plan.ergebnis != EB_ZU_WENIG_GELD)) {
        eb_bauplan_rechnen(&s->plan, s->welt, s->firma, EB_WERKZEUG_GLEIS, s->start, s->ziel);
    }
}

static void planen(eb_spiel *s)
{
    if (s->werkzeug == EB_WERKZEUG_HAND || !s->ziel_gueltig || s->ansicht.zieht) {
        s->plan.anzahl = 0;
        s->plan.ergebnis = EB_OK;
        s->plan.kosten = 0;
        return;
    }
    if (s->werkzeug == EB_WERKZEUG_GLEIS && s->baut) {
        gleis_planen(s);
        return;
    }
    eb_bauplan_rechnen(&s->plan, s->welt, s->firma, s->werkzeug, s->baut ? s->start : s->ziel,
                       s->ziel);
}

void eb_spiel_maus(eb_spiel *s, int16_t x, int16_t y)
{
    const eb_ort vorher = s->ziel;
    const uint8_t war_gueltig = s->ziel_gueltig;

    eb_ansicht_maus(&s->ansicht, x, y);
    if (s->baut) {
        /* Neben der Karte gilt das letzte Feld weiter */
        (void)eb_ansicht_feld(&s->ansicht, &s->ziel.x, &s->ziel.y);
    } else {
        s->ziel_gueltig = eb_spiel_feld(s, &s->ziel);
    }
    if (s->ziel_gueltig != war_gueltig || s->ziel.x != vorher.x || s->ziel.y != vorher.y) {
        planen(s);
    }
}

static void maus_auffrischen(eb_spiel *s)
{
    eb_spiel_maus(s, s->ansicht.maus_x, s->ansicht.maus_y);
    planen(s);
}

void eb_spiel_werkzeug(eb_spiel *s, uint8_t werkzeug)
{
    s->werkzeug = werkzeug < EB_WERKZEUGE ? werkzeug : EB_WERKZEUG_HAND;
    if (s->werkzeug != EB_WERKZEUG_HAND && s->fenster == EB_FENSTER_FAHRPLAN) {
        eb_fenster_schliessen(s); /* Klicks gelten jetzt dem Bauen */
    }
    s->baut = 0;
    maus_auffrischen(s);
}

void eb_spiel_abbrechen(eb_spiel *s)
{
    if (!s->baut && s->fenster != EB_FENSTER_KEINES) {
        eb_fenster_schliessen(s);
        maus_auffrischen(s);
        return;
    }
    if (!s->baut && s->werkzeug == EB_WERKZEUG_HAND && !s->ansicht.zieht) {
        if (s->overlay != EB_OVERLAY_KEINES) {
            s->overlay = EB_OVERLAY_KEINES;
            maus_auffrischen(s);
            return;
        }
        eb_menue_oeffnen(s, EB_FENSTER_MENUE);
        maus_auffrischen(s);
        return;
    }
    eb_spiel_werkzeug(s, s->baut ? s->werkzeug : EB_WERKZEUG_HAND);
}

static eb_befehl rueck_befehl(const eb_spiel *s)
{
    eb_befehl b = {0};

    b.tick = s->welt->tick;
    b.firma = s->firma;
    b.art = EB_BEFEHL_RUECKGAENGIG;
    return b;
}

uint8_t eb_spiel_rueck_moeglich(const eb_spiel *s)
{
    const eb_befehl b = rueck_befehl(s);
    int32_t kosten;

    return (uint8_t)(eb_welt_vorschau(s->welt, &b, &kosten) == EB_OK);
}

void eb_spiel_rueckgaengig(eb_spiel *s)
{
    const eb_befehl b = rueck_befehl(s);

    s->geaendert = 1;
    eb_klang(s, eb_welt_befehl(s->welt, &b) == EB_OK ? EB_KLANG_ABRISS : EB_KLANG_NEIN);
    eb_fenster_pruefen(s);
    s->baut = 0;
    maus_auffrischen(s);
}

/* Ein abgelehnter Auftrag lässt den Grund stehen, bis die Maus weitergeht */
static void bauen(eb_spiel *s)
{
    static const uint8_t klaenge[EB_WERKZEUGE] = {EB_KLANG_KLICK,   EB_KLANG_GLEIS,
                                                  EB_KLANG_BAHNHOF, EB_KLANG_BAHNHOF,
                                                  EB_KLANG_ABRISS,  EB_KLANG_TELEGRAF};
    /* Dieselbe Bedingung wie beim Preisschild */
    const uint8_t angezeigt = (uint8_t)(s->plan.anzahl > 0 || s->plan.ergebnis != EB_OK);
    const uint8_t ergebnis = eb_bauplan_ausfuehren(&s->plan, s->welt);

    s->baut = 0;
    if (angezeigt) {
        eb_klang(s, ergebnis == EB_OK ? klaenge[s->werkzeug] : EB_KLANG_NEIN);
    }
    if (ergebnis == EB_OK) {
        eb_fenster_pruefen(s);
        maus_auffrischen(s);
        /* Am selben Fleck stünde sonst gleich "nichts zu tun" */
        s->plan.anzahl = 0;
        s->plan.ergebnis = EB_OK;
    } else if (s->plan.anzahl > 0) {
        s->plan.ergebnis = ergebnis;
    }
}

/* --- Zeit und Eingaben --- */

/* Stadt, die zu Beginn in der Mitte des Bildes liegt */
static uint8_t startstadt(const eb_welt *welt)
{
    const eb_szenario *szenario = welt->daten->szenario;

    if (szenario != 0 && szenario->anzahl_aufgaben > 0
        && szenario->aufgaben[0].art == EB_AUFGABE_VERBINDEN
        && szenario->aufgaben[0].von < welt->anzahl_staedte) {
        return szenario->aufgaben[0].von;
    }
    return 0;
}

uint8_t eb_spiel_start(eb_spiel *s, eb_welt *welt, uint8_t firma, int16_t breite, int16_t hoehe)
{
    uint8_t stadt;
    uint8_t i;

    eb_ansicht_start(&s->ansicht, breite, hoehe);
    s->welt = welt;
    s->firma = firma;
    s->tempo = EB_TEMPO_PAUSE;
    s->tempo_vor_pause = 1;
    s->rest_ms = 0;
    s->werkzeug = EB_WERKZEUG_HAND;
    s->fenster = EB_FENSTER_KEINES;
    s->fenster_davor = EB_FENSTER_KEINES;
    s->zeitung_faellig = 0;
    s->ziel_faellig = 0;
    s->etappe_faellig = 0;
    eb_hinweis_start(s);
    eb_klang_start(s);
    s->overlay = EB_OVERLAY_KEINES;
    s->overlay_ware = 0;
    if (s->auslastung != 0) {
        eb_auslastung_start(s->auslastung);
    }
    s->fenster_stadt = EB_KEINE_STADT;
    s->fenster_bahnhof = EB_MAX_BAHNHOEFE;
    s->fenster_zug = 0;
    s->fenster_seite = 0;
    s->verkauf_fragen = 0;
    s->meldung = 0;
    s->anzahl_halte = 0;
    s->baut = 0;
    s->ziel_gueltig = 0;
    s->ziel.x = 0;
    s->ziel.y = 0;
    s->start = s->ziel;
    planen(s);
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        s->spuren[i].anzahl = 0;
        s->auftraege[i].art = 0;
    }
    spuren_nachfuehren(s);
    /* Mit dem ersten eigenen Bahnhof beginnen, sonst dort, wo die erste Aufgabe
       des Szenarios beginnt, auf Zufallskarten bei der ersten Stadt */
    stadt = startstadt(welt);
    eb_ansicht_zentrieren(&s->ansicht, welt->staedte[stadt].ort.x, welt->staedte[stadt].ort.y);
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (welt->bahnhoefe[i].besitzer == firma + 1) {
            eb_ansicht_zentrieren(&s->ansicht, (uint8_t)(welt->bahnhoefe[i].feld & 255),
                                  (uint8_t)(welt->bahnhoefe[i].feld >> 8));
            break;
        }
    }
    return eb_spiel_sprache(s, s->englisch);
}

uint8_t eb_spiel_sprache(eb_spiel *s, uint8_t englisch)
{
    uint32_t groesse;
    const uint8_t *daten = eb_texte_quelle((uint8_t)(englisch != 0), &groesse);

    if (daten == 0) {
        return 0; /* dann bleibt es bei der bisherigen */
    }
    s->englisch = (uint8_t)(englisch != 0);
    return eb_texte_oeffnen(&s->texte, daten, groesse);
}

uint8_t eb_spiel_tempo_grenze(const eb_spiel *s)
{
    return s->tempo_grenze != 0 ? s->tempo_grenze : EB_TEMPO_HOECHSTES;
}

void eb_spiel_tempo(eb_spiel *s, uint8_t tempo)
{
    const uint16_t vorher = tickdauer(s);

    if (tempo > eb_spiel_tempo_grenze(s)) {
        return;
    }
    if (tempo != EB_TEMPO_PAUSE) {
        s->tempo_vor_pause = tempo;
    }
    s->tempo = tempo;
    /* Angefangenen Tick umrechnen, damit die Züge nicht springen */
    s->rest_ms = (uint16_t)((uint32_t)s->rest_ms * tickdauer(s) / vorher);
}

uint8_t eb_spiel_laeuft(const eb_spiel *s)
{
    return (uint8_t)(s->tempo != EB_TEMPO_PAUSE && s->fenster < EB_FENSTER_MENUE);
}

/* Zu Beginn jedes Vierteljahrs */
static uint8_t auto_faellig(const eb_datum *d)
{
    return (uint8_t)(d->tag == 1 && d->viertel == 0 && d->monat % 3 == 1);
}

/* Die Pleite wartet nicht, bis die Maustaste losgelassen wird */
static void zeitung_zeigen(eb_spiel *s)
{
    if (s->zeitung_faellig && (eb_zeitung_pleite(s) || (!s->baut && !s->ansicht.zieht))) {
        eb_zeitung_oeffnen(s);
        maus_auffrischen(s);
    } else if ((s->etappe_faellig || s->ziel_faellig) && !s->zeitung_faellig && !s->baut
               && !s->ansicht.zieht) {
        s->fenster_davor = s->fenster;
        eb_klang(s, EB_KLANG_GLOCKE);
        if (s->etappe_faellig) {
            eb_etappe_oeffnen(s);
        } else {
            eb_ziel_oeffnen(s);
        }
        maus_auffrischen(s);
    }
}

uint8_t eb_spiel_zeit(eb_spiel *s, uint32_t ms)
{
    const uint16_t dauer = tickdauer(s);
    uint8_t ticks = 0;

    if (!eb_spiel_laeuft(s)) {
        return 0;
    }
    zeitung_zeigen(s);
    ms = ms < HOECHSTENS_MS ? ms : HOECHSTENS_MS;
    eb_hinweis_zeit(s, (uint16_t)ms);
    s->rest_ms = (uint16_t)(s->rest_ms + ms);
    while (s->rest_ms >= dauer && eb_spiel_laeuft(s)) {
        s->rest_ms = (uint16_t)(s->rest_ms - dauer);
        eb_welt_tick(s->welt);
        eb_zugfenster_auftraege(s);
        spuren_nachfuehren(s);
        ticks++;
        s->geaendert = 1;
        if (s->welt->datum.monat == 1 && auto_faellig(&s->welt->datum)) {
            s->zeitung_faellig = eb_zeitung_lohnt(s);
            s->ziel_faellig = (uint8_t)(s->welt->datum.jahr == eb_szenario_zieljahr(s->welt)
                                        && s->welt->firmen[s->firma].platz != 0);
            s->etappe_faellig = (uint8_t)(eb_aufgaben_vorhanden(s)
                                          && eb_szenario_etappenende(s->welt)
                                          && s->welt->firmen[s->firma].aktiv
                                          && !eb_zeitung_pleite(s));
        }
        if (s->welt->firmen[s->firma].uebernommen) {
            s->zeitung_faellig = 1; /* die letzte */
        }
        eb_hinweis_tick(s);
        eb_klang_tick(s);
        if (s->auslastung != 0) {
            eb_auslastung_tick(s->auslastung, s->welt);
        }
        /* Auf langsamen Geräten steht das Spiel dabei einige Sekunden: nur im Januar */
        if (auto_faellig(&s->welt->datum)
            && (s->ablage == 0 || !s->ablage->traege || s->welt->datum.monat == 1)) {
            (void)eb_spielstand_auto(s);
        }
        zeitung_zeigen(s);
    }
    if (ticks > 0) {
        planen(s); /* ein Zug kann jetzt im Weg stehen */
    }
    return ticks;
}

void eb_spiel_zoom(eb_spiel *s, uint8_t naeher)
{
    eb_ansicht_zoom(&s->ansicht, naeher);
    maus_auffrischen(s);
}

/* Züge oder Bank: auf und beim zweiten Mal wieder zu */
static void umschalten(eb_spiel *s, uint8_t fenster)
{
    if (s->fenster == fenster) {
        eb_fenster_schliessen(s);
    } else {
        eb_fenster_oeffnen(s, fenster, EB_KEINE_STADT, s->fenster_bahnhof);
    }
    maus_auffrischen(s);
}

void eb_spiel_taste(eb_spiel *s, uint8_t taste)
{
    if (s->fenster == EB_FENSTER_ZEITUNG && taste == EB_TASTE_ZEITUNG) {
        taste = EB_TASTE_ABBRECHEN; /* noch einmal: wieder zu */
    }
    if (taste == EB_TASTE_TON) {
        eb_klang_stumm(s);
        return;
    }
    if (s->fenster >= EB_FENSTER_MENUE && taste != EB_TASTE_ABBRECHEN
        && taste != EB_TASTE_SPRACHE) {
        return;
    }
    if (taste >= EB_TASTE_WERKZEUG && taste < EB_TASTE_WERKZEUG + EB_WERKZEUGE) {
        eb_spiel_werkzeug(s, (uint8_t)(taste - EB_TASTE_WERKZEUG));
        return;
    }
    switch (taste) {
    case EB_TASTE_RUECKGAENGIG:
        eb_spiel_rueckgaengig(s);
        break;
    case EB_TASTE_SPEICHERN:
        eb_menue_oeffnen(s, EB_FENSTER_SPEICHERN);
        maus_auffrischen(s);
        break;
    case EB_TASTE_ZEITUNG:
        if (eb_zeitung_vorhanden(s)) {
            eb_zeitung_oeffnen(s);
            maus_auffrischen(s);
        }
        break;
    case EB_TASTE_OVERLAY:
        eb_overlay_weiter(s);
        maus_auffrischen(s);
        break;
    case EB_TASTE_WARE:
        eb_overlay_ware(s, 1);
        break;
    case EB_TASTE_ZUEGE:
        umschalten(s, EB_FENSTER_ZUEGE);
        break;
    case EB_TASTE_BANK:
        umschalten(s, EB_FENSTER_BANK);
        break;
    case EB_TASTE_RANG:
        umschalten(s, EB_FENSTER_RANG);
        break;
    case EB_TASTE_AUFGABEN:
        if (eb_aufgaben_vorhanden(s)) {
            umschalten(s, EB_FENSTER_AUFGABEN);
        }
        break;
    case EB_TASTE_BOERSE:
        umschalten(s, EB_FENSTER_BOERSE);
        break;
    case EB_TASTE_ABBRECHEN:
        eb_spiel_abbrechen(s);
        break;
    case EB_TASTE_PAUSE:
        eb_spiel_tempo(s, s->tempo == EB_TEMPO_PAUSE ? s->tempo_vor_pause : EB_TEMPO_PAUSE);
        break;
    case EB_TASTE_TEMPO_1:
    case EB_TASTE_TEMPO_1 + 1:
    case EB_TASTE_TEMPO_1 + 2:
        eb_spiel_tempo(s, (uint8_t)(taste - EB_TASTE_TEMPO_1 + 1));
        break;
    case EB_TASTE_NAEHER:
    case EB_TASTE_WEITER:
        eb_spiel_zoom(s, (uint8_t)(taste == EB_TASTE_NAEHER));
        break;
    case EB_TASTE_SPRACHE:
        eb_spiel_sprache(s, (uint8_t)!s->englisch);
        break;
    default:
        break;
    }
}

int16_t eb_spiel_knopf_x(const eb_spiel *s, uint8_t knopf)
{
    /* Der Sprachknopf ist breiter, davor zwischen Tempo und Zoom eine Lücke */
    const int16_t sprache = (int16_t)(s->ansicht.breite - 22);

    if (knopf >= EB_KNOPF_SPRACHE) {
        return sprache;
    }
    if (knopf < EB_KNOPF_WEITER) {
        knopf = (uint8_t)(knopf + EB_TEMPO_HOECHSTES - eb_spiel_tempo_grenze(s));
    }
    return (int16_t)(sprache - (EB_KNOPF_SPRACHE - knopf) * EB_KNOPF_BREITE
                     - (knopf < EB_KNOPF_WEITER ? 4 : 0));
}

uint8_t eb_spiel_knopf(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;
    uint8_t i;

    if (a->maus_y >= EB_LEISTE_HOEHE) {
        return EB_KEIN_KNOPF;
    }
    for (i = 0; i < EB_KNOPF_SPRACHE; i++) {
        const int16_t x = eb_spiel_knopf_x(s, i);

        if (i > eb_spiel_tempo_grenze(s) && i < EB_KNOPF_WEITER) {
            continue;
        }
        if (a->maus_x >= x && a->maus_x < x + EB_KNOPF_BREITE) {
            return i;
        }
    }
    return a->maus_x >= eb_spiel_knopf_x(s, EB_KNOPF_SPRACHE) ? EB_KNOPF_SPRACHE : EB_KEIN_KNOPF;
}

uint8_t eb_spiel_kasse_getroffen(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;

    return (uint8_t)(a->maus_y < EB_LEISTE_HOEHE && a->maus_x >= EB_KASSE_LINKS
                     && a->maus_x < EB_KASSE_RECHTS);
}

static void knopf_druecken(eb_spiel *s, uint8_t knopf)
{
    if (knopf < EB_KNOPF_WEITER) {
        eb_spiel_tempo(s, knopf);
    } else if (knopf == EB_KNOPF_SPRACHE) {
        eb_spiel_sprache(s, (uint8_t)!s->englisch);
    } else {
        eb_spiel_zoom(s, (uint8_t)(knopf == EB_KNOPF_NAEHER));
    }
}

void eb_spiel_stadt_im_bild(const eb_spiel *s, uint8_t stadt, int16_t *x, int16_t *name_y)
{
    const eb_ansicht *a = &s->ansicht;
    const eb_ort *ort = &s->welt->staedte[stadt].ort;

    *x = (int16_t)(((int16_t)(2 * ort->x + 1) << a->stufe) / 2 - a->karte_x);
    *name_y = (int16_t)(((int16_t)(ort->y + 1) << a->stufe) - a->karte_y + EB_LEISTE_HOEHE + 2);
}

uint8_t eb_spiel_stadt_bei_maus(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;
    eb_ort feld;
    uint8_t stadt, i;

    if (!eb_spiel_feld(s, &feld)) {
        return EB_KEINE_STADT;
    }
    stadt = eb_spiel_stadt(s, feld.x, feld.y);
    for (i = 0; i < s->welt->anzahl_staedte && stadt == EB_KEINE_STADT; i++) {
        int16_t x, y, halb;

        eb_spiel_stadt_im_bild(s, i, &x, &y);
        /* Erst die Höhe: Sie schließt fast alle Städte ohne Textmessung aus */
        if (a->maus_y < y - 1 || a->maus_y > y + 9) {
            continue;
        }
        halb = (int16_t)(eb_text_breite(eb_spiel_stadtname(s, i)) / 2 + 1);
        if (a->maus_x >= x - halb && a->maus_x <= x + halb) {
            stadt = i;
        }
    }
    return stadt;
}

/* Eigener Zug unter der Maus, sonst EB_MAX_ZUEGE */
static uint8_t zug_bei_maus(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;
    const int32_t x = ((int32_t)a->maus_x + a->karte_x) * 256 / (1 << a->stufe);
    const int32_t y =
        ((int32_t)a->maus_y - EB_LEISTE_HOEHE + a->karte_y) * 256 / (1 << a->stufe);
    const int32_t weite = 6 * 256 / (1 << a->stufe); /* 6 Punkte */
    uint8_t i, w;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &s->welt->zuege[i];

        for (w = 0; zug->besitzer == s->firma + 1 && w <= zug->anzahl_wagen; w++) {
            eb_punkt ort;

            if (eb_spiel_zugort(s, i, (uint16_t)(60 + 144 * w), &ort) && x - ort.x <= weite
                && ort.x - x <= weite && y - ort.y <= weite && ort.y - y <= weite) {
                return i;
            }
        }
    }
    return EB_MAX_ZUEGE;
}

/* Eigener Bahnhof auf dem Feld, direkt daneben oder bei dieser Stadt */
static uint8_t bahnhof_bei(const eb_spiel *s, eb_ort feld, uint8_t stadt)
{
    uint8_t bester = EB_MAX_BAHNHOEFE;
    uint8_t naehe = 3; /* 0 = genau hier, 1 = daneben, 2 = nur die Stadt passt */
    uint8_t i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &s->welt->bahnhoefe[i];
        const int16_t dx = (int16_t)((int16_t)(b->feld & 255) - feld.x);
        const int16_t dy = (int16_t)((int16_t)(b->feld >> 8) - feld.y);
        uint8_t n = 3;

        if (b->besitzer != s->firma + 1) {
            continue;
        }
        if (dx == 0 && dy == 0) {
            n = 0;
        } else if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
            n = 1;
        } else if (stadt != EB_KEINE_STADT && b->stadt == stadt) {
            n = 2;
        }
        if (n < naehe) {
            naehe = n;
            bester = i;
        }
    }
    return bester;
}

/* Kurzer Klick mit der Hand: Bahnhof, Zug, Stadt oder Fenster zu */
static void karte_anklicken(eb_spiel *s)
{
    const uint8_t stadt = eb_spiel_stadt_bei_maus(s);
    const uint8_t zug = zug_bei_maus(s);
    uint8_t bahnhof = EB_MAX_BAHNHOEFE;
    eb_ort feld;

    if (!eb_spiel_feld(s, &feld)) {
        return;
    }
    if (s->fenster == EB_FENSTER_FAHRPLAN) {
        eb_zugfenster_halt(s, bahnhof_bei(s, feld, stadt));
        return;
    }
    bahnhof = eb_welt_bahnhof(s->welt, eb_karte_feld(feld.x, feld.y));
    if (bahnhof < EB_MAX_BAHNHOEFE && s->welt->bahnhoefe[bahnhof].besitzer == s->firma + 1) {
        eb_fenster_oeffnen(s, EB_FENSTER_BAHNHOF, s->welt->bahnhoefe[bahnhof].stadt, bahnhof);
    } else if (zug < EB_MAX_ZUEGE) {
        eb_zugfenster_zug(s, zug, 0);
    } else if (stadt != EB_KEINE_STADT) {
        eb_fenster_oeffnen(s, EB_FENSTER_STADT, stadt, EB_MAX_BAHNHOEFE);
    } else {
        eb_fenster_schliessen(s);
    }
    maus_auffrischen(s);
}

/* Wer klickt, wackelt manchmal etwas */
static uint8_t kaum_bewegt(const eb_spiel *s)
{
    const int16_t dx = (int16_t)(s->ansicht.maus_x - s->klick_x);
    const int16_t dy = (int16_t)(s->ansicht.maus_y - s->klick_y);

    return (uint8_t)(dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2);
}

static void bauknopf_druecken(eb_spiel *s, uint8_t bauknopf)
{
    if (bauknopf == EB_BAUKNOPF_MENUE) {
        eb_menue_oeffnen(s, EB_FENSTER_MENUE);
        maus_auffrischen(s);
    } else if (bauknopf == EB_BAUKNOPF_OVERLAY) {
        eb_overlay_weiter(s);
        maus_auffrischen(s);
    } else if (bauknopf == EB_BAUKNOPF_ZUEGE) {
        umschalten(s, EB_FENSTER_ZUEGE);
    } else if (bauknopf == EB_BAUKNOPF_BANK) {
        umschalten(s, EB_FENSTER_BANK);
    } else {
        eb_spiel_werkzeug(s, bauknopf);
    }
}

void eb_spiel_klick(eb_spiel *s, uint8_t gedrueckt)
{
    const uint8_t knopf = eb_spiel_knopf(s);
    const uint8_t bauknopf = eb_spiel_bauknopf(s);
    const uint8_t fenster = s->fenster;
    const uint8_t overlay = s->overlay;
    const uint8_t ware = s->overlay_ware;

    /* Genauer muss es nicht sein. Das Loslassen zählt nicht: Nach "Laden" ist das
       Fenster dann schon zu */
    if (gedrueckt && fenster < EB_FENSTER_MENUE) {
        s->geaendert = 1;
    }
    if (!gedrueckt) {
        const uint8_t zog = s->ansicht.zieht;

        s->ansicht.zieht = 0;
        if (s->baut) {
            bauen(s);
        } else if (zog && s->werkzeug == EB_WERKZEUG_HAND && kaum_bewegt(s)) {
            karte_anklicken(s);
        }
        return;
    }
    s->klick_x = s->ansicht.maus_x;
    s->klick_y = s->ansicht.maus_y;
    if (eb_fenster_getroffen(s)) {
        eb_fenster_klick(s);
        if (s->fenster != fenster) {
            eb_klang(s, EB_KLANG_KLICK);
        }
        maus_auffrischen(s);
    } else if (eb_hinweis_getroffen(s)) {
        eb_klang(s, EB_KLANG_KLICK);
        eb_hinweis_klick(s);
        maus_auffrischen(s);
    } else if (eb_overlay_getroffen(s)) {
        eb_overlay_klick(s);
        if (s->overlay != overlay || s->overlay_ware != ware) {
            eb_klang(s, EB_KLANG_KLICK);
        }
        maus_auffrischen(s);
    } else if (eb_spiel_kasse_getroffen(s)) {
        eb_spiel_taste(s, EB_TASTE_ZEITUNG);
    } else if (knopf != EB_KEIN_KNOPF) {
        eb_klang(s, EB_KLANG_KLICK);
        knopf_druecken(s, knopf);
    } else if (bauknopf == EB_BAUKNOPF_RUECK) {
        eb_spiel_rueckgaengig(s);
    } else if (bauknopf != EB_KEIN_KNOPF) {
        eb_klang(s, EB_KLANG_KLICK);
        bauknopf_druecken(s, bauknopf);
    } else if (s->werkzeug == EB_WERKZEUG_HAND) {
        eb_ansicht_ziehen(&s->ansicht, 1);
    } else if (s->ziel_gueltig) {
        s->start = s->ziel;
        s->baut = 1;
        planen(s);
    }
}

void eb_spiel_rechtsklick(eb_spiel *s, uint8_t gedrueckt)
{
    eb_ansicht *a = &s->ansicht;

    if (s->fenster >= EB_FENSTER_MENUE) {
        a->zieht = 0;
        return;
    }
    if (gedrueckt) {
        if (s->baut) {
            eb_spiel_abbrechen(s);
            s->rechts_x = -1; /* dieser Klick ist damit erledigt */
            return;
        }
        s->rechts_x = a->maus_x;
        s->rechts_y = a->maus_y;
        if (eb_spiel_bauknopf(s) == EB_KEIN_KNOPF && !eb_fenster_getroffen(s)
            && !eb_overlay_getroffen(s)) {
            eb_ansicht_ziehen(a, 1);
        }
    } else {
        a->zieht = 0;
        /* Das Menü öffnet nur Esc, ein versehentlicher Klick soll nichts tun */
        if (a->maus_x == s->rechts_x && a->maus_y == s->rechts_y
            && (s->fenster != EB_FENSTER_KEINES || s->werkzeug != EB_WERKZEUG_HAND)) {
            eb_spiel_abbrechen(s);
        }
    }
    planen(s);
}

uint8_t eb_spiel_stadt(const eb_spiel *s, uint8_t x, uint8_t y)
{
    uint8_t daneben = EB_KEINE_STADT;
    uint8_t i;

    for (i = 0; i < s->welt->anzahl_staedte; i++) {
        const int16_t dx = (int16_t)(s->welt->staedte[i].ort.x - x);
        const int16_t dy = (int16_t)(s->welt->staedte[i].ort.y - y);

        if (dx == 0 && dy == 0) {
            return i;
        }
        if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
            daneben = i;
        }
    }
    return daneben;
}

const uint8_t *eb_spiel_stadtname(const eb_spiel *s, uint8_t stadt)
{
    return eb_text(&s->texte, eb_texte_staedte[stadt]);
}

const uint8_t *eb_spiel_firmenname(const eb_spiel *s, uint8_t firma)
{
    const uint8_t computer = s->welt->firmen[firma].computer;

    /* In der Vorführung lenkt sie niemand, dann zählt die Nummer */
    return eb_text(&s->texte, eb_texte_gegner[computer > 0 ? computer - 1
                                                           : firma - (firma > s->firma)]);
}
