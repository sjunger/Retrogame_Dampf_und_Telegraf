/* Einfache Testgrafik mit 16 Farben, nur noch für die Testkarte der AGA-Version. Die
   16 Farben gelten überall weiter für Fenster und Text. */
#ifndef EB_KACHELN_H
#define EB_KACHELN_H

#include <stdint.h>

#include "eb_karte.h"

#define EB_FARBEN 16
#define EB_FARBE_SCHWARZ 0
#define EB_FARBE_PAPIER 1
#define EB_FARBE_TEXT 2
#define EB_FARBE_LEISTE 3
#define EB_FARBE_LAUB 6 /* dunkles Grün */
#define EB_FARBE_GRAU 11
#define EB_FARBE_DACH 14 /* Rot */
#define EB_FARBE_WEISS 15
/* Ab EB_FARBEN: Farben der Gegner. Bisher kennt sie nur der Desktop */
#define EB_FARBE_FIRMA(firma) \
    ((uint8_t)((firma) == 0 ? EB_FARBE_DACH : EB_FARBEN + (firma) - 1))

#define EB_KACHEL_VARIANTEN 4
#define EB_KACHEL_ANZAHL (EB_GELAENDE_ARTEN * EB_KACHEL_VARIANTEN)

/* Rot, Grün, Blau mit je 4 Bit (0 bis 15), wie beim Amiga */
extern const uint8_t eb_farben[EB_FARBEN][3];

/* Zeichnet eine Kachel, 16 x 16 Punkte mit je einem Byte (Farbe 0 bis 15).
   nummer: 0 bis EB_KACHEL_ANZAHL - 1 */
void eb_kachel_erzeugen(uint8_t nummer, uint8_t *punkte);

/* Kachelnummer für ein Feld der Karte */
uint8_t eb_kachel_nummer(const eb_karte *karte, uint8_t x, uint8_t y);

#endif
