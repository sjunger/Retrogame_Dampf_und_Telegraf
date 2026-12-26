/* Setzt Maus und Tasten in Aktionen um. Gemeinsam für Amiga und Atari ST.
   Die Plattform füllt eb_eingabe aus ihrer Hardware. */
#ifndef EB_STEUERUNG_H
#define EB_STEUERUNG_H

#include "eb_ansicht.h"

typedef struct {
    int16_t maus_dx; /* Bewegung seit der letzten Abfrage */
    int16_t maus_dy;
    uint8_t maustaste;                   /* 1 = gedrückt */
    uint8_t sprache;                     /* 1 = Taste L gerade gedrückt */
    uint8_t ende;                        /* 1 = Esc gerade gedrückt */
    uint8_t hoch, runter, links, rechts; /* 1 = wird gehalten */
} eb_eingabe;

typedef struct {
    eb_ansicht ansicht;
    eb_texte texte;
    uint8_t englisch;
    uint8_t taste_vorher; /* Maustaste bei der letzten Abfrage */
    uint8_t laeuft;       /* 0 = beenden */
} eb_steuerung;

/* Ergebnis 0 = Texte sind fehlerhaft */
uint8_t eb_steuerung_start(eb_steuerung *s, int16_t breite, int16_t hoehe);

/* Einmal je gezeichnetem Bild. bilder = seit dem letzten Aufruf vergangene
   Monitorbilder (50 pro Sekunde), damit die Tasten auf langsamen Geräten
   genauso schnell verschieben. Ergebnis 1 = Sprache gewechselt. */
uint8_t eb_steuerung_schritt(eb_steuerung *s, const eb_eingabe *e, uint8_t bilder);

#endif
