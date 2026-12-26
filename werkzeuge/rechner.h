/* Ein Spieler, der rechnet, bevor er baut. Für das Balancieren: Er spielt die
   Firma 0 nach einer der drei Strategien aus der Abnahme von Phase 3.

   Er weiß nur, was auch der Mensch im Spiel sieht: Preise aus Nachrichten,
   Angebot und Bedarf, Kurse und Firmenwerte. Er gibt nur Befehle. */
#ifndef EB_RECHNER_H
#define EB_RECHNER_H

#include "eb_welt.h"

typedef struct {
    const char *name;
    /* Schwerpunkt: So viel Prozent des Erlöses müssen bei jedem Zug mindestens
       aus Post und Passagieren oder aus Fracht kommen. 0 = gleich */
    int einwohner;
    int fracht;
    int zuege;     /* mehr eigene kauft er nicht */
    int jahre;     /* so schnell muss sich eine Ausgabe lohnen */
    int anleihen;  /* so viele nimmt er höchstens auf */
    int aktien;    /* 1 = kauft Aktien der Gegner und übernimmt sie */
    int telegraf;  /* 1 = baut Leitungen, wo sich mehrere Züge eine Strecke teilen */
    int aufgaben;  /* 1 = arbeitet im Szenario auf die offenen Aufgaben hin */
} rechner_art;

/* Einmal vor dem ersten Tick */
void rechner_beginnen(void);

/* Vor jedem Tick aufrufen. Ab ziel (Jahr) spart er auf den Zieltag. */
void rechner_zug(eb_welt *welt, const rechner_art *art, int ziel);

#endif
