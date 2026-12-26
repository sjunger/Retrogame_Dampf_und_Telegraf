#include "eb_kalender.h"

void eb_kalender_start(eb_datum *datum, uint16_t jahr)
{
    datum->jahr = jahr;
    datum->monat = 1;
    datum->tag = 1;
    datum->viertel = 0;
}

/* Zählt weiter, statt aus der Ticknummer zu teilen: Divisionen sind auf dem
   68000 langsam. */
uint8_t eb_kalender_weiter(eb_datum *datum)
{
    datum->viertel++;
    if (datum->viertel < EB_TICKS_PRO_TAG) {
        return 0;
    }
    datum->viertel = 0;
    datum->tag++;
    if (datum->tag <= EB_TAGE_PRO_MONAT) {
        return EB_NEUER_TAG;
    }
    datum->tag = 1;
    datum->monat++;
    if (datum->monat <= EB_MONATE_PRO_JAHR) {
        return EB_NEUER_TAG | EB_NEUER_MONAT;
    }
    datum->monat = 1;
    datum->jahr++;
    return EB_NEUER_TAG | EB_NEUER_MONAT | EB_NEUES_JAHR;
}
