/* OCS: 5 Bitplanes, 32 Farben. Die Testkarte nutzt davon 16, die Farben 16 bis
   18 gehören den Gegnern und 21 und 22 dem Mauszeiger. */
#ifndef EB_AMIGA_ANZEIGE_H
#define EB_AMIGA_ANZEIGE_H

#include <stdint.h>

#define EB_EBENEN 5
/* Nur für den Fall, dass die OCS-Version auf einem Amiga 1200 läuft */
#define EB_BPLCON3 0x0C00
#define EB_BPLCON4 0x0011
#define EB_ZEIGER_SPRITE 2 /* bestimmt die Farben des Mauszeigers */

void eb_anzeige_palette(void);

/* Farbe eines Kachelpunkts in der Palette dieser Version */
uint8_t eb_anzeige_farbe(uint8_t farbe, uint8_t kachel, uint8_t x, uint8_t y);

#endif
