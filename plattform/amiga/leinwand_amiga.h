/* Zusätzlich zu leinwand.h, nur auf dem Amiga */
#ifndef EB_LEINWAND_AMIGA_H
#define EB_LEINWAND_AMIGA_H

#include <stdint.h>

void eb_leinwand_freigeben(void);
/* Schaltet die Anzeige ein, bei übernommener Hardware */
void eb_leinwand_an(void);
/* Im Interrupt am Bildanfang: setzt den Mauszeiger */
/* Steht jeder Punkt dort, wo er hingehört? 0 = ja, sonst je falscher Ecke ein Bit */
uint8_t eb_leinwand_anzeige_pruefen(void);
void eb_leinwand_bildanfang(void);
void eb_leinwand_blitter_warten(void);

#endif
