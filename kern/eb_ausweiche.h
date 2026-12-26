/* Ausweichstellen: ein zweites Gleis neben der Strecke, an jedem Ende eine
   Weiche und darauf ein Signal. Das Signal ist ein Halteplatz: Dort warten
   Züge, beliebig viele. Zwischen den Signalen hat jedes der beiden Gleise Platz
   für einen Zug, so kommen zwei aneinander vorbei.

   Welche Gleise nebeneinander liegen, steht nirgends, es ergibt sich aus der
   Karte. In Spielständen vor Regelstand 19 stehen Signale auch auf einfachem
   Gleis. Sie gelten weiter, nur neue gibt es so nicht mehr. */
#ifndef EB_AUSWEICHE_H
#define EB_AUSWEICHE_H

#include <stdint.h>

#include "eb_welt.h"

/* So viele Gleisstücke haben beide Gleise mindestens. Das längere ist höchstens
   doppelt so lang wie das kürzere. */
#define EB_NEBENGLEIS_MIN 4

/* So lang bauen Computergegner und Werkzeuge: Platz für einen Zug mit acht Wagen */
#define EB_NEBENGLEIS_GEGNER 6

/* Ein Feld hat höchstens vier Paare von Gleisen, dazu das Signal selbst */
#define EB_MAX_SIGNALE 5

/* Liegt neben dem Gleis, das von diesem Feld in die Richtung führt, ein
   zweites? Dann dessen Richtung und in ende das Feld, an dem beide wieder
   zusammenkommen. Sonst EB_KEINE_RICHTUNG. */
uint8_t eb_ausweiche_nebengleis(const eb_karte *karte, uint16_t feld, uint8_t richtung,
                                uint16_t *ende);

/* Welche Signale kommen dazu, wenn man auf dieses Feld eines baut? Das eigene
   und die am anderen Ende. Ergebnis EB_OK oder der Grund der Ablehnung */
uint8_t eb_ausweiche_planen(const eb_welt *welt, uint16_t feld, uint8_t firma,
                            uint16_t felder[EB_MAX_SIGNALE], uint8_t *anzahl);

/* Hängt am Gleis, das von hier in die Richtung führt, eine Ausweichstelle mit
   Signal? Dann muss vor dem Abriss erst das Signal weg. */
uint8_t eb_ausweiche_braucht(const eb_karte *karte, uint16_t feld, uint8_t richtung);

/* Baut neben ein gerades Stück der eigenen Strecke ab feld ein zweites Gleis mit
   Signalen, mit gewöhnlichen Befehlen. Ergebnis 0 = Hier geht es nicht, dann
   ist nichts geändert. */
uint8_t eb_ausweiche_bauen(eb_welt *welt, uint8_t firma, uint16_t feld, uint8_t richtung);

/* Was eb_ausweiche_bauen in der Ebene ungefähr kostet */
int32_t eb_ausweiche_kosten(const eb_spieldaten *daten);

#endif
