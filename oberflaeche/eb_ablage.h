/* Wohin mit den Spielständen? Die Plattform stellt diese Funktionen, der Rest
   ist überall gleich. Plätze sind Nummern, keine Dateinamen. */
#ifndef EB_ABLAGE_H
#define EB_ABLAGE_H

#include <stdint.h>

#include "eb_stand.h"

#define EB_PLAETZE_HAND 8 /* vom Spieler belegt */
#define EB_PLAETZE_AUTO 3 /* automatisch, dahinter */
#define EB_PLAETZE (EB_PLAETZE_HAND + EB_PLAETZE_AUTO)
#define EB_KEIN_PLATZ 255

typedef struct {
    /* Ergebnis 0 = geht nicht. Es ist immer nur ein Platz offen. */
    uint8_t (*oeffnen)(void *wo, uint8_t platz, uint8_t zum_schreiben);
    eb_stand_leser lesen;
    eb_stand_schreiber schreiben;
    /* Nach dem Schreiben mit gut = 1: erst jetzt den alten Stand ersetzen.
       Mit gut = 0 bleibt er erhalten. Ergebnis 0 = Fehler */
    uint8_t (*schliessen)(void *wo, uint8_t gut);
    void *wo;
    /* 1 = langsames Gerät: Die Übersicht wird nur gelesen, wenn Speichern oder
       Laden sie zeigen, und Änderungen werden ohne Prüfsumme bemerkt */
    uint8_t traege;
    uint8_t ohne_auto; /* 1 = Diskette: nicht automatisch speichern */
} eb_ablage;

/* Was die Liste über einen Platz zeigt */
#define EB_PLATZ_GUT 0 /* sonst EB_STAND_FASSUNG usw. */
#define EB_PLATZ_LEER 100
typedef struct {
    uint32_t folge; /* der neueste hat die höchste Nummer */
    int32_t kasse;
    uint16_t jahr;
    uint8_t monat;
    uint8_t tag;
    uint8_t zuege;
    uint8_t zustand;
} eb_platz;

#endif
