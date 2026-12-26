#include "eb_hinweis.h"

#include "eb_aufgabenfenster.h"
#include "eb_blatt.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_szenario.h"
#include "eb_uebernahme.h"
#include "eb_zeichnen.h"
#include "eb_zugfenster.h"

#define DAUER 10000 /* Millisekunden bei laufendem Spiel */
/* Auf Karten mit 14 Zügen und normalem Betrieb wartet einer nur etwa alle zehn
   Jahre so lange. Darunter gäbe es Hinweise, die nichts bedeuten. */
#define WARTETAGE 60
#define GEMELDET 255

#define X (EB_BAUKNOPF_BREITE + 4)
#define Y (EB_LEISTE_HOEHE + 3)
#define HOEHE 13

#define H_WARTET 1
#define H_OHNE_WEG 2
#define H_LOK 3
#define H_MINUS 4
#define H_TELEGRAF 5
#define H_BAHNHOF 6 /* ein Gegner hat einen gebaut */
#define H_GEGNER_PLEITE 7
#define H_UEBERNAHME 8 /* eine Firma hat eine andere übernommen */
#define H_AKTIEN 9     /* ein Gegner kauft Aktien der eigenen Firma */

#define H_AUFGABE 10   /* eine Aufgabe des Szenarios ist erledigt */
#define H_EREIGNIS 11  /* sonst steht es in der Zeitung */

#define AKTIEN_STUFE 10 /* so viele Aktien mehr, bis er wieder gemeldet wird */

void eb_hinweis_start(eb_spiel *s)
{
    uint8_t i;

    s->anzahl_hinweise = 0;
    s->hinweis_ms = 0;
    s->war_im_minus = (uint8_t)(s->welt->firmen[s->firma].kasse < 0);
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        s->wartetage[i] = 0;
    }
    for (i = 0; i < EB_MAX_AUFGABEN; i++) {
        s->war_aufgabe[i] = s->welt->aufgaben[i];
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        s->bahnhof_von[i] = s->welt->bahnhoefe[i].besitzer;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        s->war_pleite[i] = eb_uebernahme_moeglich(s->welt, i);
        s->war_uebernommen[i] = s->welt->firmen[i].uebernommen;
        s->anteile[i] = s->welt->firmen[s->firma].aktien[i];
    }
}

/* Der vorderste ist zu sehen, die anderen warten */
static void entfernen(eb_spiel *s, uint8_t stelle)
{
    uint8_t i;

    s->anzahl_hinweise--;
    for (i = stelle; i < s->anzahl_hinweise; i++) {
        s->hinweise[i] = s->hinweise[i + 1];
    }
    if (stelle == 0) {
        s->hinweis_ms = 0;
    }
}

static void melden(eb_spiel *s, uint8_t art, uint8_t nummer)
{
    if (s->anzahl_hinweise == EB_MAX_HINWEISE) {
        entfernen(s, 0);
    }
    s->hinweise[s->anzahl_hinweise].art = art;
    s->hinweise[s->anzahl_hinweise].nummer = nummer;
    s->anzahl_hinweise++;
    eb_klang(s, art != H_AUFGABE && s->welt->datum.jahr >= s->welt->daten->telegraf_ab
                    ? EB_KLANG_TELEGRAF
                    : EB_KLANG_GLOCKE);
}

static uint8_t haengt(const eb_zug *zug)
{
    return (uint8_t)(zug->zustand == EB_ZUG_WARTET || zug->zustand == EB_ZUG_OHNE_WEG);
}

/* Inzwischen fährt der Zug wieder oder wurde verkauft */
static void veraltete_entfernen(eb_spiel *s)
{
    uint8_t i = 0;

    while (i < s->anzahl_hinweise) {
        const eb_hinweis *h = &s->hinweise[i];

        if ((h->art == H_WARTET || h->art == H_OHNE_WEG)
            && (s->welt->zuege[h->nummer].besitzer != s->firma + 1
                || !haengt(&s->welt->zuege[h->nummer]))) {
            entfernen(s, i);
        } else if (h->art == H_BAHNHOF && s->welt->bahnhoefe[h->nummer].besitzer == 0) {
            entfernen(s, i); /* schon wieder abgerissen */
        } else {
            i++;
        }
    }
}

/* Was haben die Gegner seit gestern getan? */
static void gegner_melden(eb_spiel *s)
{
    const eb_welt *w = s->welt;
    uint8_t i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &w->bahnhoefe[i];

        /* Bei einer Übernahme wechselt nur der Besitzer, das ist kein neuer */
        if (s->bahnhof_von[i] == 0 && b->besitzer != 0 && b->besitzer != s->firma + 1
            && b->stadt != EB_KEINE_STADT) {
            melden(s, H_BAHNHOF, i);
        }
        s->bahnhof_von[i] = b->besitzer;
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        const uint8_t pleite = eb_uebernahme_moeglich(w, i);

        if (pleite && !s->war_pleite[i]) {
            melden(s, H_GEGNER_PLEITE, i);
        }
        s->war_pleite[i] = pleite;
        /* Was der Spieler selbst tut, weiß er schon */
        if (w->firmen[i].uebernommen != s->war_uebernommen[i]
            && w->firmen[i].uebernommen != s->firma + 1) {
            melden(s, H_UEBERNAHME, i);
        }
        s->war_uebernommen[i] = w->firmen[i].uebernommen;
        if (i != s->firma
            && w->firmen[s->firma].aktien[i] / AKTIEN_STUFE > s->anteile[i] / AKTIEN_STUFE) {
            melden(s, H_AKTIEN, i);
        }
        s->anteile[i] = w->firmen[s->firma].aktien[i];
    }
}

static void szenario_melden(eb_spiel *s)
{
    const eb_welt *w = s->welt;
    uint8_t i;

    /* Endet gerade eine Etappe, zeigt das Fenster alles auf einmal */
    for (i = 0; i < EB_MAX_AUFGABEN; i++) {
        if (w->aufgaben[i] == EB_AUFGABE_ERLEDIGT && s->war_aufgabe[i] == EB_AUFGABE_OFFEN
            && !s->etappe_faellig && eb_aufgaben_vorhanden(s)) {
            melden(s, H_AUFGABE, i);
        }
        s->war_aufgabe[i] = w->aufgaben[i];
    }
    if (w->datum.tag == 1 && w->datum.monat == 1 && !s->zeitung_faellig
        && eb_szenario_ereignis(w) != EB_KEIN_EREIGNIS) {
        melden(s, H_EREIGNIS, eb_szenario_ereignis(w));
    }
}

void eb_hinweis_tick(eb_spiel *s)
{
    const eb_welt *w = s->welt;
    const uint8_t minus = (uint8_t)(w->firmen[s->firma].kasse < 0);
    uint8_t i;

    if (w->datum.viertel != 0) {
        return; /* einmal am Tag genügt */
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &w->zuege[i];

        if (zug->besitzer != s->firma + 1 || !haengt(zug)) {
            s->wartetage[i] = 0;
        } else if (s->wartetage[i] != GEMELDET) {
            s->wartetage[i]++;
            if (zug->zustand == EB_ZUG_OHNE_WEG) {
                melden(s, H_OHNE_WEG, i);
                s->wartetage[i] = GEMELDET;
            } else if (s->wartetage[i] >= WARTETAGE) {
                melden(s, H_WARTET, i);
                s->wartetage[i] = GEMELDET;
            }
        }
    }
    if (minus && !s->war_im_minus) {
        melden(s, H_MINUS, 0);
    }
    s->war_im_minus = minus;
    /* Sonst steht die neue Lok in der Zeitung */
    if (w->datum.tag == 1 && w->datum.monat == 1 && !s->zeitung_faellig) {
        for (i = 0; i < w->daten->anzahl_lokarten; i++) {
            if (w->daten->lokarten[i].ab_jahr == w->datum.jahr) {
                melden(s, H_LOK, i);
            }
        }
    }
    if (w->datum.tag == 1 && w->datum.monat == 1 && w->datum.jahr == w->daten->telegraf_ab) {
        melden(s, H_TELEGRAF, 0);
    }
    szenario_melden(s);
    gegner_melden(s);
    veraltete_entfernen(s);
}

static void text_schreiben(const eb_spiel *s, uint8_t *ziel, uint16_t groesse)
{
    static const uint16_t texte[11] = {TXT_HINWEIS_WARTET, TXT_HINWEIS_OHNE_WEG, TXT_HINWEIS_LOK,
                                      TXT_HINWEIS_MINUS, TXT_HINWEIS_TELEGRAF,
                                      TXT_HINWEIS_BAHNHOF, TXT_HINWEIS_PLEITE,
                                      TXT_HINWEIS_UEBERNAHME, TXT_HINWEIS_AKTIEN,
                                      TXT_HINWEIS_AUFGABE, TXT_HINWEIS_EREIGNIS};
    const eb_hinweis *h = &s->hinweise[0];
    const uint8_t *werte[2];
    uint8_t zahl[8];
    uint8_t aufgabe[60];

    eb_text_nummer(h->art == H_MINUS ? s->welt->daten->schuldzins : (uint16_t)(h->nummer + 1), zahl,
                   sizeof(zahl));
    werte[0] = h->art == H_LOK ? eb_text(&s->texte, eb_texte_loks[h->nummer]) : zahl;
    werte[1] = zahl;
    if (h->art == H_BAHNHOF) {
        const eb_bahnhof *b = &s->welt->bahnhoefe[h->nummer];

        werte[0] = eb_spiel_firmenname(s, (uint8_t)(b->besitzer - 1));
        werte[1] = eb_spiel_stadtname(s, b->stadt);
    } else if (h->art == H_GEGNER_PLEITE) {
        werte[0] = eb_spiel_firmenname(s, h->nummer);
    } else if (h->art == H_UEBERNAHME) {
        werte[0] = eb_spiel_firmenname(s, (uint8_t)(s->welt->firmen[h->nummer].uebernommen - 1));
        werte[1] = eb_spiel_firmenname(s, h->nummer);
    } else if (h->art == H_AKTIEN) {
        eb_text_nummer(s->welt->firmen[s->firma].aktien[h->nummer], zahl, sizeof(zahl));
        werte[0] = eb_spiel_firmenname(s, h->nummer);
    } else if (h->art == H_AUFGABE) {
        eb_aufgabe_text(s, h->nummer, aufgabe, sizeof(aufgabe));
        werte[0] = aufgabe;
    } else if (h->art == H_EREIGNIS) {
        werte[0] = eb_text(&s->texte, eb_texte_ereignisse[h->nummer]);
    }
    eb_text_einsetzen(eb_text(&s->texte, texte[h->art - 1]), werte, 2, ziel, groesse);
}

/* Breite des Schilds, 0 = nichts zu sehen */
static int16_t breite(const eb_spiel *s)
{
    uint8_t t[80];
    int16_t b;

    if (s->anzahl_hinweise == 0 || s->fenster >= EB_FENSTER_MENUE) {
        return 0;
    }
    text_schreiben(s, t, sizeof(t));
    b = (int16_t)(eb_text_breite(t) + 9);
    /* Auf kleinen Bildschirmen wartet der Hinweis, bis das Fenster zu ist */
    if (s->fenster != EB_FENSTER_KEINES && eb_fenster_x(s) < X + b
        && eb_fenster_y(s) < Y + HOEHE) {
        return 0;
    }
    return b;
}

void eb_hinweis_zeit(eb_spiel *s, uint16_t ms)
{
    if (breite(s) == 0) {
        return;
    }
    s->hinweis_ms = (uint16_t)(s->hinweis_ms + ms);
    if (s->hinweis_ms >= DAUER) {
        entfernen(s, 0);
    }
}

uint8_t eb_hinweis_getroffen(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;

    return (uint8_t)(a->maus_x >= X && a->maus_y >= Y && a->maus_y < Y + HOEHE
                     && a->maus_x < X + breite(s));
}

void eb_hinweis_klick(eb_spiel *s)
{
    const eb_hinweis h = s->hinweise[0];

    entfernen(s, 0);
    if (h.art == H_WARTET || h.art == H_OHNE_WEG) {
        eb_zugfenster_zug(s, h.nummer, 1);
    } else if (h.art == H_BAHNHOF) {
        eb_ansicht_zentrieren(&s->ansicht, (uint8_t)(s->welt->bahnhoefe[h.nummer].feld & 255),
                              (uint8_t)(s->welt->bahnhoefe[h.nummer].feld >> 8));
    } else if (h.art == H_GEGNER_PLEITE || h.art == H_UEBERNAHME || h.art == H_AKTIEN) {
        s->fenster_firma = h.art == H_GEGNER_PLEITE ? h.nummer : s->firma;
        eb_fenster_oeffnen(s, EB_FENSTER_BOERSE, EB_KEINE_STADT, s->fenster_bahnhof);
    } else if (h.art == H_MINUS) {
        eb_fenster_oeffnen(s, EB_FENSTER_BANK, EB_KEINE_STADT, s->fenster_bahnhof);
    } else if (h.art == H_TELEGRAF) {
        eb_spiel_werkzeug(s, EB_WERKZEUG_TELEGRAF);
    } else if (h.art == H_AUFGABE) {
        eb_fenster_oeffnen(s, EB_FENSTER_AUFGABEN, EB_KEINE_STADT, s->fenster_bahnhof);
    }
}

void eb_hinweis_zeichnen(const eb_spiel *s)
{
    const int16_t b = breite(s);
    uint8_t farbe = EB_FARBE_DACH;
    uint8_t t[80];

    if (b == 0) {
        return;
    }
    if (s->hinweise[0].art == H_LOK || s->hinweise[0].art == H_TELEGRAF
        || s->hinweise[0].art == H_AUFGABE) {
        farbe = EB_FARBE_LAUB;
    } else if (s->hinweise[0].art >= H_BAHNHOF && s->hinweise[0].art != H_AKTIEN) {
        farbe = EB_FARBE_TEXT; /* weder gut noch schlecht */
    }
    text_schreiben(s, t, sizeof(t));
    eb_schild(X, Y, b, HOEHE, farbe);
    eb_zeichne_text(X + 4, Y + 2, t, farbe);
}
