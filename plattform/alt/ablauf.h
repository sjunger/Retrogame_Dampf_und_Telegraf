/* Ablauf des Spiels auf Amiga und Atari ST: nimmt Eingaben an, lässt die Zeit
   laufen und ruft das Zeichnen auf. */
#ifndef EB_ABLAUF_H
#define EB_ABLAUF_H

#include <stdint.h>

#include "eb_spiel.h"

#define EB_EREIGNIS_MAUS 1   /* um dx, dy bewegt */
#define EB_EREIGNIS_LINKS 2  /* Maustaste, wert 1 = gedrückt, 0 = losgelassen */
#define EB_EREIGNIS_RECHTS 3
#define EB_EREIGNIS_TASTE 4  /* wert = EB_TASTE_... */
typedef struct {
    uint8_t art;
    uint8_t wert;
    int16_t dx, dy;
} eb_handgriff;

#define EB_PFEIL_HOCH 1
#define EB_PFEIL_RUNTER 2
#define EB_PFEIL_LINKS 4
#define EB_PFEIL_RECHTS 8

/* Was seit dem letzten Bild geschah */
#define EB_NEU_MAUS 1  /* nur bewegt */
#define EB_NEU_DRUCK 2 /* Taste oder Maustaste gedrückt */
#define EB_NEU_LOS 4   /* Maustaste losgelassen */

extern eb_spiel eb_ablauf_spiel;

/* Legt Spielwelt und Startmenü an, nach der Übernahme der Hardware. Ergebnis 0 =
   das ging nicht, zum Beispiel weil die Texte fehlen */
uint8_t eb_ablauf_start(uint8_t englisch);

/* Ein Durchlauf mit einem Bild. Ergebnis 0 = der Spieler möchte aufhören */
uint8_t eb_ablauf_schritt(void);

#endif
