/* Übernimmt die Atari-Hardware und gibt sie wieder frei. */
#ifndef EB_ATARI_SYSTEM_H
#define EB_ATARI_SYSTEM_H

#include <stdint.h>

/* Ergebnis 0 = unbekannte Auflösung. Danach läuft das Programm mit vollen Rechten
   und eigener Tastatur- und Mausabfrage, Dateien und Ausgabe sind tabu. */
uint8_t eb_system_uebernehmen(void);
void eb_system_freigeben(void);

/* Je Farbe 0xRGB mit Werten von 0 bis 7 */
void eb_system_farben(const uint16_t farben[16]);

/* Zeigt ab dem nächsten Bildanfang diesen Speicher, Adresse durch 256 teilbar */
void eb_system_bildschirm(const void *adresse);

/* Wartet auf den nächsten Bildanfang */
void eb_system_bildanfang(void);
uint32_t eb_system_bild(void); /* zählt mit jedem Bild weiter */

uint32_t eb_system_zaehler(void); /* Monitorbilder */
uint8_t eb_system_bilder(void);   /* so viele pro Sekunde: Farbe 50, Schwarzweiß 71 */
uint32_t eb_system_uhr(void);     /* 200 pro Sekunde */

/* bei_bildanfang läuft ab jetzt bei jedem Monitorbild im Interrupt, 0 = nichts mehr.
   Ergebnis 0 = das Betriebssystem hat keinen Platz mehr dafür */
uint8_t eb_system_am_bildanfang(void (*bei_bildanfang)(void));

/* Ein Byte vom Tastaturprozessor. Kommt sonst aus dem Interrupt, das
   Messprogramm ruft es zum Prüfen direkt auf. */
void eb_system_tastaturbyte(uint8_t byte);

/* Fragt die Uhr des Tastaturprozessors ab. Ergebnis 1 = die Antwort kam über
   den Interrupt an. */
uint8_t eb_system_tastatur_antwortet(void);

#endif
