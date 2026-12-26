#include "karte_bmp.h"

#include "bmp.h"

#define GLEIS EB_GELAENDE_ARTEN
#define BAHNHOF (EB_GELAENDE_ARTEN + 1)

static const unsigned char farben[EB_GELAENDE_ARTEN + 2][3] = {
    {150, 190, 110}, /* Ebene */
    {50, 120, 60},   /* Wald */
    {180, 150, 90},  /* Hügel */
    {130, 125, 120}, /* Berg */
    {50, 120, 200},  /* Fluss */
    {210, 40, 40},   /* Stadt */
    {0, 0, 0},       /* Gleis */
    {255, 230, 0}    /* Bahnhof */
};

int karte_bmp_schreiben(const char *name, const eb_karte *karte)
{
    static unsigned char punkte[EB_KARTE_FELDER];
    uint32_t i;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        const uint16_t feld = (uint16_t)i;
        const uint8_t art = eb_karte_art(karte, feld);

        if (eb_karte_bahnhof(karte, feld)) {
            punkte[i] = BAHNHOF;
        } else {
            punkte[i] = karte->gleise[i] != 0 && art != EB_STADT ? GLEIS : art;
        }
    }
    return bmp_schreiben(name, punkte, EB_KARTE_BREITE, EB_KARTE_HOEHE, 4, farben);
}
