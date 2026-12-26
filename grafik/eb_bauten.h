/* Was Menschen auf die Karte stellen: Städte, Betriebe, Gleise, Bahnhöfe und
   Züge. Stil und Farben wie in eb_grafik.h. */
#ifndef EB_BAUTEN_H
#define EB_BAUTEN_H

#include "eb_grafik.h"
#include "eb_welt.h"

/* Lage der Karte: Der Punkt links, oben der Karte liegt bei 0, 0 der Fläche.
   stufe wie in eb_ansicht: 4, 3 oder 2 für 16, 8 oder 4 Punkte je Feld */
typedef struct {
    eb_flaeche flaeche;
    int links;
    int oben;
    int stufe;
} eb_blick;

/* Häuser und Betriebe aller Städte. Je mehr Einwohner, desto mehr Häuser. Neue
   kommen außen dazu, die alten bleiben stehen. */
void eb_bauten_staedte(const eb_blick *b, const eb_welt *welt);

/* So viele Häuser hat eine Stadt mit so vielen Einwohnern */
int eb_bauten_haeuser(int32_t einwohner);

/* Gleise mit Ausweichstellen und Bahnsteigen. Fremde haben Schienen in ihrer
   Firmenfarbe. Nur für die Stufen 4 und 3 */
void eb_bauten_gleise(const eb_blick *b, const eb_welt *welt, uint8_t ich);

/* Alle Bahnhofsgebäude und Signale der Ausweichstellen, Stufen 4 und 3 */
void eb_bauten_bahnhoefe(const eb_blick *b, const eb_welt *welt);

/* Lok oder Wagen. x, y: Mitte auf der Karte in 1/256 Feld. dx, dy: wohin sie
   zeigt. ware: EB_LOK, EB_LEER oder Nummer der Ladung. Stufen 4 und 3 */
#define EB_LOK 255
#define EB_LEER 254
void eb_bauten_fahrzeug(const eb_blick *b, int x, int y, int dx, int dy, uint8_t ware,
                        uint8_t firmenfarbe);

/* Einzelne Gebäude für Bilder, nahe Stufe. Beim Betrieb ist x, y die Mitte
   unten, sonst die linke obere Ecke der Wand */
void eb_bauten_haus(const eb_flaeche *f, int x, int y, int n);
void eb_bauten_stadthaus(const eb_flaeche *f, int x, int y, int n);
void eb_bauten_kirche(const eb_flaeche *f, int x, int y);
void eb_bauten_betrieb(const eb_flaeche *f, int art, int x, int y);

/* Dampfwolke, alter 0 bis 255. Stufen 4 und 3 */
void eb_bauten_rauch(const eb_blick *b, int x, int y, int alter);

#endif
