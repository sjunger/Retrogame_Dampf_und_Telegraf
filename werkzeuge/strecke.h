/* Günstigste Strecken suchen, für das Balancieren und die Vorführung.
   Braucht viel Speicher und läuft deshalb nur am Desktop. */
#ifndef EB_STRECKE_H
#define EB_STRECKE_H

#include "eb_welt.h"

/* Je Feld die Richtung, in der es zum Ziel weitergeht */
extern uint8_t eb_strecke_weiter[EB_KARTE_FELDER];

/* Günstigste Strecke zwischen zwei Feldern nach Baukosten. Umfährt fremde
   Städte und benutzt vorhandenes Gleis mit. */
void eb_strecke_suchen(const eb_welt *welt, uint16_t start, uint16_t ziel);

/* Womit fährt man zwischen zwei Städten sinnvoll? Reihum alles, was eine hat
   und die andere braucht. Ergebnis: Anzahl der Wagen, höchstens 6 */
uint8_t eb_wagen_waehlen(const eb_welt *welt, uint8_t a, uint8_t b, uint8_t *liste);

#endif
