/* Karten-Overlays: Angebot und Nachfrage je Ware als Kreise an den Städten,
   Auslastung als Farbe der Gleise, Telegraf mit Leitungen und dem Alter der
   Preise. Dazu das Auswahlfeld links unten. */
#ifndef EB_OVERLAY_H
#define EB_OVERLAY_H

#include <stdint.h>

#include "eb_spiel.h"

/* Der nächste Overlay, nach dem letzten keiner. Auslastung nur mit Messung. */
void eb_overlay_weiter(eb_spiel *s);
void eb_overlay_waehlen(eb_spiel *s, uint8_t overlay);

/* schritt: 1 = nächste Ware, 0 = vorige */
void eb_overlay_ware(eb_spiel *s, uint8_t schritt);

typedef struct {
    uint8_t radius; /* Punkte, 0 = hier gibt es nichts */
    uint8_t farbe;
    uint8_t zahlfarbe; /* grau bei alten Preisen */
    uint8_t zahl[16]; /* fertiger Text */
} eb_kreis;

/* Kreis für eine Stadt, außer bei der Auslastung */
void eb_overlay_stadt(const eb_spiel *s, uint8_t stadt, eb_kreis *kreis);

/* Farbe für einen Anteil der Zeit in Prozent */
uint8_t eb_overlay_gleisfarbe(uint8_t prozent);

uint8_t eb_overlay_getroffen(const eb_spiel *s);
void eb_overlay_klick(eb_spiel *s);
void eb_overlay_zeichnen(const eb_spiel *s);

#endif
