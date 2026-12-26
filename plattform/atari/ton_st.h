#ifndef EB_TON_ST_H
#define EB_TON_ST_H

#include <stdint.h>

#define EB_YM_REGISTER 14 /* 14 und 15 steuern das Diskettenlaufwerk */

/* Schreibt ein Register des Soundchips. Bei Register 7 zählen nur die unteren
   sechs Bits, die anderen gehören zum Laufwerk */
void eb_ym_schreiben(uint8_t reg, uint8_t wert);
uint8_t eb_ym_lesen(uint8_t reg);

/* Sofort still, danach beginnt alles von vorn */
void eb_stimmen_still(void);

#endif
