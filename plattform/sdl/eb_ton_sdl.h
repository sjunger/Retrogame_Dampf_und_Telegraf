/* Tonausgabe am Desktop */
#ifndef EB_TON_SDL_H
#define EB_TON_SDL_H

#include <stdbool.h>

#include "eb_spiel.h"

/* Ergebnis false = hier gibt es keinen Ton, das Spiel läuft trotzdem */
bool eb_ton_sdl_start(void);
void eb_ton_sdl_ende(void);

/* Gibt vorgemerkte Geräusche, Lautstärke und Fahrgeräusch weiter. aktiv =
   false: Das Programm ist im Hintergrund, dann fahren die Züge leise */
void eb_ton_sdl_weiter(eb_spiel *s, bool aktiv);

/* Die eingestellte Lautstärke bleibt bis zum nächsten Start erhalten */
void eb_ton_sdl_laden(eb_spiel *s, const char *ordner);

/* So viele Werte hat das Gerät schon abgeholt. Nur für den Selbsttest */
uint32_t eb_ton_sdl_geholt(void);

#endif
