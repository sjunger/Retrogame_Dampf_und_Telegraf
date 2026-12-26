/* Spielstände als Dateien am Desktop */
#ifndef EB_ABLAGE_SDL_H
#define EB_ABLAGE_SDL_H

#include "eb_ablage.h"

/* Ordner mit Trennzeichen am Ende. Die Ablage gibt es nur einmal. */
const eb_ablage *eb_ablage_sdl(const char *ordner);

/* Löscht alle Plätze in diesem Ordner. Nur für den Selbsttest. */
void eb_ablage_sdl_leeren(void);

#endif
