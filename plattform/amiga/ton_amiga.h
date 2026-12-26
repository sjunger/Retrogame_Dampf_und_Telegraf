#ifndef EB_TON_AMIGA_H
#define EB_TON_AMIGA_H

#include <stdint.h>

#define EB_KANAELE 4 /* 0 und 3 links, 1 und 2 rechts */

/* Die vier Tonkanäle. maske: ein Bit je Kanal */
void eb_paula_aus(uint8_t maske);
void eb_paula_an(uint8_t maske);
/* Gilt, wenn der Kanal anfängt oder mit dem vorigen Stück fertig ist */
void eb_paula_daten(uint8_t kanal, const uint16_t *daten, uint16_t worte);
void eb_paula_periode(uint8_t kanal, uint16_t periode);
void eb_paula_laut(uint8_t kanal, uint8_t laut); /* bis 64 */

/* Sofort still. Vor Dateizugriffen und am Ende */
void eb_stimmen_still(void);

#endif
