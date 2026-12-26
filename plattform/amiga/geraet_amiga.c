/* Amiga: Übernahme der Hardware, Stapel, Uhr und Eingaben. Das Bild entsteht in
   leinwand_amiga.c. */
#include <exec/tasks.h>
#include <hardware/dmabits.h>
#include <hardware/intbits.h>
#include <proto/exec.h>

#include "eingabe.h"
#include "eingaben.h"
#include "geraet.h"
#include "geraet_amiga.h"
#include "klang.h"
#include "leinwand.h"
#include "leinwand_amiga.h"
#include "system.h"
#include "ton_amiga.h"

#define STAPEL 8192

const char eb_geraet_name[] = "Amiga";

static uint8_t uebernommen;

uint32_t eb_geraet_ms(void)
{
    return eb_system_zaehler() * 20;
}

/* --- Stapel: Das Betriebssystem gibt Programmen oft nur 4 KB --- */

static uint32_t stapel[STAPEL / 4];

uint8_t *eb_geraet_stapel(void)
{
    return (uint8_t *)stapel;
}

static int (*aufruf)(void);
static int ergebnis;

static void __attribute__((noinline)) aufrufen(void)
{
    ergebnis = aufruf();
}

int eb_geraet_ausfuehren(int (*programm)(void))
{
    struct Task *task = FindTask(NULL);
    APTR unten = task->tc_SPLower;
    APTR oben = task->tc_SPUpper;

    aufruf = programm;
    Forbid();
    task->tc_SPLower = stapel;
    task->tc_SPUpper = stapel + STAPEL / 4;
    Permit();
    __asm__ volatile("move.l %%sp,%%d2\n\t"
                     "move.l %0,%%sp\n\t"
                     "jsr (%1)\n\t"
                     "move.l %%d2,%%sp"
                     :
                     : "a"(stapel + STAPEL / 4), "a"(aufrufen)
                     : "d0", "d1", "d2", "a0", "a1", "cc", "memory");
    Forbid();
    task->tc_SPLower = unten;
    task->tc_SPUpper = oben;
    Permit();
    return ergebnis;
}

/* --- Ton --- */

void eb_paula_aus(uint8_t maske)
{
    HARDWARE.dmacon = maske;
}

void eb_paula_an(uint8_t maske)
{
    HARDWARE.dmacon = (uint16_t)(DMAF_SETCLR | maske);
}

void eb_paula_daten(uint8_t kanal, const uint16_t *daten, uint16_t worte)
{
    HARDWARE.aud[kanal].ac_ptr = (UWORD *)daten;
    HARDWARE.aud[kanal].ac_len = worte;
}

void eb_paula_periode(uint8_t kanal, uint16_t periode)
{
    HARDWARE.aud[kanal].ac_per = periode;
}

void eb_paula_laut(uint8_t kanal, uint8_t laut)
{
    HARDWARE.aud[kanal].ac_vol = laut;
}

uint8_t eb_geraet_mit_ton(void)
{
    return uebernommen;
}

/* Der Chip meldet jedes Mal, wenn ein Kanal ein Stück von vorn beginnt. Das tut er
   auch bei Stille, deshalb zählt nur ein eingeschalteter Kanal */
uint8_t eb_geraet_ton_laeuft(void)
{
    const uint16_t gemeldet = HARDWARE.intreqr & (INTF_AUD0 | INTF_AUD1 | INTF_AUD2 | INTF_AUD3);

    HARDWARE.intreq = INTF_AUD0 | INTF_AUD1 | INTF_AUD2 | INTF_AUD3;
    return (uint8_t)(gemeldet != 0 && (HARDWARE.dmaconr & DMAF_AUDIO) != 0);
}

static void bei_bildanfang(void)
{
    eb_leinwand_bildanfang();
    eb_klangwerk_bild();
}

/* --- Hardware --- */

uint8_t eb_geraet_uebernehmen(void)
{
    eb_eingabe_start();
    eb_laufwerk_abgeben();
    uebernommen = eb_system_uebernehmen();
    if (uebernommen) {
        eb_leinwand_an();
        eb_stimmen_still();
        eb_eingabe_an(1, bei_bildanfang);
    } else {
        eb_laufwerk_zurueckholen(0, 1);
    }
    return uebernommen;
}

void eb_geraet_freigeben(void)
{
    if (uebernommen) {
        eb_leinwand_bereit();
    }
    if (uebernommen) {
        const uint8_t andere = eb_laufwerk_andere();

        eb_leinwand_blitter_warten();
        eb_eingabe_an(0, 0);
        eb_stimmen_still();
        eb_system_freigeben();
        uebernommen = 0;
        eb_laufwerk_zurueckholen(andere, 1);
    }
    eb_leinwand_freigeben();
}

uint8_t eb_geraet_uebernommen(void)
{
    return uebernommen;
}

void eb_geraet_wecken(uint8_t an)
{
    if (an) {
        eb_leinwand_bereit(); /* danach zählt niemand mehr die Bilder */
        eb_leinwand_blitter_warten();
        eb_eingabe_an(0, 0);
        eb_stimmen_still();
        eb_system_dateien(1);
    } else {
        eb_system_dateien(0);
        eb_eingabe_an(1, bei_bildanfang);
    }
}

uint8_t eb_geraet_ereignis(eb_handgriff *e)
{
    return eb_eingaben_holen(e);
}

uint8_t eb_geraet_pfeile(void)
{
    return eb_eingaben_pfeile();
}
