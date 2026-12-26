/* Texte lesen, Werte einsetzen, Zahlen schreiben, Breite messen.
   Zeichen sind Nummern der eigenen Schrift, kein ASCII und kein UTF-8. */
#ifndef EB_TEXT_H
#define EB_TEXT_H

#include <stdint.h>

#include "eb_texte.h"

typedef struct {
    const uint8_t *daten;
} eb_texte;

/* Prüft die Textdaten einer Sprache. Ergebnis 1 = in Ordnung, 0 = beschädigt
   oder nicht passend zum Programm. Die Daten müssen erhalten bleiben. */
uint8_t eb_texte_oeffnen(eb_texte *texte, const uint8_t *daten, uint32_t groesse);

/* Woher die Texte einer Sprache kommen, bestimmt die Plattform. Ergebnis 0 = sie
   sind gerade nicht erreichbar */
const uint8_t *eb_texte_quelle(uint8_t englisch, uint32_t *groesse);

/* Text zu einer Nummer (TXT_...) */
const uint8_t *eb_text(const eb_texte *texte, uint16_t nummer);

/* Wählt Einzahl oder Mehrzahl. nummer_eins ist der Text mit _EINS. */
uint16_t eb_text_mehrzahl(uint16_t nummer_eins, int32_t anzahl);

/* Schreibt eine Zahl mit Tausenderzeichen der Sprache. Passt sie nicht ins
   Ziel, bleibt es leer. Ergebnis: Länge. 15 Byte reichen für jede Zahl. */
uint16_t eb_text_zahl(const eb_texte *texte, int32_t wert, uint8_t *ziel, uint16_t groesse);

/* Ebenso ohne Tausenderzeichen, für Jahre und Nummern */
uint16_t eb_text_nummer(uint16_t wert, uint8_t *ziel, uint16_t groesse);

/* Schreibt Hundertstel mit einer Stelle nach dem Komma. Was da ist, wird nie
   zu 0 gerundet. */
uint16_t eb_text_menge(const eb_texte *texte, uint16_t hundertstel, uint8_t *ziel,
                       uint16_t groesse);

/* Setzt Werte für {1}, {2} usw. ein. Zu lange Texte werden abgeschnitten.
   Ergebnis: Länge. */
uint16_t eb_text_einsetzen(const uint8_t *vorlage, const uint8_t *const *werte, uint8_t anzahl,
                           uint8_t *ziel, uint16_t groesse);

/* Breite der längsten Zeile in Punkten */
uint16_t eb_text_breite(const uint8_t *text);

#endif
