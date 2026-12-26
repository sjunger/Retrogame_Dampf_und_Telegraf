/* Atari ST: Übernahme der Hardware, Uhr und Eingaben. Das Bild entsteht in
   leinwand_st.c. */
#include "geraet_st.h"

#include <mint/osbind.h>

#include "eb_altgrafik.h"
#include "eingaben.h"
#include "geraet.h"
#include "klang.h"
#include "leinwand_sw.h"
#include "system.h"
#include "ton_st.h"

const char eb_geraet_name[] = "Atari ST";

/* libcmini reserviert so viel für den Stapel */
long _stksize = EB_STAPEL;

static const uint16_t farben_sw[16] = {0x777};
static uint8_t super;
static uint8_t mit_ton;

static long uhr_lesen(void)
{
    return (long)*(volatile uint32_t *)0x4BA;
}

uint32_t eb_geraet_ms(void)
{
    return (super ? eb_system_uhr() : (uint32_t)Supexec(uhr_lesen)) * 5;
}

uint8_t eb_geraet_uebernommen(void)
{
    return super;
}

/* Das Klangwerk rechnet mit 50 Schritten je Sekunde */
static void klang_takt(void)
{
    static uint8_t rest;

    rest = (uint8_t)(rest + 50);
    if (rest >= eb_system_bilder()) {
        rest = (uint8_t)(rest - eb_system_bilder());
        eb_klangwerk_bild();
    }
}

uint8_t eb_geraet_uebernehmen(void)
{
    super = eb_system_uebernehmen();
    if (super) {
        /* Schwarzweiß: Vom ersten Wert zählt nur, dass 0 Weiß und 1 Schwarz ist */
        eb_system_farben(eb_einfarbig ? farben_sw : eb_ag_palette);
        eb_stimmen_still();
        mit_ton = eb_system_am_bildanfang(klang_takt);
    }
    return super;
}

void eb_geraet_freigeben(void)
{
    if (super) {
        (void)eb_system_am_bildanfang(0);
        eb_stimmen_still();
        mit_ton = 0;
        eb_system_freigeben();
        super = 0;
    }
}

uint8_t eb_geraet_mit_ton(void)
{
    return mit_ton;
}

/* Eine Stimme zählt, wenn sie laut ist und Ton oder Rauschen dazu an sind */
uint8_t eb_geraet_ton_laeuft(void)
{
    const uint8_t mischer = eb_ym_lesen(7);
    uint8_t i;

    for (i = 0; i < 3; i++) {
        if ((eb_ym_lesen((uint8_t)(8 + i)) & 15) != 0 && ((mischer >> i) & 9) != 9) {
            return 1;
        }
    }
    return 0;
}

uint8_t eb_geraet_ereignis(eb_handgriff *e)
{
    return eb_eingaben_holen(e);
}

uint8_t eb_geraet_pfeile(void)
{
    return eb_eingaben_pfeile();
}

int eb_geraet_ausfuehren(int (*programm)(void))
{
    return programm(); /* der Stapel ist schon groß genug */
}
