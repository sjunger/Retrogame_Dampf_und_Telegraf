/* Die Karte mit allem, was fest auf ihr steht: Städte, Bahnhöfe, Leitungen, Städtenamen,
   Kreise der Overlays, Bauvorschau und Halte des Fahrplans. Zeichnet Zelle für
   Zelle und sagt, welche Zellen sich geändert haben. Züge, Leisten und Fenster
   gehören nicht dazu. */
#ifndef EB_KARTENBILD_H
#define EB_KARTENBILD_H

#include <stdint.h>

#include "bild.h"
#include "eb_spiel.h"
#include "gelaende.h"
#include "zelle.h"

/* Zellen im Bild, auch angeschnittene. Senkrecht steht die Karte an jeder Stelle,
   waagerecht nicht auf jedem Gerät */
#define EB_AUSSCHNITT_X (EB_BILD_BREITE / EB_ZELLE + (EB_BILD_RASTER < EB_ZELLE))
#define EB_AUSSCHNITT_Y ((EB_BILD_HOEHE - 2 * EB_LEISTE_HOEHE + 2 * EB_ZELLE - 2) / EB_ZELLE)

/* Einmal vor allem anderen, nach eb_zelle_start */
void eb_kartenbild_start(void);

/* Sucht zusammen, was im Ausschnitt ab Zelle zx, zy auf der Karte steht. Nach
   jeder Eingabe, jedem Tag im Spiel und jedem Verschieben aufrufen. */
/* rand = 1: nur, was in Zellen ragt, die beim letzten Mal nicht zum Ausschnitt
   gehörten. Kennungen und Bilder stimmen dann nur dort */
void eb_kartenbild_sammeln(const eb_spiel *s, int16_t zx, int16_t zy, uint8_t rand);

/* Danach plant das Sammeln alle Städte neu, auch beim Verschieben. Für eine andere
   Welt */
void eb_kartenbild_vergessen(void);

/* Kennzahl für alles Gesammelte in einer Zelle, gezählt ab dem Ausschnitt.
   Bleibt sie gleich, sieht die Zelle gleich aus. 0 = dort steht nichts */
extern uint16_t eb_kartenbild_kennung[EB_AUSSCHNITT_Y][EB_AUSSCHNITT_X];

/* Dasselbe für Gleise, Bahnhöfe und Leitungen. x, y zählen ab dem Kartenrand */
uint16_t eb_kartenbild_felder(const eb_spiel *s, int16_t x, int16_t y);

/* Ist dort in der nahen Stufe nichts als Gelände und liegt es fertig gezeichnet
   bereit? Dann seine Kachel, sonst EB_KEINE_KACHEL. Das ist der häufigste Fall
   beim Verschieben */
uint8_t eb_kartenbild_boden(const eb_spiel *s, int16_t x, int16_t y);

/* Zeichnet eine Zelle, die im gesammelten Ausschnitt liegt */
void eb_kartenbild_zelle(const eb_spiel *s, int16_t x, int16_t y,
                         uint16_t ziel[EB_ZELLE][EB_EBENEN]);

#endif
