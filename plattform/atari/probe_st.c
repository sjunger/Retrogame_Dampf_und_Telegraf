/* Atari ST: nachgestellte Eingaben und das Ende des Programms, für Probe und
   Bedienungstest. */
#include <mint/osbind.h>

#include "geraet.h"
#include "geraet_st.h"
#include "system.h"

uint32_t eb_geraet_frei(void)
{
    return (uint32_t)Malloc(-1L);
}

void eb_geraet_maus_melden(int8_t dx, int8_t dy, uint8_t knoepfe)
{
    eb_system_tastaturbyte((uint8_t)(0xF8 | knoepfe));
    eb_system_tastaturbyte((uint8_t)dx);
    eb_system_tastaturbyte((uint8_t)dy);
}

void eb_geraet_taste_melden(uint8_t code, uint8_t gedrueckt)
{
    eb_system_tastaturbyte((uint8_t)(gedrueckt ? code : code | 0x80));
}

uint8_t eb_geraet_anzeige_pruefen(void)
{
    return 0;
}

uint8_t eb_geraet_eingaben_pruefen(void)
{
    return eb_system_tastatur_antwortet();
}

uint8_t eb_geraet_diskette(uint8_t andere)
{
    (void)andere;
    return 0; /* Hatari nimmt dafür von innen keinen Befehl an */
}

uint8_t *eb_geraet_stapel(void)
{
    return eb_stapelzeiger() - (EB_STAPEL - 1024); /* etwas davon ist schon belegt */
}

/* Hatari kennt zwei zusätzliche Befehle ("Native Features"). Auf echten Geräten
   gibt es sie nicht. */
static long emulator_beenden(void)
{
    long nummer;

    __asm__ volatile("pea 1f\n\t"
                     "clr.l -(%%sp)\n\t"
                     ".dc.w 0x7300\n\t"
                     "addq.l #8,%%sp\n\t"
                     "move.l %%d0,%0\n\t"
                     "clr.l -(%%sp)\n\t"
                     "move.l %%d0,-(%%sp)\n\t"
                     "clr.l -(%%sp)\n\t"
                     ".dc.w 0x7301\n\t"
                     "lea 12(%%sp),%%sp\n\t"
                     "bra.s 2f\n"
                     "1:\t.asciz \"NF_SHUTDOWN\"\n\t"
                     ".even\n"
                     "2:"
                     : "=d"(nummer) : : "d0", "d1", "a0", "a1", "cc", "memory");
    return nummer;
}

void eb_geraet_ende(uint8_t im_emulator)
{
    if (im_emulator) {
        (void)Supexec(emulator_beenden);
    }
    (void)Cconws("\r\nTaste druecken\r\n");
    (void)Cconin();
}
