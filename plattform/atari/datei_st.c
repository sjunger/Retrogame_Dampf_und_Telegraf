/* Atari ST: Dateien auf Diskette und Festplatte. TOS läuft neben dem Spiel weiter
   und merkt selbst, wenn die Diskette gewechselt wurde. */
#include <mint/osbind.h>

#include "datei.h"
#include "geraet_st.h"

#define VEKTOR_FEHLER (*(volatile uint32_t *)0x404)

/* Ersetzt die Rückfragen des Betriebssystems, zum Beispiel bei einer
   schreibgeschützten Diskette: Die Fehlernummer geht an das Programm zurück. */
__asm__(".text\n\t"
        ".even\n"
        "eb_fehler_melden:\n\t"
        "move.w 4(%sp),%d0\n\t"
        "ext.l %d0\n\t"
        "rts\n");
extern void fehler_melden(void) __asm__("eb_fehler_melden");

static uint32_t alter_fehler;
static uint8_t ersetzt;
static int16_t datei = -1;

void eb_laufwerk_start(void)
{
}

void eb_laufwerk_ende(void)
{
}

/* A und B sind immer Disketten */
uint8_t eb_laufwerk_festplatte(void)
{
    return (uint8_t)(Dgetdrv() >= 2);
}

void eb_laufwerk_an(void)
{
    ersetzt = eb_geraet_uebernommen();
    if (ersetzt) {
        alter_fehler = VEKTOR_FEHLER;
        VEKTOR_FEHLER = (uint32_t)fehler_melden;
    }
}

void eb_laufwerk_aus(void)
{
    if (ersetzt) {
        VEKTOR_FEHLER = alter_fehler;
        ersetzt = 0;
    }
}

uint8_t eb_laufwerk_oeffnen(const char *name, uint8_t zum_schreiben)
{
    const long ergebnis = zum_schreiben ? Fcreate(name, 0) : Fopen(name, 0);

    datei = (int16_t)(ergebnis < 0 ? -1 : ergebnis);
    return (uint8_t)(ergebnis >= 0);
}

uint16_t eb_laufwerk_lesen(uint8_t *ziel, uint16_t laenge)
{
    const long gelesen = Fread(datei, (long)laenge, ziel);

    return (uint16_t)(gelesen > 0 ? gelesen : 0);
}

uint8_t eb_laufwerk_schreiben(const uint8_t *quelle, uint16_t laenge)
{
    return (uint8_t)(Fwrite(datei, (long)laenge, quelle) == (long)laenge);
}

uint8_t eb_laufwerk_schliessen(void)
{
    long ergebnis = -1;

    if (datei >= 0) {
        ergebnis = Fclose(datei);
        datei = -1;
    }
    return (uint8_t)(ergebnis >= 0);
}

void eb_laufwerk_loeschen(const char *name)
{
    (void)Fdelete(name);
}

uint8_t eb_laufwerk_umbenennen(const char *alt, const char *neu)
{
    return (uint8_t)(Frename(0, alt, neu) == 0);
}
