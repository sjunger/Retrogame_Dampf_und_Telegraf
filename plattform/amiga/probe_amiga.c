/* Amiga: nachgestellte Eingaben und das Ende des Programms, für Probe und
   Bedienungstest. */
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>

#include "eingabe.h"
#include "geraet.h"
#include "leinwand_amiga.h"
#include "tastencodes.h"

uint32_t eb_geraet_frei(void)
{
    return AvailMem(0);
}

/* --- Eingaben --- */

void eb_geraet_maus_melden(int8_t dx, int8_t dy, uint8_t knoepfe)
{
    eb_eingabe_maus(dx, dy, knoepfe);
}

void eb_geraet_taste_melden(uint8_t code, uint8_t gedrueckt)
{
    eb_eingabe_taste(code, gedrueckt);
}

/* Schnittstelle zum Emulator (UAE), auf echten Geräten nicht vorhanden */
typedef uint32_t (*uae_funktion)(uint32_t, ...);

static uae_funktion uae_suchen(void)
{
    struct Library *quelle = OpenResource((CONST_STRPTR) "uae.resource");

    if (quelle != NULL) {
        register struct Library *a6 __asm("a6") = quelle;
        register const char *a0 __asm("a0") = "uaelib_demux";
        register uint32_t d0 __asm("d0");

        __asm volatile("jsr -6(%%a6)" : "=r"(d0), "+r"(a0) : "r"(a6) : "d1", "a1", "cc", "memory");
        return (uae_funktion)d0;
    }
    return 0;
}

static void eingeben(uae_funktion uae, const char *befehl)
{
    static char antwort[64];
    uint8_t i;

    uae(82, (uint32_t)-1, befehl, (uint32_t)strlen(befehl) + 1, antwort, (uint32_t)sizeof(antwort));
    for (i = 0; i < 10; i++) {
        eb_eingabe_bildanfang();
    }
}

/* Lässt den Emulator Maus und Tastatur bewegen */
uint8_t eb_geraet_eingaben_pruefen(void)
{
    const uae_funktion uae = uae_suchen();
    eb_handgriff e;
    uint8_t gut = 0;

    if (uae == 0) {
        return 0;
    }
    eingeben(uae, "KEY_RAW_DOWN 0x4E"); /* Pfeil rechts */
    gut |= (uint8_t)(eb_geraet_pfeile() == EB_PFEIL_RECHTS ? 1 : 0);
    eingeben(uae, "KEY_RAW_UP 0x4E");
    gut |= (uint8_t)(eb_geraet_pfeile() == 0 ? 2 : 0);
    eingeben(uae, "KEY_RAW_DOWN 0x28"); /* L */
    eingeben(uae, "KEY_RAW_UP 0x28");
    eingeben(uae, "MOUSE1_HORIZ 20");
    eingeben(uae, "MOUSE1_HORIZ 0"); /* sonst läuft sie immer weiter */
    eingeben(uae, "JOY1_FIRE_BUTTON 1");
    eingeben(uae, "JOY1_FIRE_BUTTON 0");
    eingeben(uae, "JOY1_2ND_BUTTON 1");
    eingeben(uae, "JOY1_2ND_BUTTON 0");
    while (eb_geraet_ereignis(&e)) {
        gut |= (uint8_t)(e.art == EB_EREIGNIS_TASTE && e.wert == EB_TASTE_SPRACHE ? 4 : 0);
        gut |= (uint8_t)(e.art == EB_EREIGNIS_MAUS ? 8 : 0);
        gut |= (uint8_t)(e.art == EB_EREIGNIS_LINKS ? 16 << (e.wert ? 0 : 1) : 0);
        gut |= (uint8_t)(e.art == EB_EREIGNIS_RECHTS ? 64 << (e.wert ? 0 : 1) : 0);
    }
    eb_eingabe_taub = 1;
    return (uint8_t)(gut == 255);
}

uint8_t eb_geraet_anzeige_pruefen(void)
{
    return eb_leinwand_anzeige_pruefen();
}

/* Die Datei ABBILDER nennt die Diskettenabbilder: "floppy0 /pfad/test.adf" und
   "floppy0 /pfad/zwei.adf", jeweils mit einer 0 am Ende */
uint8_t eb_geraet_diskette(uint8_t andere)
{
    static char namen[600];
    static uint16_t anzahl;
    const uae_funktion uae = uae_suchen();
    const char *befehl = namen;
    uint8_t i;

    if (anzahl == 0) {
        (void)eb_geraet_dateien(1);
        if (eb_geraet_oeffnen("ABBILDER", 0)) {
            anzahl = eb_geraet_lesen(0, (uint8_t *)namen, sizeof(namen) - 1);
            (void)eb_geraet_schliessen();
        }
        (void)eb_geraet_dateien(0);
    }
    if (uae == 0 || anzahl == 0) {
        return 0;
    }
    if (andere) {
        befehl += strlen(namen) + 1;
    }
    eingeben(uae, befehl);
    for (i = 0; i < 200; i++) {
        eb_eingabe_bildanfang();
    }
    return 1;
}

void eb_geraet_ende(uint8_t im_emulator)
{
    const uae_funktion uae = uae_suchen();

    if (im_emulator && uae != 0) {
        Delay(150); /* bis der Emulator alles in das Abbild geschrieben hat */
        uae(13);
        return;
    }
    printf("\nEingabetaste druecken\n");
    (void)getchar();
}
