/* Desktop-Programm für macOS, Windows und Linux: Fenster, Eingabe, Ausgabe.
   Beginnt mit dem Startmenü, mit --vorfuehrung auf einem vorbereiteten Netz.

   Aufruf für Prüfungen:
     eb_spiel --vorfuehrung         vorbereitetes Netz mit Zügen
     eb_spiel --selbsttest          spielt Eingaben ein, prüft sie und endet
     eb_spiel --bild Datei.bmp [de|en] [Feld-x Feld-y] [16|8|4] [Tage]
                                    schreibt das Bild in eine Datei und endet */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "eb_ablage_sdl.h"
#include "eb_bild.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_menue.h"
#include "eb_projekt.h"
#include "eb_spiel.h"
#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "eb_symbol.h"
#include "eb_ton_sdl.h"
#include "vorfuehrung.h"

#define STARTWERT 1838
#define GEGNER 1 /* so viele schlägt das Startmenü vor */
#define LAUTSTAERKE 3 /* beim ersten Start */
#define TASTEN_TEMPO 600 /* Punkte pro Sekunde mit den Pfeiltasten */

typedef struct {
    SDL_Window *fenster;
    SDL_Renderer *zeichner;
    SDL_Texture *textur;
    eb_spiel spiel;
    bool maus_im_bild;
    bool links_als_rechts; /* linke Taste mit Umschalttaste gedrückt */
    bool neu_zeichnen;
    bool laeuft;
    float rad; /* angefangene Bewegung am Mausrad */
} programm;

static eb_welt speicher;
static eb_auslastung auslastung;

static bool sprache_setzen(programm *p, bool englisch)
{
    p->neu_zeichnen = true;
    return eb_spiel_sprache(&p->spiel, englisch) && SDL_SetWindowTitle(p->fenster, englisch ? EB_TITEL_EN : EB_TITEL_DE);
}

/* Deutsch, wenn das System Deutsch vor Englisch nennt, sonst Englisch */
static bool system_ist_englisch(void)
{
    int anzahl = 0;
    int i;
    bool englisch = true;
    SDL_Locale **sprachen = SDL_GetPreferredLocales(&anzahl);

    for (i = 0; sprachen != NULL && i < anzahl; i++) {
        const bool de = SDL_strcmp(sprachen[i]->language, "de") == 0;

        if (de || SDL_strcmp(sprachen[i]->language, "en") == 0) {
            englisch = !de;
            break;
        }
    }
    SDL_free(sprachen);
    return englisch;
}

/* Unter Linux bekommt ein Fenster sein Symbol vom Programm. Windows nimmt das aus der
   EXE-Datei, macOS das aus der App. Ohne Symbol läuft das Spiel genauso */
static void symbol_setzen(SDL_Window *fenster)
{
#ifdef SDL_PLATFORM_LINUX
    enum { SEITE = 128 };
    static uint8_t punkte[SEITE * SEITE * 4];
    SDL_Surface *symbol = SDL_CreateSurfaceFrom(SEITE, SEITE, SDL_PIXELFORMAT_RGBA32, punkte, SEITE * 4);

    if (symbol != NULL) {
        eb_symbol_zeichnen(punkte, SEITE, 0);
        SDL_SetWindowIcon(fenster, symbol);
        SDL_DestroySurface(symbol);
    }
#else
    (void)fenster;
#endif
}

static bool starten(programm *p)
{
#ifndef SDL_PLATFORM_MACOS
    /* Über die Kennung findet Linux den Eintrag im Menü. Am Mac gilt die Info.plist */
    SDL_SetAppMetadata(EB_NAME_DE, EB_VERSION, EB_KENNUNG);
#endif
    if (!SDL_Init(SDL_INIT_VIDEO)
        || !SDL_CreateWindowAndRenderer(EB_TITEL_DE, EB_BILD_BREITE * 2, EB_BILD_HOEHE * 2,
                                        SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                        &p->fenster, &p->zeichner)
        || !SDL_SetWindowMinimumSize(p->fenster, EB_BILD_BREITE, EB_BILD_HOEHE)
        || !SDL_SetRenderLogicalPresentation(p->zeichner, EB_BILD_BREITE, EB_BILD_HOEHE,
                                             SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) {
        return false;
    }
    p->textur = SDL_CreateTexture(p->zeichner, SDL_PIXELFORMAT_XRGB8888,
                                  SDL_TEXTUREACCESS_STREAMING, EB_BILD_BREITE, EB_BILD_HOEHE);
    if (p->textur == NULL || !SDL_SetTextureScaleMode(p->textur, SDL_SCALEMODE_NEAREST)) {
        return false;
    }
    /* Bild im Takt des Monitors. Nicht jeder Treiber kann das, dann eben ohne. */
    SDL_SetRenderVSync(p->zeichner, 1);
    eb_bild_start();
    symbol_setzen(p->fenster);
    p->laeuft = true;
    return eb_spiel_start(&p->spiel, &speicher, 0, EB_BILD_BREITE, EB_BILD_HOEHE);
}

static void beenden(programm *p)
{
    eb_ton_sdl_ende();
    SDL_DestroyTexture(p->textur);
    SDL_DestroyRenderer(p->zeichner);
    SDL_DestroyWindow(p->fenster);
    SDL_Quit();
}

static uint32_t farbwert(uint8_t farbe)
{
    const uint8_t *f = eb_bild_farbe(farbe);

    return ((uint32_t)f[0] << 16) | ((uint32_t)f[1] << 8) | (uint32_t)f[2];
}

static bool ausgeben(programm *p)
{
    void *ziel;
    int zeilenlaenge, x, y;

    eb_bild_zeichnen(&p->spiel, p->maus_im_bild);
    if (!SDL_LockTexture(p->textur, NULL, &ziel, &zeilenlaenge)) {
        return false;
    }
    for (y = 0; y < EB_BILD_HOEHE; y++) {
        uint32_t *zeile = (uint32_t *)(void *)((uint8_t *)ziel + y * zeilenlaenge);

        for (x = 0; x < EB_BILD_BREITE; x++) {
            zeile[x] = farbwert(eb_bild[y][x]);
        }
    }
    SDL_UnlockTexture(p->textur);
    p->neu_zeichnen = false;
    return SDL_SetRenderDrawColor(p->zeichner, 0, 0, 0, 255) && SDL_RenderClear(p->zeichner)
        && SDL_RenderTexture(p->zeichner, p->textur, NULL, NULL)
        && SDL_RenderPresent(p->zeichner);
}

static void maus_setzen(programm *p, float x, float y)
{
    const bool im_bild = x >= 0 && y >= 0 && x < EB_BILD_BREITE && y < EB_BILD_HOEHE;

    /* Im schwarzen Rand den Mauszeiger des Systems zeigen */
    if (im_bild != p->maus_im_bild) {
        if (im_bild) {
            SDL_HideCursor();
        } else {
            SDL_ShowCursor();
        }
        p->maus_im_bild = im_bild;
    }
    eb_spiel_maus(&p->spiel, (int16_t)SDL_clamp(x, -1, EB_BILD_BREITE),
                    (int16_t)SDL_clamp(y, -1, EB_BILD_HOEHE));
    p->neu_zeichnen = true;
}

/* Nach jeder Eingabe, die die Sprache geändert haben kann */
static bool titel_anpassen(programm *p)
{
    p->neu_zeichnen = true;
    return SDL_SetWindowTitle(p->fenster, p->spiel.englisch ? EB_TITEL_EN : EB_TITEL_DE);
}

static bool taste_verarbeiten(programm *p, const SDL_KeyboardEvent *taste)
{
    uint8_t befehl = 0;

    switch (taste->key) {
    case SDLK_ESCAPE:
        befehl = EB_TASTE_ABBRECHEN;
        break;
    case SDLK_G:
        befehl = EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS;
        break;
    case SDLK_B:
        befehl = EB_TASTE_WERKZEUG + EB_WERKZEUG_BAHNHOF;
        break;
    case SDLK_A:
        befehl = EB_TASTE_WERKZEUG + EB_WERKZEUG_AUSWEICHE;
        break;
    case SDLK_X:
        befehl = EB_TASTE_WERKZEUG + EB_WERKZEUG_ABRISS;
        break;
    case SDLK_D:
        befehl = EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF;
        break;
    case SDLK_S:
        befehl = EB_TASTE_SPEICHERN;
        break;
    case SDLK_J:
        befehl = EB_TASTE_ZEITUNG;
        break;
    case SDLK_K:
        befehl = EB_TASTE_OVERLAY;
        break;
    case SDLK_W:
        befehl = EB_TASTE_WARE;
        break;
    case SDLK_F:
        befehl = EB_TASTE_BANK;
        break;
    case SDLK_R:
        befehl = EB_TASTE_RANG;
        break;
    case SDLK_E:
        befehl = EB_TASTE_AUFGABEN;
        break;
    case SDLK_M:
        befehl = EB_TASTE_TON;
        break;
    case SDLK_O:
        befehl = EB_TASTE_BOERSE;
        break;
    case SDLK_T:
        befehl = EB_TASTE_ZUEGE;
        break;
    case SDLK_Z:
        befehl = EB_TASTE_RUECKGAENGIG;
        break;
    case SDLK_SPACE:
        befehl = EB_TASTE_PAUSE;
        break;
    case SDLK_1:
    case SDLK_KP_1:
        befehl = EB_TASTE_TEMPO_1;
        break;
    case SDLK_2:
    case SDLK_KP_2:
        befehl = EB_TASTE_TEMPO_1 + 1;
        break;
    case SDLK_3:
    case SDLK_KP_3:
        befehl = EB_TASTE_TEMPO_1 + 2;
        break;
    case SDLK_PLUS:
    case SDLK_EQUALS: /* US-Tastatur: + ohne Umschalttaste */
    case SDLK_KP_PLUS:
        befehl = EB_TASTE_NAEHER;
        break;
    case SDLK_MINUS:
    case SDLK_KP_MINUS:
        befehl = EB_TASTE_WEITER;
        break;
    case SDLK_L:
        befehl = EB_TASTE_SPRACHE;
        break;
    default:
        break;
    }
    if (befehl == 0 || taste->repeat) {
        return true;
    }
    eb_spiel_taste(&p->spiel, befehl);
    return titel_anpassen(p);
}

/* Trackpads melden viele kleine Bewegungen: erst ab einer ganzen Raste zoomen */
static void mausrad(programm *p, float bewegung)
{
    if ((bewegung > 0) != (p->rad > 0)) {
        p->rad = 0;
    }
    p->rad += bewegung;
    if (p->rad >= 1 || p->rad <= -1) {
        eb_spiel_zoom(&p->spiel, p->rad > 0);
        p->rad = 0;
        p->neu_zeichnen = true;
    }
}

static bool ereignis_verarbeiten(programm *p, SDL_Event *e)
{
    /* Mausposition vom Fenster auf die 640 x 360 Punkte umrechnen */
    if (!SDL_ConvertEventToRenderCoordinates(p->zeichner, e)) {
        return false;
    }
    switch (e->type) {
    case SDL_EVENT_QUIT:
        p->laeuft = !eb_menue_beenden(&p->spiel);
        p->neu_zeichnen = true;
        break;
    case SDL_EVENT_KEY_DOWN:
        return taste_verarbeiten(p, &e->key);
    case SDL_EVENT_MOUSE_WHEEL:
        mausrad(p, e->wheel.y);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        maus_setzen(p, e->motion.x, e->motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        /* Am Mac fehlt oft die rechte Taste: Links mit Umschalt- oder Ctrl-Taste gilt
           als rechts. Beim Loslassen zählt, wie es angefangen hat */
        if (e->button.button == SDL_BUTTON_LEFT) {
            if (e->button.down) {
                p->links_als_rechts = (SDL_GetModState() & (SDL_KMOD_SHIFT | SDL_KMOD_CTRL)) != 0;
            }
            if (p->links_als_rechts) {
                e->button.button = SDL_BUTTON_RIGHT;
            }
        }
        if (e->button.button == SDL_BUTTON_LEFT) {
            maus_setzen(p, e->button.x, e->button.y);
            if (p->maus_im_bild || !e->button.down) {
                eb_spiel_klick(&p->spiel, e->button.down);
            }
            /* Weiter ziehen, auch wenn die Maus das Fenster verlässt */
            SDL_CaptureMouse(p->spiel.ansicht.zieht != 0 || p->spiel.baut != 0);
            p->laeuft = p->laeuft && !p->spiel.beenden;
            return titel_anpassen(p);
        }
        if (e->button.button == SDL_BUTTON_RIGHT) {
            maus_setzen(p, e->button.x, e->button.y);
            if (p->maus_im_bild || !e->button.down) {
                eb_spiel_rechtsklick(&p->spiel, e->button.down);
            }
            SDL_CaptureMouse(p->spiel.ansicht.zieht != 0);
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        eb_ansicht_ziehen(&p->spiel.ansicht, 0);
        if (p->spiel.baut) {
            eb_spiel_abbrechen(&p->spiel); /* nicht aus Versehen bauen */
        }
        SDL_CaptureMouse(false);
        p->neu_zeichnen = true;
        break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        if (!p->spiel.ansicht.zieht && !p->spiel.baut) {
            p->maus_im_bild = false;
            SDL_ShowCursor();
            p->neu_zeichnen = true;
        }
        break;
    case SDL_EVENT_WINDOW_EXPOSED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        p->neu_zeichnen = true;
        break;
    default:
        break;
    }
    return true;
}

/* Verschiebt die Karte, solange Pfeiltasten gedrückt sind. */
static bool pfeiltasten(programm *p, uint64_t vergangen_ms)
{
    const bool *tasten = SDL_GetKeyboardState(NULL);
    const int x = tasten[SDL_SCANCODE_RIGHT] - tasten[SDL_SCANCODE_LEFT];
    const int y = tasten[SDL_SCANCODE_DOWN] - tasten[SDL_SCANCODE_UP];
    /* Nach einer Pause nicht springen */
    const int weite = TASTEN_TEMPO * (int)SDL_min(vergangen_ms, 50) / 1000;

    if (x == 0 && y == 0) {
        return false;
    }
    eb_ansicht_schieben(&p->spiel.ansicht, (int16_t)(x * weite), (int16_t)(y * weite));
    eb_spiel_maus(&p->spiel, p->spiel.ansicht.maus_x, p->spiel.ansicht.maus_y);
    p->neu_zeichnen = true;
    return true;
}

static bool schleife(programm *p)
{
    uint64_t zuletzt = SDL_GetTicks();
    bool taste_aktiv = false;
    bool lief = false; /* die Zeit zählt erst ab dem Ende der Pause */

    eb_ton_sdl_weiter(&p->spiel, true); /* Titelmelodie */

    while (p->laeuft) {
        SDL_Event e;
        uint64_t jetzt;

        if (p->neu_zeichnen && !ausgeben(p)) {
            return false;
        }
        /* In der Pause ohne Eingabe schlafen, sonst flüssig weiterlaufen */
        if (taste_aktiv || eb_spiel_laeuft(&p->spiel) ? SDL_WaitEventTimeout(&e, 5)
                                                      : SDL_WaitEvent(&e)) {
            do {
                if (!ereignis_verarbeiten(p, &e)) {
                    return false;
                }
            } while (SDL_PollEvent(&e));
        }
        jetzt = SDL_GetTicks();
        taste_aktiv = pfeiltasten(p, taste_aktiv ? jetzt - zuletzt : 10);
        if (lief) {
            eb_spiel_zeit(&p->spiel, (uint32_t)SDL_min(jetzt - zuletzt, 1000));
            p->neu_zeichnen = true;
        }
        eb_ton_sdl_weiter(&p->spiel, (SDL_GetWindowFlags(p->fenster) & SDL_WINDOW_INPUT_FOCUS) != 0);
        lief = eb_spiel_laeuft(&p->spiel);
        zuletzt = jetzt;
    }
    return true;
}

/* Der übliche Ordner des Systems für Dateien von Programmen. Ohne ihn läuft
   das Spiel, kann aber nicht speichern. */
static void ablage_und_ton_einrichten(programm *p)
{
    char *ordner = SDL_GetPrefPath(NULL, EB_NAME_DE);

    p->spiel.ablage = eb_ablage_sdl(ordner);
    p->spiel.lautstaerke = LAUTSTAERKE;
    p->spiel.mit_ton = eb_ton_sdl_start();
    if (p->spiel.mit_ton) {
        eb_ton_sdl_laden(&p->spiel, ordner);
    }
    SDL_free(ordner);
}

/* --- Selbsttest: künstliche Eingaben durch dieselbe Verarbeitung schicken --- */

static bool maus_ereignis(programm *p, uint32_t art, float x, float y)
{
    SDL_Event e;
    float fenster_x, fenster_y;

    SDL_zero(e);
    if (!SDL_RenderCoordinatesToWindow(p->zeichner, x, y, &fenster_x, &fenster_y)) {
        return false;
    }
    e.type = art;
    if (art == SDL_EVENT_MOUSE_MOTION) {
        e.motion.windowID = SDL_GetWindowID(p->fenster);
        e.motion.x = fenster_x;
        e.motion.y = fenster_y;
    } else {
        e.button.windowID = SDL_GetWindowID(p->fenster);
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = art == SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.x = fenster_x;
        e.button.y = fenster_y;
    }
    return ereignis_verarbeiten(p, &e) && ausgeben(p);
}

/* Klickt in die Mitte eines Knopfs, x und y ab der Ecke des Fensters */
static bool knopf_klicken(programm *p, float x, float y)
{
    x += eb_fenster_x(&p->spiel);
    y += eb_fenster_y(&p->spiel);
    return maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_DOWN, x, y)
        && maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_UP, x, y);
}

/* Echte Dateien neben dem Programm, nie die Spielstände des Spielers */
static bool speichern_testen(programm *p)
{
    const uint32_t vorher = eb_welt_pruefsumme(&speicher);
    char ordner[1024];
    bool gut;

    SDL_snprintf(ordner, sizeof(ordner), "%sselbsttest_", SDL_GetBasePath());
    p->spiel.ablage = eb_ablage_sdl(ordner);
    eb_ablage_sdl_leeren();
    eb_spiel_taste(&p->spiel, EB_TASTE_SPEICHERN);
    gut = knopf_klicken(p, 100, 46) && p->spiel.meldung_gut;
    if (!gut) {
        SDL_SetError("Selbsttest: Speichern geht nicht");
    }
    if (gut) {
        eb_spiel_taste(&p->spiel, EB_TASTE_ABBRECHEN);
        gut = knopf_klicken(p, 150, 66) && eb_welt_pruefsumme(&speicher) != vorher;
        eb_spiel_taste(&p->spiel, EB_TASTE_ABBRECHEN); /* die Aufgaben */
        eb_menue_start(&p->spiel);
        gut = gut && knopf_klicken(p, 150, 46) && eb_welt_pruefsumme(&speicher) == vorher
           && p->spiel.fenster == EB_FENSTER_KEINES;
        if (!gut) {
            SDL_SetError("Selbsttest: Weiterspielen laedt den Spielstand nicht");
        }
    }
    if (gut) {
        SDL_Event ende;

        /* Schließen mit einer Änderung: muss automatisch speichern */
        SDL_zero(ende);
        ende.type = SDL_EVENT_QUIT;
        eb_spiel_tempo(&p->spiel, 1);
        eb_spiel_zeit(&p->spiel, 200);
        eb_spiel_tempo(&p->spiel, 0);
        gut = ereignis_verarbeiten(p, &ende) && !p->laeuft
           && p->spiel.plaetze[p->spiel.auto_platz].zustand == EB_PLATZ_GUT;
        if (!gut) {
            SDL_SetError("Selbsttest: Beenden speichert nicht");
        }
    }
    eb_ablage_sdl_leeren();
    return gut;
}

/* Mit einem Gerät, das nichts hören lässt */
static bool ton_testen(programm *p)
{
    char ordner[1024], datei[1100];
    uint64_t ende;
    bool gut;

    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    SDL_snprintf(ordner, sizeof(ordner), "%sselbsttest_", SDL_GetBasePath());
    SDL_snprintf(datei, sizeof(datei), "%slautstaerke.txt", ordner);
    SDL_RemovePath(datei);
    p->spiel.lautstaerke = LAUTSTAERKE;
    if (!eb_ton_sdl_start()) {
        return false;
    }
    eb_ton_sdl_laden(&p->spiel, ordner);
    eb_spiel_taste(&p->spiel, EB_TASTE_TON);
    eb_ton_sdl_weiter(&p->spiel, true);
    p->spiel.lautstaerke = 5;
    eb_ton_sdl_laden(&p->spiel, ordner);
    gut = p->spiel.lautstaerke == 0; /* stumm wurde gemerkt */
    ende = SDL_GetTicks() + 3000;
    while (eb_ton_sdl_geholt() == 0 && SDL_GetTicks() < ende) {
        SDL_Delay(5);
    }
    gut = gut && eb_ton_sdl_geholt() > 0;
    eb_ton_sdl_ende();
    SDL_RemovePath(datei);
    return gut || SDL_SetError("Selbsttest: Ton oder Lautstaerke geht nicht");
}

static bool selbsttest(programm *p)
{
    const int16_t x = p->spiel.ansicht.karte_x;
    const int16_t y = p->spiel.ansicht.karte_y;
    SDL_Event taste;
    int32_t kasse;
    uint32_t gleise;
    int16_t karte_x;

    SDL_zero(taste);
    taste.type = SDL_EVENT_KEY_DOWN;
    taste.key.windowID = SDL_GetWindowID(p->fenster);
    taste.key.key = SDLK_L;

    if (!sprache_setzen(p, false) || !maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 300, 200)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_DOWN, 300, 200)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 250, 230)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_UP, 250, 230)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 100, 100)) {
        return false;
    }
    if (p->spiel.ansicht.karte_x != x + 50 || p->spiel.ansicht.karte_y != y - 30) {
        return SDL_SetError("Selbsttest: Karte falsch verschoben (%d, %d)",
                            p->spiel.ansicht.karte_x - x, p->spiel.ansicht.karte_y - y);
    }
    if (!ereignis_verarbeiten(p, &taste) || !p->spiel.englisch) {
        return SDL_SetError("Selbsttest: Taste L wechselt die Sprache nicht");
    }
    if (!maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_DOWN, EB_BILD_BREITE - 10, 5)
        || p->spiel.englisch) {
        return SDL_SetError("Selbsttest: Knopf wechselt die Sprache nicht");
    }
    taste.key.key = SDLK_3;
    if (!ereignis_verarbeiten(p, &taste) || p->spiel.tempo != 3) {
        return SDL_SetError("Selbsttest: Taste 3 ändert das Tempo nicht");
    }
    while (speicher.tick < 400) {
        eb_spiel_zeit(&p->spiel, 100);
    }
    taste.key.key = SDLK_SPACE;
    if (!ereignis_verarbeiten(p, &taste) || p->spiel.tempo != EB_TEMPO_PAUSE || !ausgeben(p)) {
        return SDL_SetError("Selbsttest: Leertaste hält das Spiel nicht an");
    }
    /* Gleis ziehen, Kasse vergleichen, zurücknehmen */
    kasse = speicher.firmen[0].kasse;
    gleise = speicher.firmen[0].gleise;
    taste.key.key = SDLK_G;
    if (!ereignis_verarbeiten(p, &taste) || !maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 100, 60)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_DOWN, 100, 60)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 180, 92)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_UP, 180, 92)
        || speicher.firmen[0].gleise != gleise + 5 || speicher.firmen[0].kasse >= kasse) {
        return SDL_SetError("Selbsttest: Gleis ziehen baut nicht");
    }
    /* Mit Umschalttaste schiebt dieselbe Maustaste die Karte, das Werkzeug bleibt. Beim
       Loslassen darf die Umschalttaste schon oben sein */
    karte_x = p->spiel.ansicht.karte_x;
    SDL_SetModState(SDL_KMOD_LSHIFT);
    if (!maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 300, 200)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_DOWN, 300, 200)
        || !maus_ereignis(p, SDL_EVENT_MOUSE_MOTION, 260, 200)) {
        return false;
    }
    SDL_SetModState(SDL_KMOD_NONE);
    if (!maus_ereignis(p, SDL_EVENT_MOUSE_BUTTON_UP, 260, 200)
        || p->spiel.ansicht.karte_x != karte_x + 40 || p->spiel.werkzeug != EB_WERKZEUG_GLEIS
        || p->spiel.ansicht.zieht || speicher.firmen[0].gleise != gleise + 5) {
        return SDL_SetError("Selbsttest: Umschalttaste und Ziehen verschiebt die Karte nicht");
    }
    taste.key.key = SDLK_Z;
    if (!ereignis_verarbeiten(p, &taste) || speicher.firmen[0].gleise != gleise
        || speicher.firmen[0].kasse != kasse) {
        return SDL_SetError("Selbsttest: Taste Z nimmt den Bau nicht zurueck");
    }
    taste.key.key = SDLK_ESCAPE;
    if (!ereignis_verarbeiten(p, &taste) || p->spiel.werkzeug != EB_WERKZEUG_HAND || !p->laeuft) {
        return SDL_SetError("Selbsttest: Esc legt das Werkzeug nicht weg");
    }
    taste.type = SDL_EVENT_MOUSE_WHEEL;
    taste.wheel.windowID = SDL_GetWindowID(p->fenster);
    taste.wheel.y = -1;
    if (!ereignis_verarbeiten(p, &taste) || p->spiel.ansicht.stufe != EB_STUFE_NAH - 1
        || !ausgeben(p)) {
        return SDL_SetError("Selbsttest: Mausrad ändert den Zoom nicht");
    }
    return ton_testen(p) && speichern_testen(p);
}

static bool bild_schreiben(programm *p, const char *datei)
{
    SDL_Surface *bild = SDL_CreateSurface(EB_BILD_BREITE, EB_BILD_HOEHE, SDL_PIXELFORMAT_XRGB8888);
    bool erfolg = false;
    int x, y;

    if (bild == NULL) {
        return false;
    }
    p->maus_im_bild = true;
    if (ausgeben(p)) {
        for (y = 0; y < EB_BILD_HOEHE; y++) {
            uint32_t *zeile = (uint32_t *)(void *)((uint8_t *)bild->pixels + y * bild->pitch);

            for (x = 0; x < EB_BILD_BREITE; x++) {
                zeile[x] = farbwert(eb_bild[y][x]);
            }
        }
        erfolg = SDL_SaveBMP(bild, datei);
    }
    SDL_DestroySurface(bild);
    return erfolg;
}

int main(int argc, char *argv[])
{
    static programm p; /* alles auf 0 */
    bool erfolg;

    /* Bilder und Selbsttest brauchen das vorbereitete Netz */
    if (argc > 1 ? eb_vorfuehrung(&speicher, (uint32_t)sizeof(speicher), STARTWERT) == NULL
                       || !eb_vorfuehrung_konkurrenz(&speicher)
                 : !eb_spielstand_neue_welt(&speicher, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Die Spielwelt laesst sich nicht anlegen");
        return 1;
    }
    p.spiel.auslastung = &auslastung;
    p.spiel.gegner = GEGNER;
    p.spiel.stufe = EB_STUFE_LEICHT;
    erfolg = starten(&p) && sprache_setzen(&p, system_ist_englisch());
    if (erfolg) {
        if (argc == 2 && SDL_strcmp(argv[1], "--selbsttest") == 0) {
            erfolg = selbsttest(&p);
        } else if (argc >= 3 && SDL_strcmp(argv[1], "--bild") == 0) {
            if (argc >= 4) {
                erfolg = sprache_setzen(&p, SDL_strcmp(argv[3], "en") == 0);
            }
            if (argc >= 6) {
                /* Angegebenes Feld in die Bildmitte holen */
                eb_ansicht_zentrieren(&p.spiel.ansicht, (uint8_t)SDL_atoi(argv[4]),
                                      (uint8_t)SDL_atoi(argv[5]));
            }
            if (argc >= 7) {
                int groesse = SDL_atoi(argv[6]);

                eb_ansicht_maus(&p.spiel.ansicht, EB_BILD_BREITE / 2, EB_BILD_HOEHE / 2);
                for (; groesse < EB_KACHEL && groesse > 0; groesse *= 2) {
                    eb_spiel_zoom(&p.spiel, 0);
                }
            }
            if (argc >= 8) {
                const uint32_t ende = (uint32_t)SDL_atoi(argv[7]) * EB_TICKS_PRO_TAG;

                eb_spiel_tempo(&p.spiel, 1);
                while (speicher.tick < ende) {
                    eb_spiel_zeit(&p.spiel, 100);
                    while (p.spiel.fenster >= EB_FENSTER_ZEITUNG) {
                        eb_spiel_taste(&p.spiel, EB_TASTE_ABBRECHEN);
                    }
                }
            }
            erfolg = erfolg && bild_schreiben(&p, argv[2]);
        } else {
            ablage_und_ton_einrichten(&p);
            if (argc == 1) {
                eb_menue_start(&p.spiel);
            } else {
                p.spiel.auto_aus = 1; /* die Vorführung überschreibt nichts von allein */
            }
            erfolg = schleife(&p);
        }
    }
    if (!erfolg) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL: %s", SDL_GetError());
    }
    beenden(&p);
    return erfolg ? 0 : 1;
}
