/* Alle Geräusche des Spiels. Das Programm rechnet sie beim Start aus, es gibt
   keine Aufnahmen. Nur ganze Zahlen, damit sie überall gleich klingen.
   Nummern: EB_KLANG_... in oberflaeche/eb_klang.h */
#ifndef EB_TOENE_H
#define EB_TOENE_H

#include <stdint.h>

#include "eb_klang.h"

#define EB_TON_RATE 22050 /* Werte je Sekunde, ein Kanal */

#define EB_TON_DAMPF EB_KLAENGE /* ein Auspuffschlag der Lok, für das Fahrgeräusch */
#define EB_TOENE (EB_KLAENGE + 1)

void eb_toene_rechnen(void);

/* Ergebnis: Anzahl der Werte */
uint32_t eb_toene_laenge(uint8_t ton);
const int16_t *eb_toene_werte(uint8_t ton);

#endif
