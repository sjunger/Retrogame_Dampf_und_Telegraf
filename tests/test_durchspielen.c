/* Spielt das Szenario von 1838 bis zum Ende durch die Oberfläche: Zeitungen,
   Hinweise, Etappen, Auswertung, Speichern und Laden. Die Entscheidungen trifft
   der rechnende Spieler aus werkzeuge/rechner.c.

   Aufruf: test_durchspielen [Stufe der Gegner 0 bis 2] [Englisch = 1] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_bild.h"
#include "eb_menue.h"
#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "eb_szenario.h"
#include "rechner.h"

#define PLATZGROESSE 80000
#define LADEN 1876 /* in diesem Jahr wird gespeichert und neu geladen */

static const rechner_art art = {"Netz", 50, 0, EB_MAX_ZUEGE, 12, 8, 0, 1, 1};
static eb_welt welt;
static eb_spiel s;
static int fehler;

static void pruefe(int bedingung, const char *beschreibung)
{
    fehler += !bedingung;
    printf("%s: %s\n", bedingung ? "ok" : "FEHLER", beschreibung);
}

/* --- Ablage im Speicher --- */

static uint8_t platten[EB_PLAETZE][PLATZGROESSE];
static uint32_t groessen[EB_PLAETZE];
static uint32_t stelle;
static uint8_t offen;

static uint8_t a_oeffnen(void *wo, uint8_t platz, uint8_t zum_schreiben)
{
    (void)wo;
    if (!zum_schreiben && groessen[platz] == 0) {
        return 0;
    }
    if (zum_schreiben) {
        groessen[platz] = 0;
    }
    offen = platz;
    stelle = 0;
    return 1;
}

static uint16_t a_lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    const uint32_t rest = groessen[offen] - stelle;
    const uint32_t n = rest < laenge ? rest : laenge;

    (void)wo;
    memcpy(daten, &platten[offen][stelle], n);
    stelle += n;
    return (uint16_t)n;
}

static uint8_t a_schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    if (stelle + laenge > PLATZGROESSE) {
        return 0;
    }
    memcpy(&platten[offen][stelle], daten, laenge);
    stelle += laenge;
    groessen[offen] = stelle;
    return 1;
}

static uint8_t a_schliessen(void *wo, uint8_t gut)
{
    (void)wo;
    return gut;
}

static const eb_ablage ablage = {a_oeffnen, a_lesen, a_schreiben, a_schliessen, NULL, 0, 0};

/* --- Durchspielen --- */

static void neues_spiel(uint8_t stufe)
{
    eb_spielstand_neue_welt(&welt, &eb_standarddaten, 0, 3, stufe);
    eb_spielstand_szenario(&welt, 0);
    rechner_beginnen();
}

/* Derselbe Spieler ohne Oberfläche */
static uint32_t nur_kern(uint8_t stufe, uint32_t ticks)
{
    neues_spiel(stufe);
    while (welt.tick < ticks) {
        rechner_zug(&welt, &art, eb_szenario_zieljahr(&welt));
        eb_welt_tick(&welt);
    }
    return eb_welt_pruefsumme(&welt);
}

int main(int argc, char *argv[])
{
    const uint8_t stufe = (uint8_t)(argc > 1 ? atoi(argv[1]) % EB_STUFEN : 0);
    const uint8_t englisch = (uint8_t)(argc > 2 && atoi(argv[2]) != 0);
    int zeitungen = 0, etappen = 0, auswertungen = 0, haengt = 0, gespeichert = 1, geladen = 0;
    int unterwegs = 1; /* 1 = es gibt keine Auswertung vor dem Ende */
    uint32_t ticks, summe, letzter = 1, still = 0;
    uint16_t ende;

    eb_bild_start();
    neues_spiel(stufe);
    ende = eb_szenario_zieljahr(&welt);
    eb_spiel_start(&s, &welt, 0, EB_BILD_BREITE, EB_BILD_HOEHE);
    eb_spiel_sprache(&s, englisch);
    s.ablage = &ablage;
    eb_spiel_tempo(&s, EB_TEMPO_HOECHSTES);
    /* Bis ein Jahr nach dem Ende: Danach darf man weiterspielen */
    while (welt.datum.jahr <= ende && !haengt) {
        if (s.fenster >= EB_FENSTER_ZEITUNG) {
            zeitungen += s.fenster == EB_FENSTER_ZEITUNG;
            etappen += s.fenster == EB_FENSTER_ETAPPE;
            auswertungen += s.fenster == EB_FENSTER_ZIEL;
            unterwegs = unterwegs && (s.fenster != EB_FENSTER_ZIEL || welt.datum.jahr == ende);
            eb_bild_zeichnen(&s, 1);
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        } else {
            if (welt.tick != letzter) {
                rechner_zug(&welt, &art, ende);
                letzter = welt.tick;
                still = 0;
                if (welt.datum.tag == 15 && welt.datum.viertel == 0) {
                    eb_bild_zeichnen(&s, 1);
                }
                gespeichert = gespeichert && !s.auto_fehler;
                if (welt.datum.jahr == LADEN && !geladen) {
                    uint8_t welt_weg;

                    summe = eb_welt_pruefsumme(&welt);
                    geladen = eb_spielstand_speichern(&s, 0) == EB_STAND_OK;
                    memset(&welt, 0, sizeof(welt));
                    welt.daten = &eb_standarddaten;
                    geladen = geladen && eb_spielstand_laden(&s, 0, &welt_weg) == EB_STAND_OK
                              && eb_welt_pruefsumme(&welt) == summe && s.englisch == englisch;
                    eb_spiel_tempo(&s, EB_TEMPO_HOECHSTES);
                    if (!geladen) {
                        break;
                    }
                }
            }
            eb_spiel_zeit(&s, 25);
            haengt = ++still > 100;
        }
    }
    pruefe(!haengt && welt.datum.jahr == ende + 1, "Durchspielen: Die Zeit läuft bis nach dem Ende");
    pruefe(zeitungen > ende - 1840 && zeitungen <= ende - 1838 + 1, "Durchspielen: jedes Jahr eine Zeitung");
    pruefe(etappen == EB_ETAPPEN, "Durchspielen: drei Etappen");
    pruefe(auswertungen == 1 && unterwegs, "Durchspielen: eine Auswertung, am Ende");
    pruefe(gespeichert && groessen[EB_PLAETZE_HAND] > 0, "Durchspielen: automatisch gespeichert");
    pruefe(geladen, "Durchspielen: 1876 gespeichert und gleich wieder geladen");
    pruefe(welt.firmen[0].aktiv && eb_szenario_punkte(&welt) >= 50,
           "Durchspielen: mindestens die Hälfte der Punkte");
    printf("   (%d Zeitungen, %u Punkte, Platz %u, Spielstand %lu Byte)\n", zeitungen,
           (unsigned)eb_szenario_punkte(&welt), (unsigned)welt.firmen[0].platz,
           (unsigned long)groessen[EB_PLAETZE_HAND]);
    ticks = welt.tick;
    summe = eb_welt_pruefsumme(&welt);
    pruefe(nur_kern(stufe, ticks) == summe, "Durchspielen: gleiches Ergebnis wie ohne Oberfläche");
    return fehler == 0 ? 0 : 1;
}
