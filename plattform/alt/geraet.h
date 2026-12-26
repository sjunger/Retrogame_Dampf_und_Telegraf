/* Was Spiel (ablauf.c), Machbarkeitsprobe (probe.c) und Bedienungstest
   (spieltest.c) von Amiga und Atari ST brauchen */
#ifndef EB_GERAET_H
#define EB_GERAET_H

#include <stdint.h>

#include "ablauf.h"
#include "datei.h"
#include "eb_spiel.h"

extern const char eb_geraet_name[];
extern const int16_t eb_geraet_hoehe; /* Punkte, breit sind es immer 320 */
/* In so großen Schritten lässt sich die Karte waagerecht verschieben, eine
   Zweierpotenz */
extern const int16_t eb_geraet_raster;
extern const uint8_t eb_geraet_tempo; /* höchste Geschwindigkeit, 2 = doppelt, 3 = vierfach */

/* Vor der Übernahme der Hardware. Ergebnis 0 = zu wenig Speicher */
uint8_t eb_geraet_start(void);
uint8_t eb_geraet_uebernehmen(void);
void eb_geraet_freigeben(void);
/* Beendet den Emulator oder wartet auf eine Taste */
void eb_geraet_ende(uint8_t im_emulator);

uint32_t eb_geraet_ms(void);
uint32_t eb_geraet_frei(void); /* Byte, nur mit Betriebssystem */
uint32_t eb_geraet_bildspeicher(void);
/* Bis hier zeigt der Stapel gerade */
static inline uint8_t *eb_stapelzeiger(void)
{
    uint8_t *p;

    __asm__ volatile("move.l %%sp,%0" : "=d"(p));
    return p;
}

/* Ruft die Probe mit genügend Stapel auf. Ein Amiga gibt Programmen oft nur 4 KB. */
int eb_geraet_ausfuehren(int (*probe)(void));

/* Unteres Ende des Stapels */
uint8_t *eb_geraet_stapel(void);

/* Alles, was die Oberfläche zeichnet, landet ab jetzt in einem ganzen Bild (1)
   oder nur in den Leisten (0) */
void eb_geraet_ganzes_bild(uint8_t an);

/* Die Karte vollständig neu zeichnen, zum Beispiel nach dem Zoomen */
void eb_geraet_karte_neu(void);

/* Zeichnet Karte, Züge und wenn nötig die obere Leiste, wartet auf den
   Bildanfang. Ergebnis: Fahrzeuge im Bild */
uint8_t eb_geraet_bild(const eb_spiel *s, uint8_t leiste_neu);
uint8_t eb_geraet_punkt(int16_t x, int16_t y); /* Farbe im zuletzt gezeichneten Bild */

/* --- Für das Spiel --- */

uint8_t eb_geraet_ereignis(eb_handgriff *e); /* 0 = es gibt keines */
uint8_t eb_geraet_pfeile(void);

/* Bringt das ganze Bild auf den neuesten Stand und zeigt es. neu: EB_NEU_... */
void eb_geraet_spielbild(const eb_spiel *s, uint8_t neu);

void eb_spielbild_alles_neu(void); /* zeichnet das nächste Bild ganz von vorn */
const uint8_t *eb_spielbild_sichtbar(void);

uint8_t eb_geraet_mit_ton(void); /* 1 = der Ton ist bereit, siehe klang.h */

/* --- Für den Bedienungstest --- */

/* Dasselbe, was die Interrupts von Maus und Tastatur melden. knoepfe: 2 links,
   1 rechts. code: siehe tastencodes.h des Geräts */
void eb_geraet_maus_melden(int8_t dx, int8_t dy, uint8_t knoepfe);
void eb_geraet_taste_melden(uint8_t code, uint8_t gedrueckt);
/* Der Emulator legt eine andere Diskette ein (1) oder wieder die erste (0). Ergebnis
   0 = das geht hier nicht */
uint8_t eb_geraet_diskette(uint8_t andere);
/* Kommen Eingaben von der Hardware an? Im Emulator nach der Übernahme aufrufen */
uint8_t eb_geraet_eingaben_pruefen(void);
/* Steht jeder Bildpunkt auf dem Monitor dort, wo er hingehört? Nur der Amiga kann das
   prüfen. 0 = ja. Danach muss alles neu gezeichnet werden */
uint8_t eb_geraet_anzeige_pruefen(void);

#endif
