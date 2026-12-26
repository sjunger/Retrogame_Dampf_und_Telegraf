/* AGA: 8 Bitplanes, 256 Farben. Kurztest für Bildrate und Speicher: Die 16
   Testfarben werden in 15 Helligkeiten benutzt, die Farben 241 bis 243
   gehören dem Mauszeiger. */
#ifndef EB_AMIGA_ANZEIGE_H
#define EB_AMIGA_ANZEIGE_H

#include <stdint.h>

#define EB_EBENEN 8
#define EB_BPLCON3 0x0C00
#define EB_BPLCON4 0x00FF /* Sprites: Farben ab 240 */
#define EB_ZEIGER_SPRITE 0

void eb_anzeige_palette(void);

/* Farbe eines Kachelpunkts in der Palette dieser Version */
uint8_t eb_anzeige_farbe(uint8_t farbe, uint8_t kachel, uint8_t x, uint8_t y);

#endif
