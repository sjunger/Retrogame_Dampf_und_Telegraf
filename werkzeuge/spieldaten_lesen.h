/* Liest die Spieldaten aus waren.txt, betriebe.txt, loks.txt, werte.txt
   und gegner.txt, dazu die Karte aus staedte.txt, gelaende.txt und hoehen.txt
   und das Szenario aus szenario.txt. */
#ifndef SPIELDATEN_LESEN_H
#define SPIELDATEN_LESEN_H

#include "eb_spieldaten.h"

#define DATENNAME_MAX 24

typedef struct {
    eb_spieldaten daten;
    char waren[EB_MAX_WAREN][DATENNAME_MAX];
    char betriebe[EB_MAX_BETRIEBSARTEN][DATENNAME_MAX];
    char loks[EB_MAX_LOKARTEN][DATENNAME_MAX];
    char gegner[EB_CHARAKTERE][DATENNAME_MAX];
    /* Nur nach startkarte_lesen, sonst ist daten.karte NULL */
    char staedte[EB_MAX_STAEDTE][DATENNAME_MAX];
    eb_startstadt startstaedte[EB_MAX_STAEDTE];
    uint8_t gelaende[EB_KARTE_FELDER];
    eb_startkarte karte;
    char ereignisnamen[EB_MAX_EREIGNISSE][DATENNAME_MAX];
    eb_aufgabe aufgaben[EB_MAX_AUFGABEN];
    eb_ereignis ereignisse[EB_MAX_EREIGNISSE];
    eb_szenario szenario;
} spieldaten_t;

/* Ergebnis 1 = in Ordnung, 0 = Fehler, die Meldungen stehen auf stderr */
int spieldaten_lesen(const char *ordner, spieldaten_t *ziel);
/* Danach aufrufen, wenn das Spiel auf der festen Karte stattfinden soll */
int startkarte_lesen(const char *ordner, spieldaten_t *ziel);
/* Dasselbe aus dem Ordner karte neben dem Ordner der Spieldaten */
int startkarte_daneben_lesen(const char *spielordner, spieldaten_t *ziel);

/* Steht am Ende des Aufrufs "leicht", "mittel" oder "schwer"? Nimmt das Wort
   weg und liefert EB_STUFE_..., sonst EB_STUFE_SCHWER */
int stufe_lesen(int *argc, char *argv[]);

#endif
