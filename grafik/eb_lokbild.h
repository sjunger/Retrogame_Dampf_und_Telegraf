/* Loks und Wagen von der Seite, etwa 6 Punkte je Meter, Fahrt nach rechts */
#ifndef EB_LOKBILD_H
#define EB_LOKBILD_H

#include "eb_grafik.h"

#define EB_LOKBILDER 10 /* Reihenfolge wie in daten/spiel/loks.txt */

/* x ist der rechte Rand, y die Oberkante der Schiene. Ergebnis: Breite in
   Punkten, die Lok zusammen mit ihrem Tender */
int eb_lokbild_lok(const eb_flaeche *f, int x, int y, uint8_t art);
int eb_lokbild_wagen(const eb_flaeche *f, int x, int y, uint8_t ware, uint8_t leer);

/* Ort des Schornsteins vom rechten Rand aus, für den Dampf */
int eb_lokbild_schornstein(uint8_t art);

#endif
