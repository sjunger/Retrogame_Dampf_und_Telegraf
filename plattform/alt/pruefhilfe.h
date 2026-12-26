/* Hilfen für die Prüfprogramme spieltest.c und dauerlauf.c: Bericht und
   nachgestellte Eingaben von Tastatur und Maus */
#ifndef EB_PRUEFHILFE_H
#define EB_PRUEFHILFE_H

#include <stdint.h>

/* Umbauten sucht spielbild.c reihum. So viele Bilder dauert ein voller Durchgang
   höchstens, dazu zwei für beide Bildspeicher */
#define DURCHGANG 18

extern uint8_t gut; /* 0 = es gab Fehler */

void melden(const char *form, ...);
uint8_t pruefen(uint8_t bedingung, const char *was);
uint8_t schritt(uint8_t anzahl);
void paket(int8_t dx, int8_t dy);
void maus_zu(int16_t x, int16_t y);
void maustaste(uint8_t neu);
void klicken(int16_t x, int16_t y);
void taste(uint8_t code);
void im_fenster(int16_t x, int16_t y);
void platz_klicken(uint8_t platz);
void laden(uint8_t platz, uint8_t ungesichert);
uint32_t summe(void);
void bericht_schreiben(const char *name);

#endif
