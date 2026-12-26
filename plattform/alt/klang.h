/* Ton auf Amiga OCS und Atari ST. Jedes Geräusch ist eine kurze Notenliste aus
   Bausteinen, zum Beispiel drei Hammerschläge. klang.c spielt sie 50-mal je Sekunde
   aus dem Interrupt am Bildanfang, die Bausteine klingen auf jedem Gerät anders:
   plattform/amiga/ton_amiga.c und plattform/atari/ton_st.c. */
#ifndef EB_ALT_KLANG_H
#define EB_ALT_KLANG_H

#include <stdint.h>

#include "eb_klang.h"

/* Bausteine. Zuerst die mit festem Verlauf, danach die mit gehaltenem Ton */
#define EB_BS_KLICK 0
#define EB_BS_HAMMER 1
#define EB_BS_HOLZ 2
#define EB_BS_GLOCKE 3
#define EB_BS_MUENZE 4
#define EB_BS_RELAIS_AN 5
#define EB_BS_RELAIS_AB 6
#define EB_BS_SCHUTT 7
#define EB_BS_PAPIER 8
#define EB_BS_DAMPF 9
#define EB_BS_BRUMM 10
#define EB_BS_PFEIFE 11
#define EB_BS_ORGEL 12
#define EB_BS_BASS 13
#define EB_BAUSTEINE 14
#define EB_BS_GEHALTEN EB_BS_BRUMM

#define EB_STIMMEN 3
#define EB_LAUT 64 /* volle Lautstärke einer Note */

/* --- Für das Spiel --- */

/* Je Bild einmal: holt die vorgemerkten Geräusche ab */
void eb_klangwerk_weiter(eb_spiel *s, uint32_t ms);
/* Während die Diskette arbeitet, fährt kein Zug */
void eb_klangwerk_halt(void);
/* Aus dem Interrupt, 50-mal je Sekunde */
void eb_klangwerk_bild(void);

/* --- Zum Prüfen und für die Hörproben --- */

/* Schickt Geräusche direkt, ein Bit je Geräusch */
void eb_klangwerk_spielen(uint16_t klaenge);
void eb_klangwerk_einstellen(uint8_t lautstaerke, uint8_t fahrt, uint8_t tempo);
uint16_t eb_klangwerk_gespielt(void); /* begonnen seit dem letzten Mal */
uint8_t eb_klangwerk_beschaeftigt(void);

/* --- Vom Gerät, beides läuft im Interrupt --- */

/* Beginnt einen Baustein. hertz: Tonhöhe, 0 = seine eigene. dauer: so viele Bilder
   wird ein gehaltener Ton gehalten, danach klingt er aus */
void eb_stimme_an(uint8_t stimme, uint8_t baustein, uint16_t hertz, uint8_t laut, uint8_t dauer);
/* Nach allen Noten eines Bilds. stufe: Lautstärke 0 bis EB_LAUTSTAERKEN */
void eb_stimmen_bild(uint8_t stufe);

/* 1 = der Tonchip spielt gerade etwas, gelesen aus der Hardware */
uint8_t eb_geraet_ton_laeuft(void);

#endif
