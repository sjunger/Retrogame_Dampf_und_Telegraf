#include "eb_ablage_sdl.h"

#include <SDL3/SDL.h>

/* Geschrieben wird in eine Zwischendatei. Erst wenn sie vollständig ist,
   ersetzt sie den alten Spielstand. */
typedef struct {
    char ordner[1024];
    char name[1100];
    char zwischen[1100];
    SDL_IOStream *datei;
    bool schreibt;
} ablage;

static ablage a;

static bool namen_setzen(uint8_t platz)
{
    const bool von_hand = platz < EB_PLAETZE_HAND;
    const int nummer = von_hand ? platz + 1 : platz - EB_PLAETZE_HAND + 1;

    SDL_snprintf(a.zwischen, sizeof(a.zwischen), "%szwischen.tmp", a.ordner);
    return SDL_snprintf(a.name, sizeof(a.name), "%s%s%d.sav", a.ordner,
                        von_hand ? "stand" : "auto", nummer) < (int)sizeof(a.name);
}

static uint8_t oeffnen(void *wo, uint8_t platz, uint8_t zum_schreiben)
{
    (void)wo;
    if (!namen_setzen(platz)) {
        return 0;
    }
    a.schreibt = zum_schreiben != 0;
    a.datei = SDL_IOFromFile(a.schreibt ? a.zwischen : a.name, a.schreibt ? "wb" : "rb");
    return (uint8_t)(a.datei != NULL);
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    return (uint16_t)SDL_ReadIO(a.datei, daten, laenge);
}

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    return (uint8_t)(SDL_WriteIO(a.datei, daten, laenge) == laenge);
}

static uint8_t schliessen(void *wo, uint8_t gut)
{
    bool erfolg = gut != 0;

    (void)wo;
    if (a.schreibt) {
        erfolg = SDL_FlushIO(a.datei) && erfolg;
    }
    erfolg = SDL_CloseIO(a.datei) && erfolg;
    a.datei = NULL;
    if (a.schreibt) {
        erfolg = erfolg && SDL_RenamePath(a.zwischen, a.name);
        if (!erfolg) {
            SDL_RemovePath(a.zwischen);
        }
    }
    return (uint8_t)erfolg;
}

const eb_ablage *eb_ablage_sdl(const char *ordner)
{
    static const eb_ablage funktionen = {oeffnen, lesen, schreiben, schliessen, NULL, 0, 0};

    if (ordner == NULL || SDL_strlcpy(a.ordner, ordner, sizeof(a.ordner)) >= sizeof(a.ordner)) {
        return NULL;
    }
    return &funktionen;
}

void eb_ablage_sdl_leeren(void)
{
    uint8_t i;

    for (i = 0; i < EB_PLAETZE; i++) {
        if (namen_setzen(i)) {
            SDL_RemovePath(a.name);
        }
    }
}
