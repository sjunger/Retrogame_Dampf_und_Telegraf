/* Programmsymbol für den Desktop: das Erkennungsbild als abgerundetes Quadrat */
#ifndef EB_SYMBOL_H
#define EB_SYMBOL_H

#include <stdint.h>

/* Zeichnet seite x seite Punkte zu je 4 Byte: rot, grün, blau, Deckkraft. Außen bleiben
   rand Punkte durchsichtig. eb_grafik_start muss vorher gelaufen sein. */
void eb_symbol_zeichnen(uint8_t *punkte, int seite, int rand);

#endif
