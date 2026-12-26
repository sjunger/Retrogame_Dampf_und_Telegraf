/* Maus und Tastatur des Amiga. Beide werden 50-mal in der Sekunde aus dem
   Interrupt am Bildanfang abgefragt, auch wenn das Spiel gerade zeichnet. */
#ifndef EB_AMIGA_EINGABE_H
#define EB_AMIGA_EINGABE_H

#include <stdint.h>

/* Vor der Übernahme der Hardware, einmal */
void eb_eingabe_start(void);
/* Interrupt an (1) oder aus (0), nur bei übernommener Hardware. am_bildanfang
   läuft im Interrupt, bevor die Mauszeiger-Daten gelesen werden */
void eb_eingabe_an(uint8_t an, void (*am_bildanfang)(void));

/* Wartet auf den nächsten Bildanfang. Nur bei eingeschaltetem Interrupt */
void eb_eingabe_bildanfang(void);
/* 1 = Maus und Tastatur nicht beachten. Für den Bedienungstest: Sonst stört es ihn,
   wenn die Maus des Rechners das Fenster des Emulators streift */
extern volatile uint8_t eb_eingabe_taub;

uint8_t eb_eingabe_bild(void); /* zählt mit jedem Bild weiter, solange der Interrupt an ist */

/* Stelle, an der der Zeiger sofort zu sehen ist: Er folgt der Maus auch, wenn das
   Spiel für ein Bild länger braucht */
extern volatile int16_t eb_eingabe_x, eb_eingabe_y;
/* Das Spiel meldet, wo die Maus für es steht */
void eb_eingabe_abgleichen(int16_t x, int16_t y);

/* Was der Interrupt meldet, zum Prüfen auch direkt */
void eb_eingabe_maus(int8_t dx, int8_t dy, uint8_t knoepfe);
void eb_eingabe_taste(uint8_t code, uint8_t gedrueckt);

#endif
