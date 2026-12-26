/* Gelände der Karte: Wiese, Wald, Hügel, Berge und Flüsse mit weichen Übergängen.
   Jedes Feld hängt nur von den Feldern im Umkreis von zwei Feldern ab. */
#ifndef EB_LANDSCHAFT_H
#define EB_LANDSCHAFT_H

#include "eb_grafik.h"
#include "eb_karte.h"

/* Zeichnet ein Feld mit seite x seite Punkten, seite ist 16, 8 oder 4 */
void eb_landschaft_feld(const eb_karte *karte, uint8_t x, uint8_t y, int seite, uint8_t *punkte);

/* Abstand eines Punkts (16 je Feld, vom Kartenrand) zur Mitte des nächsten
   Flusses in 1/16 Punkt, 255 = weit weg */
uint8_t eb_landschaft_fluss(const eb_karte *karte, int x, int y);

/* Ein Baum für Bilder. x, y ist der Fuß */
void eb_landschaft_baum(const eb_flaeche *f, int x, int y, uint8_t tannenbaum);

/* Für den Amiga AGA, der das Gelände aus Stücken zusammensetzt: was auf Feld x, y
   wächst, ohne Boden. links, oben: Ecke des Felds auf der Fläche */
void eb_landschaft_bewuchs(const eb_flaeche *f, const eb_karte *karte, int x, int y, int links,
                           int oben);

/* 1 = Punkt x, y des mittleren Felds gehört zu den Geländearten in bits */
uint8_t eb_landschaft_uebergang(const uint8_t nachbarn[3][3], int x, int y, int bits);

#endif
