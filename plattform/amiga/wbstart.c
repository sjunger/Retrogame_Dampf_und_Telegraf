/* Nur für Tests: startet ein Programm so, wie es die Workbench tut, und wartet, bis
   es fertig ist. "wbstart spiel" startet nur, mit "wbstart spiel taste" muss es
   auf die Eingabetaste warten, der Emulator drückt sie. Das Programm darf in einem
   Ordner liegen: "wbstart Spiele/spiel". */
#include <dos/dosextens.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <workbench/startup.h>

typedef uint32_t (*uae_funktion)(uint32_t, ...);

static void eingeben(const char *befehl)
{
    static char antwort[64];
    struct Library *quelle = OpenResource((CONST_STRPTR) "uae.resource");

    if (quelle != NULL) {
        register struct Library *a6 __asm("a6") = quelle;
        register const char *a0 __asm("a0") = "uaelib_demux";
        register uint32_t d0 __asm("d0");

        __asm volatile("jsr -6(%%a6)" : "=r"(d0), "+r"(a0) : "r"(a6) : "d1", "a1", "cc", "memory");
        ((uae_funktion)d0)(82, (uint32_t)-1, befehl, (uint32_t)strlen(befehl) + 1, antwort,
                           (uint32_t)sizeof(antwort));
    }
}

static void liste_leeren(struct List *l)
{
    l->lh_Head = (struct Node *)&l->lh_Tail;
    l->lh_Tail = NULL;
    l->lh_TailPred = (struct Node *)&l->lh_Head;
}

int main(int anzahl, char **worte)
{
    static struct WBStartup start __attribute__((aligned(4)));
    static struct WBArg wer;
    static struct MsgPort antwort;
    static char ordner[64] = "SYS:";
    const BPTR programm = anzahl > 1 ? LoadSeg((CONST_STRPTR)worte[1]) : 0;
    char *name = anzahl > 1 ? strrchr(worte[1], '/') : NULL;
    uint8_t zu_frueh = 0;

    antwort.mp_Node.ln_Type = NT_MSGPORT;
    antwort.mp_SigBit = (UBYTE)AllocSignal(-1);
    antwort.mp_SigTask = FindTask(NULL);
    liste_leeren(&antwort.mp_MsgList);
    if (programm == 0) {
        printf("wbstart: startet nicht\n");
        return 20;
    }
    if (name != NULL && (size_t)(name - worte[1]) < sizeof(ordner) - 4) {
        strncat(ordner, worte[1], (size_t)(name - worte[1]));
        name++;
    } else {
        name = worte[1];
    }
    wer.wa_Lock = Lock((CONST_STRPTR)ordner, ACCESS_READ);
    wer.wa_Name = (STRPTR)name;
    start.sm_Message.mn_ReplyPort = &antwort;
    start.sm_Message.mn_Length = sizeof(start);
    start.sm_Segment = programm;
    start.sm_NumArgs = 1;
    start.sm_ArgList = &wer;
    start.sm_Process = CreateProc((CONST_STRPTR)name, 0, programm, 4096);
    if (start.sm_Process == NULL) {
        printf("wbstart: kein Prozess\n");
        return 20;
    }
    PutMsg(start.sm_Process, &start.sm_Message);
    if (anzahl > 2) {
        Delay(250);
        zu_frueh = (uint8_t)(antwort.mp_MsgList.lh_Head->ln_Succ != NULL);
        eingeben("KEY_RAW_DOWN 0x44");
        eingeben("KEY_RAW_UP 0x44");
    }
    (void)WaitPort(&antwort);
    (void)GetMsg(&antwort);
    UnLoadSeg(programm);
    UnLock(wer.wa_Lock);
    FreeSignal(antwort.mp_SigBit);
    printf("wbstart: %s\n", zu_frueh ? "nicht gewartet" : "in Ordnung");
    return 0;
}
