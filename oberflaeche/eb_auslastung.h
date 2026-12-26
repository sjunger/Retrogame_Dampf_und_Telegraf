/* Misst, wie viel Prozent der Zeit ein Gleis belegt ist. Fährt ein Zug von
   einem Halteplatz zum nächsten, ist der ganze Abschnitt dazwischen für alle
   anderen gesperrt, bis er ankommt. Genau das wird gezählt.

   Gehört nur zur Anzeige und steht nicht im Spielstand: Nach dem Laden beginnt
   die Messung neu. Gespeichert werden nur Gleisstücke, auf denen schon ein Zug
   fuhr. Das braucht rund 100 KByte, zu viel für Geräte mit 1 MByte. */
#ifndef EB_AUSLASTUNG_H
#define EB_AUSLASTUNG_H

#include <stdint.h>

#include "eb_welt.h"

/* Im Szenario bis 1914 werden mit allen Firmen rund 860 Stücke je befahren. Sind
   alle Plätze vergeben, zählen weitere Stücke nicht mit. */
#define EB_STUECKE 4096
#define EB_STELLEN 8192 /* Zweierpotenz, doppelt so viele wie Stücke */
#define EB_PFAD 512 /* Gleisstücke eines Abschnitts, längere zählen nur zum Teil */

typedef struct {
    /* Ein Stück: Feld und Richtung 0 bis 3 */
    uint16_t feld[EB_STUECKE];
    uint8_t richtung[EB_STUECKE];
    uint8_t prozent[EB_STUECKE]; /* Mittel der letzten Monate */
    uint8_t tage[EB_STUECKE];    /* belegte Tage im laufenden Monat */
    uint16_t anzahl;
    uint16_t stelle[EB_STELLEN]; /* zum Suchen: Nummer des Stücks plus 1, 0 = frei */
    uint16_t pfad[EB_MAX_ZUEGE][EB_PFAD]; /* Nummern der Stücke */
    uint16_t laenge[EB_MAX_ZUEGE]; /* 0 = fährt gerade nicht */
    uint16_t bis[EB_MAX_ZUEGE];
    uint8_t monate;       /* abgeschlossene, höchstens 255 */
    uint8_t dieser_monat; /* gemessene Tage */
} eb_auslastung;

void eb_auslastung_start(eb_auslastung *a);

/* Nach jedem Tick aufrufen */
void eb_auslastung_tick(eb_auslastung *a, const eb_welt *welt);

/* Prozent für das Gleisstück von einem Feld in eine Richtung (0 bis 7) */
uint8_t eb_auslastung_stueck(const eb_auslastung *a, uint16_t feld, uint8_t richtung);

/* Das am stärksten belegte Gleisstück auf dem Feld */
uint8_t eb_auslastung_feld(const eb_auslastung *a, const eb_karte *karte, uint16_t feld);

#endif
