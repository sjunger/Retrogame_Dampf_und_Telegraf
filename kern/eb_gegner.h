/* Computergegner: baut Strecken, kauft und erneuert Züge und kümmert sich um
   sein Geld. Er gibt dieselben Befehle wie ein Spieler und weiß nur, was seine
   Firma weiß: Karte, Angebot und Bedarf, die eigene Firma und die Preise aus
   eb_nachricht.h.

   Alle Gegner teilen sich eine Planung (welt->planung) und kommen nacheinander
   an die Reihe. Je Tick geschieht nur ein kleiner Schritt, zum Beispiel ein
   Feld der Wegsuche oder die Bewertung einer Fahrtrichtung. Mehr Zeit ist auf
   dem Atari ST nicht übrig. */
#ifndef EB_GEGNER_H
#define EB_GEGNER_H

#include <stdint.h>

#include "eb_welt.h"

/* Neues Spiel: Niemand plant etwas */
void eb_gegner_anlegen(eb_welt *welt);

/* Ein kleiner Schritt */
void eb_gegner_tick(eb_welt *welt);

/* Bricht ab, was diese Firma gerade plant */
void eb_gegner_abbrechen(eb_welt *welt, uint8_t firma);

/* Für den Spielstand: Gehört die Wegsuche gerade zum Zustand? */
uint8_t eb_gegner_sucht(const eb_welt *welt);

/* Nach dem Laden: Sind die Werte erlaubt? */
uint8_t eb_gegner_gueltig(const eb_welt *welt);

#endif
