/* Startprogramm der Fassung mit 256 Farben. Prüft Prozessor und Grafikchips und
   lädt erst danach das Spiel aus der Datei spiel256. Es ist für den 68000
   übersetzt und klein: So erscheint der Hinweis auch auf einem Amiga 500, in dessen
   Speicher das Spiel gar nicht passen würde.

   Das Programm kommt ohne C-Laufzeit aus. Von der Workbench gestartet, bekommt es
   deren Nachricht. Es muss sie abholen, bevor es Dateien liest: Sonst hält das
   Betriebssystem sie für die Antwort des Laufwerks. Danach legt es sie für das
   Spiel wieder hin, das sie wie jedes Programm abholt und beantwortet. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdint.h>
#include <workbench/startup.h>

#include "eb_starthinweis.h"
#include "system.h"

#define SPIEL "spiel256"
#define ERGEBNIS_WARNUNG 5

/* Alle Register so weitergeben, wie sie vom Betriebssystem kamen: Darin steht zum
   Beispiel, was hinter dem Befehl getippt wurde. Muss am Anfang des Programms
   stehen, deshalb vor allen Funktionen. */
__asm__("\t.text\n"
        "\t.globl _start\n"
        "_start:\n"
        "\tmovem.l %d0-%d7/%a0-%a6,-(%sp)\n"
        "\tjsr _eb_vorbereiten\n"
        "\tmovem.l (%sp)+,%d0-%d7/%a0-%a6\n"
        "\ttst.l _eb_eintritt\n"
        "\tbeq.s 1f\n"
        "\tpea 1f(%pc)\n"
        "\tmove.l _eb_eintritt,-(%sp)\n"
        "\trts\n"
        "1:\tmovem.l %d2-%d7/%a2-%a6,-(%sp)\n"
        "\tmove.l %d0,-(%sp)\n"
        "\tjsr _eb_aufraeumen\n"
        "\taddq.l #4,%sp\n"
        "\tmovem.l (%sp)+,%d2-%d7/%a2-%a6\n"
        "\trts\n");

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
void *eb_eintritt; /* 0 = das Spiel startet nicht */
static BPTR programm;
static BPTR alter_ordner;
static struct WBStartup *nachricht; /* 0 = aus der Shell oder beim Spiel */
static uint8_t ordner_gewechselt;

/* Beide Werte gibt es nur bei AGA. Lisa hat auf alten Amigas keine Nummer, dort
   steht dann irgendetwas auf den Leitungen, deshalb mehrmals nachsehen */
static uint8_t mit_aga(void)
{
    const uint8_t alice = (uint8_t)((HARDWARE.vposr >> 8) & 0x6F); /* PAL und NTSC */
    uint8_t i;

    if ((SysBase->AttnFlags & AFF_68020) == 0 || alice < 0x22) {
        return 0;
    }
    for (i = 0; i < 32; i++) {
        if ((HARDWARE.deniseid & 0xFF) != 0xF8) {
            return 0;
        }
    }
    return 1;
}

#define SCHREIBEN(wohin, text) ((void)Write(wohin, (APTR)(text), sizeof(text) - 1))

/* Aus der Shell gestartet dort, von der Workbench aus in einem eigenen Fenster */
static void melden(const struct Process *ich, uint8_t ohne_aga)
{
    const uint8_t shell = (uint8_t)(ich->pr_CLI != 0);
    const BPTR wohin = shell ? Output()
                             : Open((CONST_STRPTR) "CON:0/20/640/120/" EB_START_TITEL_DE " - "
                                    EB_START_TITEL_EN, MODE_NEWFILE);
    char taste;

    if (wohin == 0) {
        return;
    }
    if (ohne_aga) {
        SCHREIBEN(wohin, EB_START_OHNE_AGA_DE "\n\n" EB_START_OHNE_AGA_EN "\n");
    } else {
        SCHREIBEN(wohin, EB_START_FEHLER_DE "\n\n" EB_START_FEHLER_EN "\n");
    }
    if (!shell) {
        SCHREIBEN(wohin, "\n" EB_START_TASTE_DE " / " EB_START_TASTE_EN "\n");
        (void)Read(wohin, &taste, 1);
        Close(wohin);
    }
}

/* Bleibt neben dem geladenen Spiel genug für das Bild? Das Spiel selbst könnte den
   Mangel von der Workbench aus nicht mehr melden */
static uint8_t genug_speicher(void)
{
    void *probe = AllocMem(EB_AGA_CHIP_RAM, MEMF_CHIP);

    if (probe != NULL) {
        FreeMem(probe, EB_AGA_CHIP_RAM);
    }
    return (uint8_t)(probe != NULL);
}

void eb_vorbereiten(void)
{
    struct Process *ich;

    SysBase = *(struct ExecBase **)4;
    ich = (struct Process *)FindTask(NULL);
    eb_eintritt = 0;
    programm = 0;
    ordner_gewechselt = 0;
    nachricht = 0;
    if (ich->pr_CLI == 0) {
        (void)WaitPort(&ich->pr_MsgPort);
        nachricht = (struct WBStartup *)GetMsg(&ich->pr_MsgPort);
    }
    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)DOSNAME, 0);
    if (DOSBase == NULL) {
        return;
    }
    if (nachricht != 0 && nachricht->sm_NumArgs > 0) {
        alter_ordner = CurrentDir(nachricht->sm_ArgList[0].wa_Lock);
        ordner_gewechselt = 1;
    }
    if (!mit_aga()) {
        melden(ich, 1);
        return;
    }
    programm = LoadSeg((CONST_STRPTR)SPIEL);
    if (programm != 0 && !genug_speicher()) {
        UnLoadSeg(programm);
        programm = 0;
    }
    if (programm == 0) {
        melden(ich, 0);
        return;
    }
    eb_eintritt = (uint8_t *)BADDR(programm) + 4;
    if (nachricht != 0) {
        PutMsg(&ich->pr_MsgPort, &nachricht->sm_Message);
        nachricht = 0;
    }
}

/* Reicht das Ergebnis des Spiels weiter */
LONG eb_aufraeumen(LONG ergebnis)
{
    if (ordner_gewechselt) {
        (void)CurrentDir(alter_ordner);
    }
    if (programm != 0) {
        UnLoadSeg(programm);
    } else {
        ergebnis = ERGEBNIS_WARNUNG;
    }
    if (DOSBase != NULL) {
        CloseLibrary((struct Library *)DOSBase);
    }
    if (nachricht != 0) {
        Forbid(); /* sonst gibt die Workbench dieses Programm zu früh frei */
        ReplyMsg(&nachricht->sm_Message);
    }
    return ergebnis;
}
