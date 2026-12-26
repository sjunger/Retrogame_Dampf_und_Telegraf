/* Verzierte Fassung der Oberfläche: Rahmen aus Holz und Papier, farbige Symbole.
   Arten und Werte stehen in oberflaeche/eb_zeichnen.h. */
#ifndef EB_SCHMUCK_H
#define EB_SCHMUCK_H

#include "eb_grafik.h"

uint8_t eb_schmuck(const eb_flaeche *f, uint8_t art, int x, int y, int breite, int hoehe, int wert);

#endif
