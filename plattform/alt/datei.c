#include "datei.h"

#include <string.h>

#include "eingaben.h"
#include "geraet.h"
#include "klang.h"
#include "leinwand.h"

/* So viel zuerst: Für die Übersicht der Spielstände reicht der Anfang */
#define ANFANG 1024

static uint8_t klein[512]; /* solange es keinen Bildspeicher gibt */
static uint8_t *puffer = klein;
static uint16_t groesse = sizeof(klein);
static uint16_t stelle, voll;
static uint8_t schreibt, fehler, an_jetzt;
static uint8_t ganz; /* 1 = der Puffer beginnt mit dem Anfang der Datei */
static uint8_t zu_ende;

uint8_t eb_geraet_dateien(uint8_t an)
{
    if (an == an_jetzt) {
        return 0;
    }
    an_jetzt = an;
    voll = 0;
    ganz = 0;
    if (an) {
        eb_klangwerk_halt();
        eb_laufwerk_an();
        return 1;
    }
    eb_laufwerk_aus();
    eb_spielbild_alles_neu();
    eb_eingaben_verwerfen();
    return 1;
}

uint8_t eb_geraet_oeffnen(const char *name, uint8_t zum_schreiben)
{
    puffer = eb_leinwand_puffer(&groesse);
    if (puffer == 0) {
        puffer = klein;
        groesse = sizeof(klein);
    }
    schreibt = zum_schreiben;
    fehler = 0;
    stelle = 0;
    voll = 0;
    zu_ende = 0;
    ganz = (uint8_t)!zum_schreiben;
    return eb_laufwerk_oeffnen(name, zum_schreiben);
}

static void puffer_schreiben(void)
{
    if (stelle > 0 && !fehler && !eb_laufwerk_schreiben(puffer, stelle)) {
        fehler = 1;
    }
    stelle = 0;
}

uint8_t eb_geraet_schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    while (laenge > 0 && !fehler) {
        const uint16_t platz = (uint16_t)(groesse - stelle);
        const uint16_t teil = laenge < platz ? laenge : platz;

        memcpy(puffer + stelle, daten, teil);
        stelle = (uint16_t)(stelle + teil);
        daten += teil;
        laenge = (uint16_t)(laenge - teil);
        if (stelle == groesse) {
            puffer_schreiben();
        }
    }
    return (uint8_t)!fehler;
}

/* Hängt an, was in den Puffer passt */
static void nachladen(void)
{
    uint16_t teil;

    if (zu_ende) {
        return;
    }
    if (voll == groesse) {
        voll = 0;
        stelle = 0;
        ganz = 0;
    }
    teil = (uint16_t)(groesse - voll);
    teil = voll == 0 && ganz && teil > ANFANG ? ANFANG : teil;
    teil = eb_laufwerk_lesen(puffer + voll, teil);
    zu_ende = (uint8_t)(teil == 0);
    voll = (uint16_t)(voll + teil);
}

uint16_t eb_geraet_lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    uint16_t gelesen = 0;

    (void)wo;
    while (gelesen < laenge) {
        uint16_t teil = (uint16_t)(laenge - gelesen);

        if (stelle == voll) {
            nachladen();
            if (stelle == voll) {
                break;
            }
        }
        teil = teil > voll - stelle ? (uint16_t)(voll - stelle) : teil;
        memcpy(daten + gelesen, puffer + stelle, teil);
        stelle = (uint16_t)(stelle + teil);
        gelesen = (uint16_t)(gelesen + teil);
    }
    return gelesen;
}

uint8_t eb_geraet_schliessen(void)
{
    if (schreibt) {
        puffer_schreiben();
    }
    return (uint8_t)(eb_laufwerk_schliessen() && !fehler);
}

uint8_t eb_geraet_noch_einmal(void)
{
    if (schreibt || !ganz || !zu_ende || voll == 0) {
        return 0;
    }
    stelle = 0;
    return 1;
}

uint8_t eb_geraet_ersetzen(const char *neu, const char *alt)
{
    eb_laufwerk_loeschen(alt); /* beim ersten Mal gibt es sie noch nicht */
    return eb_laufwerk_umbenennen(neu, alt);
}

const uint8_t *eb_geraet_ganz(const char *name, uint16_t laenge)
{
    if (!eb_geraet_oeffnen(name, 0)) {
        return 0;
    }
    if (laenge < groesse) {
        while (!zu_ende && voll <= laenge) {
            nachladen();
        }
    }
    (void)eb_geraet_schliessen();
    return zu_ende && voll == laenge ? puffer : 0;
}
