/* Auswahl der Sprache beim Start. Geladen wird danach nur diese. */
#ifndef EB_SPRACHWAHL_H
#define EB_SPRACHWAHL_H

#include <stdint.h>

#define EB_WAHL_DEUTSCH 0
#define EB_WAHL_ENGLISCH 1
#define EB_WAHL_OFFEN 2
#define EB_WAHL_ENDE 3 /* Esc */

/* Nach der Übernahme der Hardware. Lädt auch das Titelbild TITEL.BLD */
void eb_sprachwahl_start(void);
/* Ein Bild. Ergebnis: EB_WAHL_... */
uint8_t eb_sprachwahl_schritt(void);
/* Die Datei mit den Texten fehlt: Ihr Name steht dann unter den Knöpfen */
void eb_sprachwahl_fehlt(uint8_t englisch);
int16_t eb_sprachwahl_x(uint8_t englisch); /* Mitte des Knopfes */
int16_t eb_sprachwahl_y(void);

#endif
