/* Spieldaten: Waren, Betriebe, Loks und Kosten. Sie stehen in daten/spiel/
   und werden beim Build umgewandelt. Der Kern bekommt sie beim Start. */
#ifndef EB_SPIELDATEN_H
#define EB_SPIELDATEN_H

#include <stdint.h>

#include "eb_karte.h"

#define EB_MAX_WAREN 12
#define EB_MAX_BETRIEBSARTEN 12
#define EB_MAX_LOKARTEN 24
#define EB_MAX_EINGAENGE 2
#define EB_CHARAKTERE 3 /* so viele Gegner kann es geben */

/* Wie stark die Gegner sind */
#define EB_STUFE_SCHWER 0
#define EB_STUFE_MITTEL 1
#define EB_STUFE_LEICHT 2
#define EB_STUFEN 3

#define EB_KEIN_ENDE ((uint16_t)65535) /* Lok ohne letztes Baujahr */

typedef struct {
    uint16_t preis;      /* Taler je Wagenladung bei ausgeglichenem Vorrat */
    uint16_t wagenpreis; /* Taler */
    uint8_t verlust;     /* Prozent des Wertes je 10 Tage Fahrt */
    uint8_t gewicht;     /* Tonnen je beladenem Wagen */
    uint8_t erzeugt;     /* Wagenladungen je Monat und 10000 Einwohner */
    uint8_t verbraucht;  /* ebenso */
} eb_ware;

typedef struct {
    uint8_t ware;
    uint8_t menge; /* Wagenladungen je Monat, 0 = nicht benutzt */
} eb_posten;

typedef struct {
    eb_posten eingang[EB_MAX_EINGAENGE];
    eb_posten ausgang;
} eb_betriebsart;

typedef struct {
    uint16_t ab_jahr;
    uint16_t bis_jahr;    /* letztes Jahr, in dem man sie kaufen kann */
    uint16_t zugkraft;    /* Tonnen */
    uint16_t preis;       /* Taler */
    uint16_t unterhalt;   /* Taler je Jahr */
    uint8_t tempo;        /* km/h */
    uint8_t lebensdauer;  /* Jahre */
} eb_lokart;

#define EB_AKTIEN 100 /* je Firma */

/* Szenario, siehe eb_szenario.h */
#define EB_ETAPPEN 3
#define EB_MAX_AUFGABEN 12
#define EB_MAX_EREIGNISSE 24
#define EB_KEINE_VORGABE 255

#define EB_AUFGABE_VERBINDEN 0 /* Gleise zwischen den Städten von und nach */
#define EB_AUFGABE_STAEDTE 1   /* so viele Städte haben einen eigenen Bahnhof */
#define EB_AUFGABE_TELEGRAF 2  /* so viele melden ihre Preise per Leitung */
#define EB_AUFGABE_WERT 3      /* Firmenwert in Taler */
#define EB_AUFGABE_ERSTER 4    /* am Ende der Etappe die wertvollste Firma */
#define EB_AUFGABENARTEN 5

typedef struct {
    int32_t ziel; /* so viel ist nötig */
    uint8_t art;
    uint8_t etappe;
    uint8_t punkte;
    uint8_t von; /* Städte */
    uint8_t nach;
} eb_aufgabe;

/* Beginnt am 1. Januar, die Zeitung dieses Tages meldet es */
typedef struct {
    uint16_t jahr;
    uint16_t bis;       /* so lange gilt die Vorgabe für die Konjunktur */
    uint8_t konjunktur; /* dorthin bewegt sie sich, oder EB_KEINE_VORGABE */
    uint8_t stadt;      /* hier entsteht ein Betrieb, 255 = nirgends */
    uint8_t betrieb;
} eb_ereignis;

typedef struct {
    const eb_aufgabe *aufgaben; /* nach Etappen geordnet */
    const eb_ereignis *ereignisse;
    uint16_t ende[EB_ETAPPEN]; /* am 1. Januar dieser Jahre */
    uint8_t anzahl_aufgaben;
    uint8_t anzahl_ereignisse;
} eb_szenario;

/* Wie ein Computergegner entscheidet, siehe eb_gegner.c */
typedef struct {
    int32_t reserve;    /* Taler, die immer in der Kasse bleiben */
    int32_t tilgen_ab;  /* Taler, ab dann zahlt er Anleihen zurück */
    int32_t boerse_ab;  /* Taler, ab dann kauft er Aktien */
    uint8_t jahre;      /* in denen sich eine Ausgabe lohnen muss */
    uint8_t zins_bis;   /* Prozent, teurer leiht er nicht */
    uint8_t modern_ab;  /* Jahre, ab dann ersetzt er eine Lok durch eine bessere */
    uint8_t einwohner;  /* Prozent, so viel zählt für ihn der Erlös aus Post und Passagieren */
    uint8_t fracht;     /* ebenso für alles, was Betriebe herstellen */
    uint8_t eigene;     /* so viele eigene Aktien will er haben */
    uint8_t anteil;     /* so viele einer anderen Firma, über 50 = er übernimmt */
} eb_charakter;

/* Welche Aktien ein Gegner kauft. Eigene darf er immer. */
#define EB_AKTIEN_KEINE 0
#define EB_AKTIEN_GEGNER 1 /* nur die anderer Gegner, nie die des Spielers */
#define EB_AKTIEN_ALLE 2

/* Was eine Stufe den Gegnern vorgibt. Startkapital, Preise und alle Regeln
   sind auf jeder Stufe gleich. */
typedef struct {
    uint16_t beginn; /* Tage seit Spielbeginn, davor plant keiner */
    uint16_t pause;  /* Tage zwischen zwei Planungen */
    uint16_t zuege;  /* so viele darf jeder höchstens haben */
    uint16_t aktien; /* EB_AKTIEN_KEINE ... */
} eb_stufe;

typedef struct {
    int32_t startkapital;
    uint16_t startjahr;
    uint16_t endjahr;
    uint16_t zieljahr; /* am 1. Januar entscheidet der Firmenwert, wer gewinnt */
    uint16_t gleis[EB_GELAENDE_ARTEN]; /* Bau je Feld, nach Geländeart */
    uint16_t gleis_abriss;
    uint16_t gleis_unterhalt; /* je Feld und Jahr */
    uint16_t bahnhof;
    uint16_t bahnhof_unterhalt; /* je Jahr */
    uint16_t bahnhof_abriss;
    uint16_t ausweichstelle;
    uint16_t ausweichstelle_abriss;
    uint16_t tempo_massstab; /* 1/256 Feld je Tick und km/h */
    uint16_t steigung;       /* so viel Prozent schwerer wirkt die Last je Höhenstufe */
    uint16_t aufenthalt;     /* Tage je planmäßigem Halt */
    uint16_t zug_verkauf;    /* Prozent des Neupreises beim Verkauf */
    uint16_t leergewicht;    /* Prozent des Gewichts, die ein leerer Wagen wiegt */
    uint16_t einzugsgebiet;  /* Felder um eine Stadt, in denen ein Bahnhof sie bedient */
    uint16_t lager_monate;   /* so viele Monate Erzeugung passen ins Angebot */
    uint16_t fuhrwerke;      /* bringen ohne Bahn höchstens so viel Prozent des Bedarfs */
    uint16_t wachstum_ab;    /* Prozent Versorgung, ab denen eine Stadt wächst */
    uint16_t wachstum;       /* je Monat bei voller Versorgung, 1/10000 */
    uint16_t schrumpfen;     /* je Monat ohne Anbindung, 1/10000 */
    uint16_t entfernung;      /* Felder, bei denen es den vollen Preis gibt */
    uint16_t entfernung_max;  /* Prozent, mehr gibt es auch für weite Wege nicht */
    uint16_t alterung;        /* Prozent mehr Unterhalt am Ende der Lebensdauer */
    uint16_t alterung_danach; /* Prozent mehr für jedes weitere Jahr */
    uint16_t wagen_unterhalt; /* Taler je Wagen und Jahr */
    uint16_t schuldzins;      /* Prozent im Jahr bei negativer Kasse */
    uint16_t anleihe;         /* Taler je Anleihe */
    uint16_t anleihe_rahmen;  /* Prozent des Firmenwerts, die man leihen kann */
    uint16_t anleihe_zins;    /* Prozent im Jahr bei normaler Konjunktur */
    uint16_t anleihe_zinsstufe; /* so viel Prozent weniger je Stufe Konjunktur */
    uint16_t konjunktur_stufe;  /* Prozent höhere Preise je Stufe */
    uint16_t konjunktur_wechsel; /* so wahrscheinlich ändert sie sich im Jahr, Prozent */
    uint16_t konjunktur_umkehr;  /* so wahrscheinlich dreht der Trend vorzeitig, Prozent */
    uint16_t wert_strecke;       /* Prozent der Baukosten, die als Firmenwert zählen */
    uint16_t wert_ertrag;        /* so viele Jahresgewinne zählen als Firmenwert */
    uint16_t postkutsche;        /* Tage je Feld, die sie mit den Preisen unterwegs ist */
    uint16_t telegraf_ab;        /* Jahr, ab dem man Leitungen bauen kann */
    uint16_t leitung_gleis;      /* Bau je Feld entlang eigener Gleise */
    uint16_t leitung_feld;       /* Bau je Feld querfeldein */
    uint16_t telegraf_abstand;   /* näher als so viele Felder kommt kein Zug dem vorigen */
    uint16_t uebernahme;         /* Prozent der Baukosten für die Strecken einer Firma, die pleite ist */
    uint16_t aktien_jahr;        /* so viele Aktien einer Firma darf man im Jahr kaufen */
    uint16_t spesen;             /* Prozent auf jeden Kauf und Verkauf von Aktien */
    uint16_t dividende;          /* Prozent des Betriebsgewinns */
    uint8_t anzahl_waren;
    uint8_t anzahl_betriebsarten;
    uint8_t anzahl_lokarten;
    eb_ware waren[EB_MAX_WAREN];
    eb_betriebsart betriebsarten[EB_MAX_BETRIEBSARTEN];
    eb_lokart lokarten[EB_MAX_LOKARTEN];
    eb_charakter gegner[EB_CHARAKTERE];
    eb_stufe stufen[EB_STUFEN];
    const eb_startkarte *karte; /* NULL = Zufallskarte aus dem Startwert */
    const eb_szenario *szenario; /* NULL = nur freies Spiel */
} eb_spieldaten;

/* CRC32 über alle Werte. Zeigt, ob zwei Spiele dieselben Daten benutzen. */
uint32_t eb_spieldaten_kennung(const eb_spieldaten *daten);

/* 1 = Ein Spielstand mit diesem Regelstand und dieser Kennung lässt sich mit den
   Daten fortsetzen. Vor Regelstand 19 kosteten Signale mehr. kennung ist die
   Kennung der Daten, sie auszurechnen dauert auf dem 68000. */
uint8_t eb_spieldaten_passen(const eb_spieldaten *daten, uint32_t kennung, uint16_t regelstand,
                             uint32_t gespeichert);

#endif
