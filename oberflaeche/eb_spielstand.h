/* Spielstände auf den Plätzen der Ablage. Vor dem Stand des Kerns steht ein
   Vorspann, auf allen Plattformen gleich und Big Endian:

     4 Byte  "EBVS", 2 Byte Fassung, 2 Byte Regelstand, 4 Byte Kennung der Spieldaten
     4 Byte  laufende Nummer, 2 Byte Jahr, je 1 Byte Monat und Tag
     4 Byte  Kasse, je 1 Byte Anzahl der Züge, Mitte des Bildes x und y, Zoomstufe
     640 Byte wartende Aufträge der Züge
     4 Byte  CRC32 über den Vorspann

   So zeigt die Liste alles an, ohne ganze Spielstände zu lesen. */
#ifndef EB_SPIELSTAND_H
#define EB_SPIELSTAND_H

#include <stdint.h>

#include "eb_spiel.h"

/* So viele Plätze gibt es hier: ohne automatisches Speichern nur die von Hand */
uint8_t eb_spielstand_plaetze(const eb_spiel *s);

/* Liest die Übersicht aller Plätze nach s->plaetze */
void eb_spielstand_liste(eb_spiel *s);
/* Ebenso, auf langsamen Geräten aber nur beim ersten Mal */
void eb_spielstand_liste_kennen(eb_spiel *s);

/* Der neueste brauchbare Platz oder EB_KEIN_PLATZ */
uint8_t eb_spielstand_neuester(const eb_spiel *s);

/* Ergebnis EB_STAND_OK oder EB_STAND_SCHREIBFEHLER, dann bleibt der alte Stand */
uint8_t eb_spielstand_speichern(eb_spiel *s, uint8_t platz);

/* Ergebnis wie eb_stand_laden. welt_weg = 1: Die laufende Welt ist zerstört,
   weil erst beim zweiten Lesen ein Fehler auftrat. */
uint8_t eb_spielstand_laden(eb_spiel *s, uint8_t platz, uint8_t *welt_weg);

/* Leere Karte, die Firma ist gegründet, dazu so viele Computergegner dieser
   Stufe (EB_STUFE_...).
   Ergebnis 0 = geht nicht */
uint8_t eb_spielstand_neue_welt(eb_welt *welt, const eb_spieldaten *daten, uint8_t firma,
                                uint8_t gegner, uint8_t stufe);

/* Danach aufrufen: Die Firma spielt das Szenario. Ergebnis 0 = es gibt keines */
uint8_t eb_spielstand_szenario(eb_welt *welt, uint8_t firma);

/* Wählt den Platz, auf dem dieses Spiel automatisch gespeichert wird: ein
   leerer, sonst der älteste */
void eb_spielstand_auto_waehlen(eb_spiel *s);

/* Der jetzige Zustand gilt als gesichert */
void eb_spielstand_merken(eb_spiel *s);

/* Kann das laufende Spiel ohne Verlust verschwinden? Speichert dafür automatisch,
   wo das vorgesehen ist */
uint8_t eb_spielstand_sicher(eb_spiel *s);

/* Speichert automatisch, wenn sich seit dem letzten Mal etwas geändert hat.
   Ergebnis 0 = ging nicht */
uint8_t eb_spielstand_auto(eb_spiel *s);

#endif
