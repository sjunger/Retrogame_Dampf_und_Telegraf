/* Kurze Hinweise links oben über der Karte: Ein Zug kommt nicht weiter, eine
   neue Lok ist im Angebot, die Kasse ist im Minus, ein Gegner baut oder ist pleite. Sie halten das Spiel nicht
   an und verschwinden von selbst. */
#ifndef EB_HINWEIS_H
#define EB_HINWEIS_H

#include <stdint.h>

#include "eb_spiel.h"

void eb_hinweis_start(eb_spiel *s);

/* Nach jedem Tick: Gibt es etwas zu melden? */
void eb_hinweis_tick(eb_spiel *s);

/* So viel echte Zeit ist vergangen */
void eb_hinweis_zeit(eb_spiel *s, uint16_t ms);

/* 1 = die Maus ist auf einem sichtbaren Hinweis */
uint8_t eb_hinweis_getroffen(const eb_spiel *s);

/* Bei einem Zug öffnet sich sein Fenster, der Hinweis ist erledigt */
void eb_hinweis_klick(eb_spiel *s);

void eb_hinweis_zeichnen(const eb_spiel *s);

#endif
