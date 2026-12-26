/* Karte: 256 x 192 Felder, 3 Byte je Feld in drei getrennten Ebenen, dazu ein
   Bit für Telegrafenleitungen. */
#ifndef EB_KARTE_H
#define EB_KARTE_H

#include <stdint.h>

#include "eb_zufall.h"

#define EB_KARTE_BREITE 256
#define EB_KARTE_HOEHE 192
#define EB_KARTE_FELDER 49152U
#define EB_MAX_STAEDTE 40
#define EB_LEITUNG_BYTES 6144 /* EB_KARTE_FELDER / 8 */

/* Geländeart: Bit 0 bis 2 der Geländeebene */
#define EB_EBENE 0
#define EB_WALD 1
#define EB_HUEGEL 2
#define EB_BERG 3
#define EB_FLUSS 4
#define EB_STADT 5
#define EB_GELAENDE_ARTEN 6

typedef struct {
    uint8_t gelaende[EB_KARTE_FELDER]; /* Bit 0-2 Art, Bit 3 Ausweichstelle, Bit 4-7 Höhe */
    uint8_t gleise[EB_KARTE_FELDER];   /* je Richtung ein Bit, 0 = Norden, im Uhrzeigersinn */
    /* Bit 0-2 Firma + 1, 0 oder EB_KREUZUNG, Bit 4 Bahnhof, Bit 3 von einem Zug belegt,
       dann Bit 5-7 die Richtung, in der er das Feld verlässt */
    uint8_t besitz[EB_KARTE_FELDER];
    uint8_t leitung[EB_LEITUNG_BYTES]; /* je Feld ein Bit, das niedrigste liegt links */
} eb_karte;

typedef struct {
    uint8_t x;
    uint8_t y;
} eb_ort;

/* Feldnummer, zeilenweise ab links oben. y muss kleiner als EB_KARTE_HOEHE sein. */
uint16_t eb_karte_feld(uint8_t x, uint8_t y);
/* Nachbarfeld in einer Richtung: 0 = Norden, dann im Uhrzeigersinn, ungerade
   Richtungen sind schräg. Am Kartenrand EB_KEIN_FELD. */
#define EB_KEIN_FELD ((uint16_t)65535)
uint16_t eb_karte_nachbar(uint16_t feld, uint8_t richtung);

/* Besitzer: Firmennummer + 1, 0 = niemand, EB_KREUZUNG = zwei Firmen, siehe
   eb_kreuzung.h */
#define EB_KREUZUNG 5
uint8_t eb_karte_besitzer(const eb_karte *karte, uint16_t feld);
void eb_karte_besitzer_setzen(eb_karte *karte, uint16_t feld, uint8_t besitzer);
void eb_karte_bahnhof_setzen(eb_karte *karte, uint16_t feld, uint8_t vorhanden);
void eb_karte_ausweichstelle_setzen(eb_karte *karte, uint16_t feld, uint8_t vorhanden);

uint8_t eb_karte_leitung(const eb_karte *karte, uint16_t feld); /* 1 = Telegrafenleitung */
void eb_karte_leitung_setzen(eb_karte *karte, uint16_t feld, uint8_t vorhanden);

/* Bits der Besitzebene und der Geländeebene */
#define EB_BIT_BESITZER 7
#define EB_BIT_BELEGT 8
#define EB_BIT_BAHNHOF 16
#define EB_BIT_AUSWEICHSTELLE 8

/* Die folgenden Zugriffe stehen hier, weil Züge sie für jedes Feld brauchen
   und ein Funktionsaufruf auf dem 68000 dafür zu lange dauert. */

/* Bahnhof oder Ausweichstelle */
static inline uint8_t eb_karte_halteplatz(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)((karte->besitz[feld] & EB_BIT_BAHNHOF) != 0
                     || (karte->gelaende[feld] & EB_BIT_AUSWEICHSTELLE) != 0);
}

static inline uint8_t eb_karte_bahnhof(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)((karte->besitz[feld] & EB_BIT_BAHNHOF) != 0);
}

static inline uint8_t eb_karte_ausweichstelle(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)((karte->gelaende[feld] & EB_BIT_AUSWEICHSTELLE) != 0);
}

/* Belegung durch einen fahrenden Zug */
static inline uint8_t eb_karte_belegt(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)((karte->besitz[feld] & EB_BIT_BELEGT) != 0);
}

static inline uint8_t eb_karte_wegrichtung(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)(karte->besitz[feld] >> 5);
}

static inline void eb_karte_belegen(eb_karte *karte, uint16_t feld, uint8_t richtung)
{
    karte->besitz[feld] =
        (uint8_t)((karte->besitz[feld] & (EB_BIT_BESITZER | EB_BIT_BAHNHOF)) | EB_BIT_BELEGT
                  | (richtung << 5));
}

static inline void eb_karte_freigeben(eb_karte *karte, uint16_t feld)
{
    karte->besitz[feld] =
        (uint8_t)(karte->besitz[feld] & (EB_BIT_BESITZER | EB_BIT_BAHNHOF));
}

uint8_t eb_karte_art(const eb_karte *karte, uint16_t feld);
uint8_t eb_karte_hoehe(const eb_karte *karte, uint16_t feld);

/* Eine fertige Karte aus daten/karte. Das Gelände ist gepackt: je Eintrag ein
   Byte wie in der Geländeebene. Ist darin Bit 3 gesetzt, nennt das nächste
   Byte, wie oft das Feld danach noch folgt. */
#define EB_BIT_WIEDERHOLUNG 8

typedef struct {
    eb_ort ort;
    uint16_t betriebe; /* ein Bit je Betriebsart */
    int32_t einwohner;
} eb_startstadt;

typedef struct {
    const uint8_t *gelaende;
    const eb_startstadt *staedte;
    uint32_t kennung; /* eb_startkarte_kennung, fertig berechnet: auf dem 68000 dauert das */
    uint16_t groesse; /* Bytes in gelaende */
    uint16_t anzahl_staedte;
} eb_startkarte;

uint32_t eb_startkarte_kennung(const eb_startkarte *vorlage);

/* Übernimmt eine fertige Karte. Ergebnis 0 = sie ist fehlerhaft. */
uint8_t eb_karte_laden(eb_karte *karte, const eb_startkarte *vorlage);

/* Erzeugt eine Testkarte. Schreibt bis zu EB_MAX_STAEDTE Orte nach staedte
   und gibt ihre Anzahl zurück. */
uint16_t eb_karte_erzeugen(eb_karte *karte, eb_zufall *z, eb_ort *staedte);

#endif
