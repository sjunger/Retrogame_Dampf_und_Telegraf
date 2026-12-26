/* Zufallsgenerator (xorshift32 nach George Marsaglia).
   Braucht nur Schieben und XOR und ist deshalb auch auf dem 68000 schnell. */
#ifndef EB_ZUFALL_H
#define EB_ZUFALL_H

#include <stdint.h>

typedef struct {
    uint32_t zustand; /* nie 0 */
} eb_zufall;

/* Startwert setzen. 0 ist erlaubt und wird durch einen festen Wert ersetzt. */
void eb_zufall_start(eb_zufall *z, uint32_t startwert);

/* Nächste Zufallszahl, 1 bis 0xFFFFFFFF */
uint32_t eb_zufall_naechste(eb_zufall *z);

/* Zufallszahl von 0 bis anzahl - 1. Bei anzahl 0 ist das Ergebnis 0. */
uint16_t eb_zufall_bis(eb_zufall *z, uint16_t anzahl);

#endif
