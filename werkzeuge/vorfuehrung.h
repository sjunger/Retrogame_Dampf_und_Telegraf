/* Vorbereitetes Streckennetz zum Zuschauen, solange man im Spiel noch nicht
   selbst bauen kann. */
#ifndef EB_VORFUEHRUNG_H
#define EB_VORFUEHRUNG_H

#include "eb_welt.h"

/* Legt eine Welt an, verbindet acht Städte um die Kartenmitte und lässt Züge
   fahren. Startkapital: zwei Millionen Taler, sonst gelten die Werte aus
   daten/spiel. Ergebnis 0 (NULL) = etwas wurde abgelehnt. */
eb_welt *eb_vorfuehrung(void *speicher, uint32_t groesse, uint32_t startwert);

/* Setzt eine zweite Firma dazu: Sie verbindet zwei Städte der ersten auf eigenem
   Gleis, das deren Strecken kreuzt, und lässt einen Zug fahren. Ergebnis 0 =
   hat nicht geklappt. */
int eb_vorfuehrung_konkurrenz(eb_welt *welt);

#endif
