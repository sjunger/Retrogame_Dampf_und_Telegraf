/* Nur für Messungen im Emulator. FS-UAE gibt dem freien Ersatz für das
   Kickstart 1 MB zusätzliches, schnelles RAM ab Adresse 0xA80000. Das gibt es
   auf echten Geräten nicht und es würde Tempo und Speicher schönen. Dieses
   Programm belegt es und gibt es bis zum Ausschalten nicht mehr frei.

   Mit zwei Zahlen dahinter, zum Beispiel "ramsperre 460 370", bleiben zusätzlich
   nur so viele KB vom langsamen und vom Chip-RAM frei, jeweils am Stück, bei 0
   bleibt es, wie es ist. So lässt
   sich ein Amiga 500 mit 1 MB und echtem Kickstart nachstellen: Das freie
   Kickstart braucht viel mehr Speicher, der Emulator bekommt dafür mehr. */
#include <exec/memory.h>
#include <proto/exec.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct block {
    struct block *naechster;
    uint32_t groesse;
} block;

/* Ergebnis 0 = so viel ist gar nicht frei */
static uint8_t verknappen(uint32_t art, uint32_t frei)
{
    void *rest;
    uint32_t groesse;

    if (frei == 0) {
        return 1;
    }
    rest = AllocMem(frei, art);
    while (rest != NULL && (groesse = AvailMem(art | MEMF_LARGEST)) >= 1024) {
        /* AROS nennt manchmal etwas mehr, als am Stück zu haben ist */
        while (groesse >= 1024 && AllocMem(groesse, art) == NULL) {
            groesse -= 256;
        }
        if (groesse < 1024) {
            break;
        }
    }
    if (rest != NULL) {
        FreeMem(rest, frei);
    }
    return (uint8_t)(rest != NULL);
}

int main(int anzahl, char **worte)
{
    block *behalten = NULL; /* RAM, das es auf dem echten Gerät auch gibt */
    uint32_t groesse;

    while ((groesse = AvailMem(MEMF_FAST | MEMF_LARGEST)) >= 256) {
        block *b = AllocMem(groesse, MEMF_FAST);

        if (b == NULL) {
            break;
        }
        if ((uint32_t)b < 0xA80000 || (uint32_t)b >= 0xB80000) {
            b->naechster = behalten;
            b->groesse = groesse;
            behalten = b;
        }
    }
    while (behalten != NULL) {
        block *b = behalten;

        behalten = b->naechster;
        FreeMem(b, b->groesse);
    }
    if (anzahl == 3 && (!verknappen(MEMF_FAST, (uint32_t)atol(worte[1]) * 1024)
                        || !verknappen(MEMF_CHIP, (uint32_t)atol(worte[2]) * 1024))) {
        return 20; /* bricht auch die Startdatei ab */
    }
    return 0;
}
