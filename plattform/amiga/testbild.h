/* Bildaufbau der Testkarte auf dem Amiga, gemeinsam für OCS und AGA. Das Spiel
   selbst nutzt leinwand_amiga.c.

   Die Karte liegt in einem Ringpuffer mit 24 x 18 Kacheln, etwas größer als
   der sichtbare Ausschnitt. Beim Verschieben wird nur die Anfangsadresse
   geändert, gezeichnet werden nur neu sichtbare Randkacheln. */
#ifndef EB_AMIGA_TESTBILD_H
#define EB_AMIGA_TESTBILD_H

#include "anzeige.h"
#include "eb_ansicht.h"
#include "eb_karte.h"

#define EB_BILD_BREITE 320
#define EB_BILD_HOEHE 256

/* Ringpuffer. Alle Bitplanes einer Zeile liegen hintereinander. Eine Kachel
   weiter rechts sind 2 Byte mehr, das Ende einer Zeile geht nahtlos in die
   nächste über. */
#define EB_RING_BYTES 48L /* je Zeile und Bitplane: 24 Kacheln */
#define EB_RING_KACHELN_Y 18
#define EB_RING_LINIEN (EB_RING_KACHELN_Y * 16)
#define EB_RING_GROESSE (EB_RING_BYTES * EB_EBENEN * EB_RING_LINIEN)
/* Hinter dem Ende stehen die ersten Zeilen noch einmal. So hat der Copper
   zwei Zeilen Zeit, um die Adressen zurückzusetzen. */
#define EB_RING_ANHANG (3 * EB_RING_BYTES * EB_EBENEN)
#define EB_RING_SPEICHER (2 + EB_RING_GROESSE + EB_RING_ANHANG + 6)

/* Fordert Grafikspeicher an. Ergebnis 0 = zu wenig Chip-RAM. Vor der
   Übernahme der Hardware aufrufen. */
uint8_t eb_bild_anfordern(void);
void eb_bild_freigeben(void);
uint32_t eb_bild_speicher(void); /* belegtes Chip-RAM in Byte */

/* Schaltet die Anzeige ein. Nach der Übernahme der Hardware aufrufen. */
void eb_bild_start(void);

/* Erzwingt neue Leisten, zum Beispiel nach einem Sprachwechsel */
void eb_bild_leisten_neu(void);

/* Bereitet das nächste Bild vor. Sichtbar wird es mit dem nächsten Bildanfang. */
void eb_bild_zeichnen(const eb_ansicht *a, const eb_texte *texte, const eb_karte *karte);

/* Direkt nach dem Bildanfang aufrufen: setzt den Mauszeiger passend zum Bild */
void eb_bild_zeiger(void);

#endif
