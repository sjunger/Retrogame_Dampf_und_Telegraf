#include "sprachwahl.h"

#include "ablage.h"
#include "eb_altgrafik.h"
#include "eb_kacheln.h"
#include "eb_schrift.h"
#include "eb_text.h"
#include "eb_zeichnen.h"
#include "geraet.h"
#include "leinwand.h"

/* Alles steht im Himmel des Titelbilds, darunter fährt der Zug */
#define SCHILD_Y 8
#define KNOPF_X 34
#define KNOPF_Y 50
#define KNOPF_BREITE 120
#define KNOPF_HOEHE 18
#define KNOPF_ABSTAND 132
#define FEHLT_Y 72
#if EB_EBENEN == 8 /* gepackt, sonst wäre es zu groß für den Puffer */
#define TITELBILD_GROESSE EB_AG_TITEL_BYTE
#else
#define TITELBILD_GROESSE ((uint16_t)(EB_BILD_HOEHE * (EB_BILD_BREITE / 8) * EB_EBENEN))
#endif

static eb_ansicht a;
static uint8_t nr, neu;
static const char *fehlt;
static uint8_t titel; /* 1 = das Titelbild steht im Deckbild */

/* Ohne die Datei bleibt der Hintergrund einfarbig */
static void titelbild_laden(void)
{
    const uint8_t *daten;

    (void)eb_geraet_dateien(1);
    daten = eb_geraet_ganz(eb_leinwand_titelbild(), TITELBILD_GROESSE);
    titel = (uint8_t)(daten != 0);
    if (titel) {
        eb_leinwand_bild(eb_leinwand_deckbild(), daten);
    }
    (void)eb_geraet_dateien(0);
}

void eb_sprachwahl_start(void)
{
    eb_ansicht_start(&a, EB_BILD_BREITE, EB_BILD_HOEHE);
    fehlt = 0;
    neu = 1;
    eb_leinwand_rand_leeren(eb_leinwand_schirm(0));
    eb_leinwand_rand_leeren(eb_leinwand_schirm(1));
    titelbild_laden();
}

void eb_sprachwahl_fehlt(uint8_t englisch)
{
    fehlt = eb_textdatei(englisch);
    titelbild_laden(); /* die Suche nach den Texten brauchte denselben Speicher */
    neu = 1;
}

int16_t eb_sprachwahl_x(uint8_t englisch)
{
    return (int16_t)(KNOPF_X + KNOPF_BREITE / 2 + (englisch ? KNOPF_ABSTAND : 0));
}

int16_t eb_sprachwahl_y(void)
{
    return KNOPF_Y + KNOPF_HOEHE / 2;
}

/* EB_WAHL_OFFEN = kein Knopf unter der Maus */
static uint8_t knopf(void)
{
    uint8_t i;

    for (i = 0; i < 2; i++) {
        const int16_t dx = (int16_t)(a.maus_x - KNOPF_X - i * KNOPF_ABSTAND);

        if (a.maus_y >= KNOPF_Y && a.maus_y < KNOPF_Y + KNOPF_HOEHE && dx >= 0
            && dx < KNOPF_BREITE) {
            return i;
        }
    }
    return EB_WAHL_OFFEN;
}

static void mittig(int16_t mitte, int16_t y, const uint8_t *t, uint8_t farbe)
{
    eb_zeichne_text((int16_t)(mitte - eb_text_breite(t) / 2), y, t, farbe);
}

static void zeichnen(void)
{
    const uint8_t unter_maus = knopf();
    uint8_t *schirm = eb_leinwand_schirm(nr);
    uint8_t i;

    if (titel) {
        const eb_rechteck ganz = {0, 0, EB_BILD_BREITE, EB_BILD_HOEHE};

        eb_leinwand_decke(schirm, ganz);
    }
    eb_leinwand_ziel(schirm);
    if (!titel) {
        eb_zeichne_flaeche(0, 0, EB_BILD_BREITE, EB_BILD_HOEHE, EB_FARBE_LEISTE);
    }
    (void)eb_zeichne_schmuck(EB_SCHMUCK_SCHILD, 40, SCHILD_Y, 240, 34, EB_FARBE_TEXT);
    for (i = 0; i < 2; i++) {
        const int16_t x = (int16_t)(KNOPF_X + i * KNOPF_ABSTAND);

        mittig(EB_BILD_BREITE / 2, (int16_t)(SCHILD_Y + 6 + 13 * i), eb_sprachwahl[i][1],
               EB_FARBE_TEXT);
        (void)eb_zeichne_schmuck(EB_SCHMUCK_KNOPF, x, KNOPF_Y, KNOPF_BREITE, KNOPF_HOEHE,
                                 i == unter_maus ? 2 : 1);
        mittig((int16_t)(x + KNOPF_BREITE / 2), KNOPF_Y + (KNOPF_HOEHE - EB_SCHRIFT_HOEHE) / 2,
               eb_sprachwahl[i][0], EB_FARBE_TEXT);
    }
    if (fehlt != 0) {
        /* Dateinamen bestehen aus Zeichen, die in der Schrift an derselben Stelle
           stehen wie im ASCII */
        eb_zeichne_flaeche(100, FEHLT_Y, 120, 16, EB_FARBE_WEISS);
        mittig(EB_BILD_BREITE / 2, FEHLT_Y + 4, (const uint8_t *)fehlt, EB_FARBE_DACH);
    }
    (void)eb_leinwand_zeiger(schirm, &a);
}

uint8_t eb_sprachwahl_schritt(void)
{
    uint8_t wahl = EB_WAHL_OFFEN;
    eb_handgriff e;

    while (wahl == EB_WAHL_OFFEN && eb_geraet_ereignis(&e)) {
        neu = 1;
        if (e.art == EB_EREIGNIS_MAUS) {
            eb_ansicht_maus(&a, (int16_t)(a.maus_x + e.dx), (int16_t)(a.maus_y + e.dy));
        } else if (e.art == EB_EREIGNIS_LINKS && e.wert) {
            wahl = knopf();
        } else if (e.art == EB_EREIGNIS_TASTE) {
            switch (e.wert) {
            case EB_TASTE_TEMPO_1:                             /* 1 */
            case EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF:     /* D */
                wahl = EB_WAHL_DEUTSCH;
                break;
            case EB_TASTE_TEMPO_1 + 1:   /* 2 */
            case EB_TASTE_AUFGABEN:      /* E */
                wahl = EB_WAHL_ENGLISCH;
                break;
            case EB_TASTE_ABBRECHEN:
                wahl = EB_WAHL_ENDE;
                break;
            default:
                break;
            }
        }
    }
    if (wahl != EB_WAHL_OFFEN) {
        /* Das Spiel beginnt damit, dass der zweite Bildschirm zu sehen ist */
        neu = nr != 1;
        nr = 0;
    }
    if (neu) {
        neu = 0;
        nr ^= 1;
        zeichnen();
    }
    eb_leinwand_zeigen(nr);
    eb_leinwand_bereit();
    return wahl;
}
