/* Schreibt die Karte mit Gleisen und Bahnhöfen als BMP-Bild. */
#ifndef KARTE_BMP_H
#define KARTE_BMP_H

#include "eb_karte.h"

/* Ein Feld ist 4 x 4 Pixel groß. Ergebnis 0 = geschrieben, 1 = Fehler. */
int karte_bmp_schreiben(const char *name, const eb_karte *karte);

#endif
