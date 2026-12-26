/* Amiga: Dateien auf Diskette und Festplatte. Während des Spiels ist das
   Betriebssystem abgeschaltet, für jeden Zugriff wird es kurz geweckt.

   In der Zwischenzeit kann jemand die Diskette wechseln. Hielte das Dateisystem
   die neue für die alte, würde es sie beschädigen. Deshalb gibt es das Laufwerk
   vorher ab (ACTION_INHIBIT, wie für ein Kopierprogramm) und bekommt es nur
   zurück, wenn dieselbe Diskette unverändert darin liegt. */
#include <devices/trackdisk.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/filehandler.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stddef.h>
#include <string.h>
#include <workbench/startup.h>

#include "datei.h"
#include "geraet_amiga.h"
#include "leinwand.h"
#include "system.h"

#define CIA_B (*(volatile struct CIA *)0xBFD000)
#define KEINS 255
#define DISKETTE_HOECHSTENS 4000 /* Blöcke. Eine Diskette hat 1760 oder 3520 */

extern struct WBStartup *_WBenchMsg;

static struct MsgPort *dateisystem;
static uint8_t einheit = KEINS; /* Diskettenlaufwerk 0 bis 3 */
static uint8_t festplatte;
static BPTR alter_ordner;
static uint8_t ordner_gewechselt;
static BPTR datei;
static struct IOExtTD motor;
static uint8_t motor_bereit;

/* Die Mitte der Diskette, Block 880, beschreibt sie und ändert sich mit jeder
   Datei: Daran ist sie wiederzuerkennen */
#define BLOCK 512
#define WURZEL (880L * BLOCK)
static uint8_t wurzel[BLOCK];
static uint8_t wurzel_bekannt;
static uint8_t fremd; /* 1 = eine andere Diskette, nicht anrühren */

/* Name des Laufwerks, dessen Dateisystem dieses ist, zum Beispiel DF0 */
static void laufwerk_suchen(void)
{
    const struct DosLibrary *dos = (const struct DosLibrary *)DOSBase;
    const struct DosInfo *info;
    const struct DeviceNode *k;

    Forbid();
    info = (const struct DosInfo *)BADDR(((const struct RootNode *)dos->dl_Root)->rn_Info);
    for (k = BADDR(info->di_DevInfo); k != NULL; k = BADDR(k->dn_Next)) {
        if (k->dn_Type == DLT_DEVICE && k->dn_Task == dateisystem) {
            const uint8_t *name = BADDR(k->dn_Name);

            if (name[0] == 3 && name[1] == 'D' && name[2] == 'F' && name[3] >= '0'
                && name[3] <= '3') {
                einheit = (uint8_t)(name[3] - '0');
            }
        }
    }
    Permit();
}

void eb_laufwerk_start(void)
{
    static struct InfoData info __attribute__((aligned(4)));
    struct Process *ich = (struct Process *)FindTask(NULL);
    BPTR ordner;

    /* Statt eines Fensters mit Rückfrage soll ein Fehler zurückkommen */
    ich->pr_WindowPtr = (APTR)-1;
    /* Von der Workbench gestartet, liegt der aktuelle Ordner sonst woanders */
    if (_WBenchMsg != NULL && _WBenchMsg->sm_NumArgs > 0) {
        alter_ordner = CurrentDir(_WBenchMsg->sm_ArgList[0].wa_Lock);
        ordner_gewechselt = 1;
    }
    ordner = Lock((CONST_STRPTR) "", ACCESS_READ);
    if (ordner != 0) {
        dateisystem = ((struct FileLock *)BADDR(ordner))->fl_Task;
        festplatte = (uint8_t)(Info(ordner, &info) && info.id_NumBlocks > DISKETTE_HOECHSTENS);
        UnLock(ordner);
        if (!festplatte) {
            laufwerk_suchen();
        }
    }
    if (einheit != KEINS) {
        motor.iotd_Req.io_Message.mn_ReplyPort = &ich->pr_MsgPort;
        motor.iotd_Req.io_Message.mn_Length = sizeof(motor);
        motor_bereit = (uint8_t)(OpenDevice((CONST_STRPTR)TD_NAME, einheit,
                                            (struct IORequest *)&motor, 0) == 0);
    }
}

void eb_laufwerk_ende(void)
{
    if (motor_bereit) {
        CloseDevice((struct IORequest *)&motor);
        motor_bereit = 0;
    }
    if (ordner_gewechselt) {
        (void)CurrentDir(alter_ordner);
        ordner_gewechselt = 0;
    }
}

uint8_t eb_laufwerk_festplatte(void)
{
    return festplatte;
}

/* Wurde die Diskette gewechselt, während das Betriebssystem schlief? Der Motor
   steht dabei still. */
uint8_t eb_laufwerk_andere(void)
{
    uint8_t ergebnis;

    if (einheit == KEINS) {
        return 0;
    }
    CIA_B.ciaprb = 0xFF;
    CIA_B.ciaprb = (uint8_t)~(8U << einheit);
    eb_system_bildanfang();
    ergebnis = (uint8_t)((CIA_A.ciapra & CIAF_DSKCHANGE) == 0);
    CIA_B.ciaprb = 0xFF;
    return ergebnis;
}

static void befehl(LONG art, LONG wert)
{
    static struct StandardPacket paket __attribute__((aligned(4)));
    struct MsgPort *antwort = &((struct Process *)FindTask(NULL))->pr_MsgPort;

    if (dateisystem == NULL) {
        return;
    }
    memset(&paket, 0, sizeof(paket));
    paket.sp_Msg.mn_Node.ln_Name = (char *)&paket.sp_Pkt;
    paket.sp_Msg.mn_Length = sizeof(paket);
    paket.sp_Pkt.dp_Link = &paket.sp_Msg;
    paket.sp_Pkt.dp_Port = antwort;
    paket.sp_Pkt.dp_Type = art;
    paket.sp_Pkt.dp_Arg1 = wert;
    PutMsg(dateisystem, &paket.sp_Msg);
    (void)WaitPort(antwort);
    (void)GetMsg(antwort);
}

/* Schreibt alles auf die Diskette, was Dateisystem und Laufwerk noch im Speicher
   halten. Ohne das wäre sie beschädigt, sobald das Spiel das Betriebssystem
   wieder abschaltet. */
static void ausschreiben(void)
{
    befehl(ACTION_FLUSH, 0);
    if (motor_bereit) {
        motor.iotd_Req.io_Command = CMD_UPDATE; /* auch die letzte Spur */
        (void)DoIO((struct IORequest *)&motor);
    }
}

/* Ergebnis: im Bildspeicher, denn alte Betriebssysteme lesen nur ins Chip-RAM.
   0 = nicht lesbar */
static const uint8_t *wurzel_lesen(void)
{
    uint16_t groesse;
    uint8_t *ziel = eb_leinwand_puffer(&groesse);

    if (!motor_bereit || ziel == NULL) {
        return NULL;
    }
    motor.iotd_Req.io_Command = CMD_CLEAR; /* nichts aus dem Zwischenspeicher */
    (void)DoIO((struct IORequest *)&motor);
    motor.iotd_Req.io_Command = CMD_READ;
    motor.iotd_Req.io_Data = ziel;
    motor.iotd_Req.io_Length = BLOCK;
    motor.iotd_Req.io_Offset = WURZEL;
    return DoIO((struct IORequest *)&motor) == 0 ? ziel : NULL;
}

void eb_laufwerk_abgeben(void)
{
    if (!fremd) {
        const uint8_t *neu;

        ausschreiben();
        neu = wurzel_lesen();
        wurzel_bekannt = (uint8_t)(neu != NULL);
        if (neu != NULL) {
            memcpy(wurzel, neu, BLOCK);
        }
    }
    if (einheit != KEINS && !fremd) {
        befehl(ACTION_INHIBIT, DOSTRUE);
    }
    if (motor_bereit) {
        /* Sonst hielte ihn das Betriebssystem nach dem Aufwachen für laufend */
        motor.iotd_Req.io_Command = TD_MOTOR;
        motor.iotd_Req.io_Length = 0;
        (void)DoIO((struct IORequest *)&motor);
    }
}

void eb_laufwerk_zurueckholen(uint8_t andere, uint8_t fuer_immer)
{
    if (einheit == KEINS) {
        return;
    }
    if (andere) {
        Delay(200); /* so lange kann es dauern, bis auch das Laufwerk es merkt */
    }
    if (!fuer_immer && (andere || fremd)) {
        const uint8_t *jetzt = wurzel_lesen();

        fremd = (uint8_t)(!wurzel_bekannt || jetzt == NULL || memcmp(jetzt, wurzel, BLOCK) != 0);
        if (fremd) {
            return;
        }
    }
    fremd = 0;
    befehl(ACTION_INHIBIT, DOSFALSE);
}

void eb_laufwerk_an(void)
{
    if (eb_geraet_uebernommen()) {
        const uint8_t andere = eb_laufwerk_andere();

        eb_geraet_wecken(1);
        eb_laufwerk_zurueckholen(andere, 0);
    }
}

void eb_laufwerk_aus(void)
{
    if (eb_geraet_uebernommen()) {
        eb_laufwerk_abgeben();
        eb_geraet_wecken(0);
    } else {
        ausschreiben();
    }
}

uint8_t eb_laufwerk_oeffnen(const char *name, uint8_t zum_schreiben)
{
    if (fremd) {
        return 0;
    }
    datei = Open((CONST_STRPTR)name, zum_schreiben ? MODE_NEWFILE : MODE_OLDFILE);
    return (uint8_t)(datei != 0);
}

uint16_t eb_laufwerk_lesen(uint8_t *ziel, uint16_t laenge)
{
    const LONG gelesen = Read(datei, ziel, laenge);

    return (uint16_t)(gelesen > 0 ? gelesen : 0);
}

uint8_t eb_laufwerk_schreiben(const uint8_t *quelle, uint16_t laenge)
{
    return (uint8_t)(Write(datei, (APTR)quelle, laenge) == (LONG)laenge);
}

uint8_t eb_laufwerk_schliessen(void)
{
    if (datei == 0) {
        return 0;
    }
    Close(datei);
    datei = 0;
    return 1;
}

void eb_laufwerk_loeschen(const char *name)
{
    if (!fremd) {
        (void)DeleteFile((CONST_STRPTR)name);
    }
}

uint8_t eb_laufwerk_umbenennen(const char *alt, const char *neu)
{
    return (uint8_t)(!fremd && Rename((CONST_STRPTR)alt, (CONST_STRPTR)neu) != 0);
}
