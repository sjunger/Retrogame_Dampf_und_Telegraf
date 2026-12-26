/* Atari ST am Schwarzweiß-Monitor: Aus jedem Punkt mit einer der 16 Farben wird
   ein Muster aus 2 x 2 feinen Punkten. Bit 0 links oben, 1 rechts oben, 2 links
   unten, 3 rechts unten, 1 = schwarz.

   Papier und Wiese sind weiß, Schrift, Titelleisten und eigene Gleise schwarz,
   Wald grau, Wasser quer gestreift. */
#ifndef EB_MUSTER_SW_H
#define EB_MUSTER_SW_H

#include <stdint.h>

#define EB_MUSTER_SW                                                                               \
    {15, 0, 15, 1, 0, 8, 14, 9, 8, 15, 4, 6, 3, 0, 5, 0}

/* Gemusterte Schrift wäre kaum zu lesen: schwarz, weiß oder für Unwichtiges grau */
static inline uint8_t eb_textfarbe_sw(uint8_t farbe)
{
    switch (farbe) {
    case 1:
    case 3:
    case 15:
        return 15;
    case 10:
    case 11:
        return 11;
    default:
        return 0;
    }
}

/* Dasselbe für 16 Punkte auf einmal: aus vier Bitplanes je ein Wort für die vier
   Ecken. Ändert sich die Liste oben, muss auch das hier neu gerechnet werden,
   "altkarte_atari pruefen" vergleicht beides */
static inline void eb_muster_sw_worte(const uint16_t p[4], uint16_t m[4])
{
    const uint16_t a = p[0], b = p[1], c = p[2], d = p[3];
    const uint16_t nc = (uint16_t)~c, nd = (uint16_t)~d, na = (uint16_t)~a, nb = (uint16_t)~b;
    const uint16_t k = (uint16_t)(nc & ((nd & na) | (d & nb & a)));   /* 0, 2, 9: alle vier */
    const uint16_t cna = (uint16_t)(c & na);                          /* 4, 6, 12, 14 */
    const uint16_t dncb = (uint16_t)(d & nc & b);                     /* 10, 11 */

    m[0] = (uint16_t)(k | (nd & a & b) | (d & cna));                  /* 3, 7 und 12, 14 */
    m[1] = (uint16_t)(k | (nd & cna & b) | (dncb & a) | (d & cna & nb)); /* 6, 11, 12 */
    m[2] = (uint16_t)(k | (cna & b) | dncb);                          /* 6, 14 und 10, 11 */
    m[3] = (uint16_t)(k | (nd & c & (a | b)) | (d & nc & nb & na));   /* 5, 6, 7 und 8 */
}

#endif
