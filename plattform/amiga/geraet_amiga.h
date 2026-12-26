#ifndef EB_GERAET_AMIGA_H
#define EB_GERAET_AMIGA_H

#include <stdint.h>

uint8_t eb_geraet_uebernommen(void); /* 1 = das Betriebssystem ist abgeschaltet */
/* Betriebssystem für Dateizugriffe einschalten (1) und wieder abschalten (0), nur
   nach der Übernahme */
void eb_geraet_wecken(uint8_t an);

/* In datei_amiga.c. Vor dem Abschalten des Betriebssystems und danach */
void eb_laufwerk_abgeben(void);
uint8_t eb_laufwerk_andere(void); /* noch abgeschaltet: andere Diskette? */
/* fuer_immer: Das Spiel ist zu Ende, das Betriebssystem kümmert sich wieder selbst */
void eb_laufwerk_zurueckholen(uint8_t andere, uint8_t fuer_immer);

#endif
