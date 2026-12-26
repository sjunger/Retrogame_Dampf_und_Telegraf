#include "anzeige.h"

#include "eb_kacheln.h"
#include "system.h"

static uint16_t farbwert(const uint8_t *f)
{
    return (uint16_t)((f[0] << 8) | (f[1] << 4) | f[2]);
}

/* Farben der Gegner, so nah wie möglich an denen vom Desktop */
static const uint16_t gegner[3] = {0x92B, 0xF80, 0x0BB};

void eb_anzeige_palette(void)
{
    uint8_t i;

    HARDWARE.bplcon3 = EB_BPLCON3;
    for (i = 0; i < EB_FARBEN; i++) {
        HARDWARE.color[i] = farbwert(eb_farben[i]);
        HARDWARE.color[EB_FARBEN + i] = 0;
    }
    for (i = 0; i < 3; i++) {
        HARDWARE.color[EB_FARBEN + i] = gegner[i];
    }
    HARDWARE.color[21] = farbwert(eb_farben[EB_FARBE_SCHWARZ]);
    HARDWARE.color[22] = farbwert(eb_farben[EB_FARBE_WEISS]);
}

uint8_t eb_anzeige_farbe(uint8_t farbe, uint8_t kachel, uint8_t x, uint8_t y)
{
    (void)kachel;
    (void)x;
    (void)y;
    return farbe;
}
