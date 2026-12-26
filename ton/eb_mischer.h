/* Mischt die Geräusche zu einem Kanal. Die Plattform holt sich fertige Werte
   und sorgt dafür, dass nie zwei dieser Funktionen gleichzeitig laufen. */
#ifndef EB_MISCHER_H
#define EB_MISCHER_H

#include <stdint.h>

#include "eb_toene.h"

/* Rechnet auch die Geräusche aus */
void eb_mischer_start(void);

/* 0 (still) bis EB_LAUTSTAERKEN */
void eb_mischer_lautstaerke(uint8_t stufe);

/* klaenge: ein Bit je Geräusch, wie in eb_spiel */
void eb_mischer_spielen(uint16_t klaenge);

/* Fahrgeräusch. staerke 0 (keins) bis 255, tempo wie im Spiel */
void eb_mischer_fahrt(uint8_t staerke, uint8_t tempo);

/* Blendet die Titelmelodie aus */
void eb_mischer_melodie_aus(void);

/* Die nächsten Werte, EB_TON_RATE je Sekunde */
void eb_mischer_holen(int16_t *ziel, uint32_t anzahl);

#endif
