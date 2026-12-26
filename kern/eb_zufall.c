#include "eb_zufall.h"

void eb_zufall_start(eb_zufall *z, uint32_t startwert)
{
    z->zustand = startwert != 0 ? startwert : (uint32_t)0x9E3779B9;
}

uint32_t eb_zufall_naechste(eb_zufall *z)
{
    uint32_t x = z->zustand;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    z->zustand = x;
    return x;
}

uint16_t eb_zufall_bis(eb_zufall *z, uint16_t anzahl)
{
    /* Obere 16 Bit mal Anzahl: eine 16-Bit-Multiplikation, keine Division */
    const uint16_t oben = (uint16_t)(eb_zufall_naechste(z) >> 16);

    return (uint16_t)(((uint32_t)oben * anzahl) >> 16);
}
