#include "anzeige.h"

#include "eb_kacheln.h"
#include "system.h"

#define STUFEN 15

static uint16_t farbwert(const uint8_t *f, uint8_t stufe)
{
    /* Stufe 0 ist die Originalfarbe, danach immer dunkler bis 16/30 */
    const uint8_t teil = (uint8_t)(30 - stufe);

    return (uint16_t)(((f[0] * teil / 30) << 8) | ((f[1] * teil / 30) << 4) | (f[2] * teil / 30));
}

void eb_anzeige_palette(void)
{
    uint8_t stufe, i;

    for (stufe = 0; stufe < STUFEN + 1; stufe++) {
        /* 8 Bänke mit je 32 Farben */
        HARDWARE.bplcon3 = (uint16_t)(((stufe >> 1) << 13) | EB_BPLCON3);
        for (i = 0; i < EB_FARBEN; i++) {
            HARDWARE.color[(stufe & 1) * EB_FARBEN + i] = farbwert(eb_farben[i], stufe);
        }
    }
    /* Bank 7 ist noch gewählt: Farben 241 und 242 für den Mauszeiger */
    HARDWARE.color[17] = farbwert(eb_farben[EB_FARBE_SCHWARZ], 0);
    HARDWARE.color[18] = farbwert(eb_farben[EB_FARBE_WEISS], 0);
    HARDWARE.bplcon3 = EB_BPLCON3;
}

uint8_t eb_anzeige_farbe(uint8_t farbe, uint8_t kachel, uint8_t x, uint8_t y)
{
    const uint8_t stufe = (uint8_t)((kachel % EB_KACHEL_VARIANTEN) * 3 + (x + y) / 6);

    return (uint8_t)(farbe + EB_FARBEN * (stufe < STUFEN ? stufe : STUFEN - 1));
}
