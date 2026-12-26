#include "eb_ton_sdl.h"

#include <SDL3/SDL.h>

#include "eb_klang.h"
#include "eb_mischer.h"

static SDL_AudioStream *strom;
static char datei[1100]; /* leer = nicht merken */
static uint8_t gemerkt;
static SDL_AtomicInt geholt;

/* Läuft in einem eigenen Faden von SDL, der Strom ist dabei gesperrt */
static void SDLCALL nachliefern(void *nutzer, SDL_AudioStream *ziel, int fehlt, int gesamt)
{
    int16_t werte[512];

    (void)nutzer;
    (void)gesamt;
    while (fehlt > 0) {
        const int anzahl = SDL_min((fehlt + 1) / 2, (int)SDL_arraysize(werte));

        eb_mischer_holen(werte, (uint32_t)anzahl);
        if (!SDL_PutAudioStreamData(ziel, werte, anzahl * 2)) {
            return;
        }
        SDL_AddAtomicInt(&geholt, anzahl);
        fehlt -= anzahl * 2;
    }
}

bool eb_ton_sdl_start(void)
{
    const SDL_AudioSpec art = {SDL_AUDIO_S16, 1, EB_TON_RATE};

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        return false;
    }
    eb_mischer_start();
    strom = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &art, nachliefern, NULL);
    if (strom != NULL && !SDL_ResumeAudioStreamDevice(strom)) {
        SDL_DestroyAudioStream(strom);
        strom = NULL;
    }
    return strom != NULL;
}

void eb_ton_sdl_ende(void)
{
    SDL_DestroyAudioStream(strom);
    strom = NULL;
}

uint32_t eb_ton_sdl_geholt(void)
{
    return (uint32_t)SDL_GetAtomicInt(&geholt);
}

static void merken(uint8_t lautstaerke)
{
    char text[8];

    gemerkt = lautstaerke;
    if (datei[0] != 0) {
        SDL_snprintf(text, sizeof(text), "%d\n", lautstaerke);
        /* Geht das nicht, gilt beim nächsten Start eben die alte */
        (void)SDL_SaveFile(datei, text, SDL_strlen(text));
    }
}

void eb_ton_sdl_laden(eb_spiel *s, const char *ordner)
{
    char *text;

    if (ordner == NULL
        || SDL_snprintf(datei, sizeof(datei), "%slautstaerke.txt", ordner) >= (int)sizeof(datei)) {
        datei[0] = 0;
        return;
    }
    text = SDL_LoadFile(datei, NULL);
    if (text != NULL && text[0] >= '0' && text[0] <= '0' + EB_LAUTSTAERKEN) {
        s->lautstaerke = (uint8_t)(text[0] - '0');
    }
    SDL_free(text);
    gemerkt = s->lautstaerke;
}

void eb_ton_sdl_weiter(eb_spiel *s, bool aktiv)
{
    const uint16_t klaenge = eb_klang_abholen(s);

    if (s->lautstaerke != gemerkt) {
        merken(s->lautstaerke);
    }
    if (strom == NULL || !SDL_LockAudioStream(strom)) {
        return;
    }
    eb_mischer_lautstaerke(s->lautstaerke);
    eb_mischer_fahrt(aktiv ? eb_klang_fahrt(s) : 0, s->tempo);
    if (!s->kein_spiel) {
        eb_mischer_melodie_aus();
    }
    eb_mischer_spielen(klaenge);
    SDL_UnlockAudioStream(strom);
}
