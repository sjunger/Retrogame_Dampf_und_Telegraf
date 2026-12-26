/* Gelände für Amiga und Atari ST: Wiese, Wald, Hügel, Berge und Flüsse.
   Nur gelaende.c weiß, wie es gezeichnet wird. Mit 256 Farben tritt an seine
   Stelle gelaende_256.c, das Gelände vom Desktop. */
#ifndef EB_GELAENDE_H
#define EB_GELAENDE_H

#include <stdint.h>

#include "zelle.h"

void eb_gelaende_start(void);

/* Kacheln, die fertig gezeichnet bereitliegen: Felder der nahen Stufe, um die
   herum alles gleich ist. Das ist der häufigste Fall */
#if EB_EBENEN == 8
#define EB_KACHELN_FERTIG 64
#else
#define EB_KACHELN_FERTIG 16
#endif
#define EB_KEINE_KACHEL 255
uint8_t eb_gelaende_kachel(const eb_karte *karte, uint8_t x, uint8_t y);
/* Dasselbe für blasses Gelände: Ohne Fluss in der Nähe ist überall Wiese */
uint8_t eb_gelaende_kachel_blass(const eb_karte *karte, uint8_t x, uint8_t y);
const uint16_t (*eb_gelaende_fertig(uint8_t kachel))[EB_EBENEN];

/* Zeichnet das Gelände in Zelle x, y. blass = 1: ohne Wald und Berge, für die
   Overlays */
void eb_gelaende_zelle(const eb_karte *karte, uint8_t stufe, int16_t x, int16_t y, uint8_t blass,
                       uint16_t ziel[EB_ZELLE][EB_EBENEN]);

#if EB_EBENEN == 8
/* Wo auf einem Flussfeld Ufer und Wasser sind. Ergebnis 0 = kein Fluss */
uint8_t eb_gelaende_wasser(const eb_karte *karte, uint8_t x, uint8_t y, uint16_t maske[EB_ZELLE]);
#endif

/* Ein Feld der nahen Stufe immer aus Stücken, nie die fertige Kachel */
void eb_gelaende_einzeln(const eb_karte *karte, uint8_t x, uint8_t y, uint8_t blass,
                         uint16_t ziel[EB_ZELLE][EB_EBENEN]);

#endif
