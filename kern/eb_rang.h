/* Rangliste: Firmenwerte im Lauf der Jahre und der Platz am Zieltag.

   Zu jedem 1. Januar merkt sich das Spiel den Wert jeder Firma. Am 1. Januar
   des Zieljahrs hält es dazu fest, wer auf welchem Platz steht. Danach geht das
   Spiel weiter, dieses Ergebnis bleibt. Firmenwerte sind öffentlich wie Kurse
   und gehören nicht zum Kenntnisstand. */
#ifndef EB_RANG_H
#define EB_RANG_H

#include <stdint.h>

#include "eb_welt.h"

void eb_rang_anlegen(eb_welt *welt);

/* Nach EB_BEFEHL_GRUENDEN */
void eb_rang_gruenden(eb_welt *welt, uint8_t firma);

/* Zum 1. Januar, wenn alle Werte feststehen und Pleiten aufgelöst sind */
void eb_rang_neujahr(eb_welt *welt);

/* Platz nach dem Firmenwert am letzten 1. Januar, 1 = der höchste. Gleiche
   Werte teilen sich einen Platz. 0 = Die Firma gibt es nicht (mehr). */
uint8_t eb_rang_platz(const eb_welt *welt, uint8_t firma);

/* Firmen, die es jetzt gibt */
uint8_t eb_rang_anzahl(const eb_welt *welt);

/* So viele Jahre stehen in welt->verlauf, mindestens 1 */
uint8_t eb_rang_jahre(const eb_welt *welt);

#endif
