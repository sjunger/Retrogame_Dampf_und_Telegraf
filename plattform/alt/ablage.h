/* Spielstände und Texte auf Amiga und Atari ST */
#ifndef EB_ABLAGE_ALT_H
#define EB_ABLAGE_ALT_H

#include "eb_ablage.h"

/* Nach eb_laufwerk_start. Dateinamen wie am Desktop: STAND1.SAV, AUTO1.SAV */
const eb_ablage *eb_ablage_alt(void);

/* Zeigt "Lädt ..." oder "Speichert ..." mitten im sichtbaren Bild. Nach
   eb_geraet_dateien(0) entsteht es neu. */
void eb_wartebild(uint8_t schreibt);

/* eb_texte_quelle (eb_text.h) lädt die Texte einer Sprache. Auch danach muss noch
   eb_geraet_dateien(0) folgen. */

/* Dateiname zu den Texten einer Sprache */
const char *eb_textdatei(uint8_t englisch);

#endif
