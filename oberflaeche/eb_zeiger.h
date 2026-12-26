/* Mauszeiger: 16 x 16 Punkte, zwei Bitmuster. Passt so auch als
   Hardware-Sprite auf den Amiga. */
#ifndef EB_ZEIGER_H
#define EB_ZEIGER_H

#include <stdint.h>

#define EB_ZEIGER_SEITE 16

typedef struct {
    uint8_t punkt_x; /* Stelle, die klickt */
    uint8_t punkt_y;
    uint16_t rand[EB_ZEIGER_SEITE];  /* dunkel */
    uint16_t innen[EB_ZEIGER_SEITE]; /* hell */
} eb_zeiger;

extern const eb_zeiger eb_zeiger_pfeil;
extern const eb_zeiger eb_zeiger_ziehen;

#endif
