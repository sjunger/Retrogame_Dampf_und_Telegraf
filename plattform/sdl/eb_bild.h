/* Bildspeicher für den Desktop: ein Byte je Punkt. Enthält kein SDL und
   lässt sich deshalb ohne Fenster testen. */
#ifndef EB_BILD_H
#define EB_BILD_H

#include "eb_grafik.h"
#include "eb_spiel.h"

#define EB_BILD_BREITE 640
#define EB_BILD_HOEHE 360

/* eb_bild[y][x] ist die Farbe eines Punkts */
extern uint8_t (*const eb_bild)[EB_BILD_BREITE];

/* Farben des Desktops, siehe eb_grafik.h */
#define EB_BILD_FARBEN EB_G_FARBEN
const uint8_t *eb_bild_farbe(uint8_t farbe); /* Rot, Grün, Blau, je 0 bis 255 */

/* Einmal vor dem ersten Zeichnen aufrufen */
void eb_bild_start(void);

/* Zeichnet Karte, Leisten und, wenn gewünscht, den Mauszeiger */
void eb_bild_zeichnen(const eb_spiel *s, uint8_t mit_zeiger);

#endif
