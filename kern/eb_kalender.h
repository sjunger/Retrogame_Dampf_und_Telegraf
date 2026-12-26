/* Kalender: 1 Jahr = 12 Monate zu je 30 Tagen, 1 Tag = 4 Ticks. */
#ifndef EB_KALENDER_H
#define EB_KALENDER_H

#include <stdint.h>

#define EB_TICKS_PRO_TAG 4
#define EB_TAGE_PRO_MONAT 30
#define EB_MONATE_PRO_JAHR 12
#define EB_TICKS_PRO_JAHR ((uint32_t)1440)

typedef struct {
    uint16_t jahr;
    uint8_t monat;   /* 1 bis 12 */
    uint8_t tag;     /* 1 bis 30 */
    uint8_t viertel; /* 0 bis 3, Tick innerhalb des Tages */
} eb_datum;

/* Was mit dem letzten Tick begonnen hat, als Bits. Ein neuer Monat ist immer
   auch ein neuer Tag, ein neues Jahr auch ein neuer Monat. */
#define EB_NEUER_TAG 1
#define EB_NEUER_MONAT 2
#define EB_NEUES_JAHR 4

/* Setzt den 1. Januar des Jahres */
void eb_kalender_start(eb_datum *datum, uint16_t jahr);

/* Geht einen Tick weiter. Ergebnis: Bits EB_NEUER_TAG bis EB_NEUES_JAHR */
uint8_t eb_kalender_weiter(eb_datum *datum);

#endif
