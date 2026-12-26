#include "system.h"

#include <graphics/gfxbase.h>
#include <hardware/dmabits.h>
#include <hardware/intbits.h>
#include <proto/exec.h>
#include <proto/graphics.h>

struct GfxBase *GfxBase;

static struct View *alte_ansicht;
static uint16_t alte_dma;
static uint16_t alte_interrupts;
static uint16_t alte_maus;

uint8_t eb_system_uebernehmen(void)
{
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR) "graphics.library", 0);
    if (GfxBase == NULL) {
        return 0;
    }
    alte_ansicht = GfxBase->ActiView;
    LoadView(NULL);
    WaitTOF();
    WaitTOF();
    OwnBlitter();
    WaitBlit();
    Forbid();
    Disable();
    alte_dma = HARDWARE.dmaconr;
    alte_interrupts = HARDWARE.intenar;
    HARDWARE.intena = 0x7FFF;
    HARDWARE.intreq = 0x7FFF;
    eb_system_bildanfang();
    HARDWARE.dmacon = 0x7FFF;
    alte_maus = HARDWARE.joy0dat;
    return 1;
}

void eb_system_freigeben(void)
{
    eb_system_bildanfang();
    HARDWARE.dmacon = 0x7FFF;
    HARDWARE.intena = 0x7FFF;
    HARDWARE.intreq = 0x7FFF;
    HARDWARE.cop1lc = (ULONG)GfxBase->copinit;
    HARDWARE.copjmp1 = 0;
    HARDWARE.dmacon = (uint16_t)(alte_dma | DMAF_SETCLR);
    HARDWARE.intena = (uint16_t)(alte_interrupts | INTF_SETCLR);
    Enable();
    Permit();
    DisownBlitter();
    LoadView(alte_ansicht);
    WaitTOF();
    WaitTOF();
    CloseLibrary((struct Library *)GfxBase);
}

/* Das eigene Bild bleibt dabei stehen: Das Betriebssystem fasst cop1lc nur an,
   wenn es selbst eine neue Ansicht lädt. */
void eb_system_dateien(uint8_t an)
{
    eb_system_bildanfang();
    if (an) {
        HARDWARE.dmacon = DMAF_AUDIO;
        HARDWARE.intreq = 0x7FFF;
        HARDWARE.dmacon = (uint16_t)((alte_dma & (DMAF_DISK | DMAF_BLITTER)) | DMAF_SETCLR);
        HARDWARE.dmacon = DMAF_BLITHOG;
        HARDWARE.intena = (uint16_t)(alte_interrupts | INTF_SETCLR);
        Enable();
        Permit();
        DisownBlitter();
    } else {
        OwnBlitter();
        WaitBlit();
        Forbid();
        Disable();
        HARDWARE.intena = 0x7FFF;
        HARDWARE.intreq = 0x7FFF;
        HARDWARE.dmacon = DMAF_DISK;
        HARDWARE.dmacon = DMAF_SETCLR | DMAF_BLITTER | DMAF_BLITHOG;
    }
}

void eb_system_bildanfang(void)
{
    /* Am Strahl statt am Interrupt-Signal ablesen: Läuft das Spiel, löscht dessen
       Interrupt das Signal sofort wieder, und eine Schleife darauf wartet ewig */
    uint16_t zeile = eb_system_rasterzeile();
    uint16_t vorher;

    do {
        vorher = zeile;
        zeile = eb_system_rasterzeile();
    } while (zeile >= vorher);
}

uint32_t eb_system_zaehler(void)
{
    /* Das hohe Byte hält den Zähler an, das niedrige gibt ihn wieder frei */
    const uint32_t hoch = CIA_A.ciatodhi;
    const uint32_t mitte = CIA_A.ciatodmid;

    return (hoch << 16) | (mitte << 8) | CIA_A.ciatodlow;
}

uint16_t eb_system_rasterzeile(void)
{
    uint16_t hoch, tief;

    /* Beide Register müssen zur selben Zeile gehören */
    do {
        hoch = HARDWARE.vposr & 1;
        tief = HARDWARE.vhposr >> 8;
    } while (hoch != (HARDWARE.vposr & 1));
    return (uint16_t)((hoch << 8) | tief);
}

uint8_t eb_system_taste(uint8_t *code)
{
    uint16_t zeile;
    uint8_t i;

    if ((CIA_A.ciaicr & CIAICRF_SP) == 0) {
        return 0;
    }
    *code = (uint8_t)~CIA_A.ciasdr;
    /* Empfang bestätigen: Leitung mindestens 85 Mikrosekunden halten */
    CIA_A.ciacra |= CIACRAF_SPMODE;
    for (i = 0; i < 3; i++) {
        zeile = eb_system_rasterzeile();
        while (eb_system_rasterzeile() == zeile) {
        }
    }
    CIA_A.ciacra &= (UBYTE)~CIACRAF_SPMODE;
    return 1;
}

static void tastatur(eb_eingabe *e)
{
    uint8_t code, gedrueckt;

    e->sprache = 0;
    e->ende = 0;
    if (!eb_system_taste(&code)) {
        return;
    }
    gedrueckt = (uint8_t)((code & 1) == 0);
    code = (uint8_t)(code >> 1);
    switch (code) {
    case TASTE_HOCH:
        e->hoch = gedrueckt;
        break;
    case TASTE_RUNTER:
        e->runter = gedrueckt;
        break;
    case TASTE_LINKS:
        e->links = gedrueckt;
        break;
    case TASTE_RECHTS:
        e->rechts = gedrueckt;
        break;
    case TASTE_L:
        e->sprache = gedrueckt;
        break;
    case TASTE_ESC:
        e->ende = gedrueckt;
        break;
    default:
        break;
    }
}

void eb_system_eingabe(eb_eingabe *e)
{
    const uint16_t maus = HARDWARE.joy0dat;

    /* Zwei 8-Bit-Zähler, die überlaufen dürfen */
    e->maus_dx = (int8_t)(uint8_t)((maus & 0xFF) - (alte_maus & 0xFF));
    e->maus_dy = (int8_t)(uint8_t)((maus >> 8) - (alte_maus >> 8));
    alte_maus = maus;
    e->maustaste = (uint8_t)((CIA_A.ciapra & CIAF_GAMEPORT0) == 0);
    tastatur(e);
}
