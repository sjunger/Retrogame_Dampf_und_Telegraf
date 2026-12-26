/* Bildausgabe des Atari ST am Schwarzweiß-Monitor, 640 x 400 Punkte. Die Aufrufe
   entsprechen leinwand.h, dahin leiten leinwand_st.c und bild.c weiter.

   Gerechnet wird weiter mit 320 x 200 Punkten in 16 Farben. Erst was in den Ring
   oder das Deckbild kommt, wird zu Mustern, siehe muster_sw.h. Aus einer Zeile
   von 160 Byte werden so zwei von 80 Byte an derselben Stelle. */
#ifndef EB_LEINWAND_SW_H
#define EB_LEINWAND_SW_H

#include "leinwand.h"

void eb_sw_start(void);
/* Macht aus einer Zelle oder dem Bild eines Fahrzeugs Muster. Je Zeile danach
   zwei 32-Bit-Werte: obere und untere feine Zeile */
void eb_sw_wandeln(const uint16_t (*quelle)[EB_EBENEN], uint32_t *ziel);
/* Ergebnis 0 = eb_sw_wandeln rechnet nicht, was in muster_sw.h steht */
uint8_t eb_sw_pruefen(void);
void eb_sw_block_setzen(uint8_t *ring, int16_t x, int16_t y, const uint32_t *q);
void eb_sw_karte(uint8_t *schirm, const uint8_t *ring, int16_t zelle_x, int16_t karte_y, int16_t von,
                 int16_t bis, int16_t oben, int16_t unten);
void eb_sw_decke(uint8_t *schirm, const uint8_t *deckbild, eb_rechteck r);
void eb_sw_fahrzeug(uint8_t *schirm, const eb_fahrzeugbild *b, int16_t x, int16_t oben,
                    uint8_t erste, uint8_t zeilen);
void eb_sw_zeiger(uint8_t *schirm, const uint16_t *innen, const uint16_t *rand, int16_t links,
                  int16_t oben);
uint8_t eb_sw_punkt(const uint8_t *schirm, int16_t x, int16_t y);

/* In dieselbe Farbe: 16 Punkte ab der Gruppe, zeilen Zeilen nach unten */
void eb_sw_spalte(uint8_t *bild, uint16_t gruppe, uint16_t y, uint16_t maske, uint16_t zeilen,
                  uint8_t farbe);
/* Eine Zeile Schrift: je Gruppe ein Wort, 1 = Punkt */
void eb_sw_schrift(uint8_t *bild, uint16_t y, uint16_t gruppe, const uint16_t *zeile, uint16_t anzahl,
                   uint8_t farbe);
void eb_sw_worte(uint8_t *bild, int16_t y, int16_t von, int16_t bis,
                 uint16_t (*worte)[1 + EB_EBENEN]);

#endif
