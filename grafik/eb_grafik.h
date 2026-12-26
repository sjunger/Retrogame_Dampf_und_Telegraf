/* Grafik der Karte mit 256 Farben, für den Desktop und später den Amiga AGA.
   Stil "Modellbahn", siehe docs/stilprobe.md. Alles wird aus Mustern und
   einfachen Formeln gezeichnet, ohne Kommazahlen und ohne Hardware. */
#ifndef EB_GRAFIK_H
#define EB_GRAFIK_H

#include <stdint.h>

#include "eb_kacheln.h"

/* Die Palette: zuerst die 16 gemeinsamen Farben, dann die der Gegner, dann die
   Landschaft und zuletzt die Landschaft in blass, für die Overlays */
#define EB_G_FIRMEN 3
enum {
    G_WIESE = EB_FARBEN + EB_G_FIRMEN, G_WIESE2, G_WIESE3, G_BODEN,
    G_LAUB, G_LAUB1, G_LAUB2, G_LAUB3, G_TANNE, G_TANNE1, G_TANNE2, G_TANNE3,
    G_HANG, G_HANG1, G_HANG2, G_HANG3, G_HANG4, G_FELS, G_FELS1, G_FELS2, G_FELS3, G_FELS4,
    G_UFER, G_TIEF, G_WASSER, G_WASSER2, G_WASSER3,
    G_LANDSCHAFT_ENDE, /* bis hier darf verkleinertes Gelände Farben benutzen */
    G_SCHATTEN = G_LANDSCHAFT_ENDE, G_SCHWARZ, G_DUNKEL, G_WEISS, G_ROT, G_ROT2, G_ROT3,
    G_PUTZ, G_PUTZ2, G_ZIEGEL, G_ZIEGEL2, G_SCHIEFER, G_SCHIEFER2, G_SCHOTTER, G_SCHOTTER2,
    G_SCHWELLE, G_STAHL, G_MESSING, G_HOLZ, G_HOLZ2, G_GLUT, G_KORN, G_KORN2, G_KOHLE, G_ERZ,
    G_RAUCH, G_RAUCH2,
    G_HIMMEL, G_HIMMEL2, G_HIMMEL3, G_HIMMEL4, G_ABEND, G_FERN, G_FERN2,
    G_GRUEN, G_GRUEN2, G_GRUEN3, G_SEPIA, G_SEPIA2, G_SEPIA3, G_SEPIA4, G_SEPIA5,
    G_ENDE
};
#define EB_G_BLASS (G_ENDE - G_WIESE) /* Abstand zur blassen Fassung */
#define EB_G_FARBEN (G_ENDE + EB_G_BLASS)

/* Einmal vor allem anderen aufrufen */
void eb_grafik_start(void);

/* Rot, Grün, Blau, je 0 bis 255 */
const uint8_t *eb_grafik_farbe(uint8_t farbe);

/* Dieselbe Farbe unter einem Overlay */
uint8_t eb_grafik_blass(uint8_t farbe);

/* Die ähnlichste Farbe aus von bis (ohne) bis */
uint8_t eb_grafik_naechste(int r, int g, int b, uint8_t von, uint8_t bis);

/* Fester Zufall, 0 bis 255: für dieselben Zahlen immer derselbe */
uint8_t eb_grafik_wurf(int a, int b, int c);

int eb_grafik_wurzel(int32_t zahl);

/* Wohin gezeichnet wird. Zeilen vor oben und ab unten bleiben unberührt. */
typedef struct {
    uint8_t *punkte;
    int breite; /* zugleich der Abstand der Zeilen */
    int oben;
    int unten;
} eb_flaeche;

static inline void eb_g_punkt(const eb_flaeche *f, int x, int y, uint8_t farbe)
{
    if (x >= 0 && x < f->breite && y >= f->oben && y < f->unten) {
        f->punkte[y * f->breite + x] = farbe;
    }
}

/* --- Linien durch ein Feld: Flüsse und Gleise --- */

/* Eine Vorlage deckt das Feld und 8 Punkte ringsum ab. abstand: von der
   Mittellinie in 1/16 Punkt, 255 = weit weg. */
#define EB_LINIE_RAND 8
#define EB_LINIE_SEITE 32
typedef struct {
    uint8_t abstand[EB_LINIE_SEITE][EB_LINIE_SEITE];
    uint8_t schwelle[EB_LINIE_SEITE][EB_LINIE_SEITE]; /* 1 = hier liegt eine Schwelle */
} eb_linie;

/* Vorlagen für ein Feld mit diesen Verbindungen (je Richtung ein Bit wie in der
   Gleisebene). Bei genau zweien ist es ein weicher Bogen, sonst geht aus der
   Mitte je eine gerade Linie ab. Ergebnis: Anzahl, höchstens 8 */
int eb_grafik_linien(uint8_t richtungen, const eb_linie *linien[8]);

/* Dasselbe für Gleise: Weichen bekommen einen Bogen für jeden Weg, den ein Zug
   ohne scharfe Kehre fahren kann. Ergebnis: Anzahl */
#define EB_MAX_GLEISLINIEN 28
int eb_grafik_gleise(uint8_t richtungen, const eb_linie *linien[EB_MAX_GLEISLINIEN]);

#endif
