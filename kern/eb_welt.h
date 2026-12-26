/* Spielwelt: der vollständige Zustand eines Spiels. Er ändert sich nur durch
   eb_welt_tick und eb_welt_befehl. Gleicher Startwert und gleiche Befehle
   ergeben auf jeder Plattform denselben Zustand. */
#ifndef EB_WELT_H
#define EB_WELT_H

#include <stdint.h>

#include "eb_kalender.h"
#include "eb_karte.h"
#include "eb_netz.h"
#include "eb_spieldaten.h"
#include "eb_zufall.h"

#define EB_MAX_FIRMEN 4 /* Spieler und bis zu drei Gegner */
#define EB_KEINE_STADT 255
#define EB_MAX_ZUEGE 64
#define EB_MAX_WAGEN 8
#define EB_MAX_HALTE 6
#define EB_MAX_LISTE 8 /* das größere von beiden */

typedef struct {
    eb_ort ort;
    int32_t einwohner;
    int32_t wachstum_rest; /* Bruchteile eines Einwohners, 1/10000 */
    uint16_t betriebe;     /* ein Bit je Betriebsart */
    uint8_t versorgung;    /* Prozent, im letzten Monat */
    uint8_t ohne_zug;      /* Monate seit der letzten Ladung */
    /* Hundertstel Wagenladungen, siehe eb_stadt.h */
    uint16_t angebot[EB_MAX_WAREN];
    uint16_t vorrat[EB_MAX_WAREN];
    uint16_t bedarf[EB_MAX_WAREN]; /* je Monat */
    uint16_t preis[EB_MAX_WAREN];  /* Taler je Wagenladung */
} eb_stadt;

/* Preise einer Stadt an einem bestimmten Tag, siehe eb_nachricht.h */
typedef struct {
    uint16_t tag; /* seit Spielbeginn */
    uint16_t preis[EB_MAX_WAREN];
} eb_nachricht;

typedef struct {
    eb_nachricht nachricht;
    uint8_t unterwegs;
} eb_kutsche;

/* Posten im Jahresabschluss, Einnahmen positiv, Ausgaben negativ */
#define EB_POSTEN_ERLOES 0
#define EB_POSTEN_BAU 1       /* Gleise, Bahnhöfe, Ausweichstellen, Abriss */
#define EB_POSTEN_FAHRZEUGE 2 /* Kauf und Verkauf von Loks und Wagen */
#define EB_POSTEN_STRECKE 3   /* Unterhalt von Gleisen und Bahnhöfen */
#define EB_POSTEN_ZUEGE 4     /* Unterhalt von Loks und Wagen */
#define EB_POSTEN_ZINSEN 5    /* auf Schulden und Anleihen */
#define EB_POSTEN_ANLEIHEN 6  /* geliehen und zurückgezahlt, kein Gewinn */
#define EB_POSTEN_AKTIEN 7    /* gekauft, verkauft und Übernahmen, kein Gewinn */
#define EB_POSTEN_DIVIDENDEN 8 /* gezahlt und bekommen */
#define EB_POSTEN 9           /* Anzahl */

/* So viele Jahresabschlüsse in Folge mit Schulden, dann ist die Firma pleite.
   Sie bleibt es und kann nichts mehr befehlen. */
#define EB_PLEITE_JAHRE 2

/* Konjunktur: 0 = Krise, 1 = Flaute, 2 = normal, 3 = Aufschwung,
   4 = Hochkonjunktur, siehe eb_bank.h */
#define EB_KONJUNKTUR_NORMAL 2
#define EB_KONJUNKTUR_STUFEN 5

#define EB_MAX_ANLEIHEN 20 /* je Firma */

typedef struct {
    int32_t kasse;   /* Taler, kann negativ sein */
    int32_t dieses_jahr[EB_POSTEN];
    int32_t letztes_jahr[EB_POSTEN];
    int32_t wert_neujahr; /* Firmenwert am letzten 1. Januar */
    int32_t kurs;         /* Taler je Aktie, siehe eb_boerse.h */
    uint32_t gleise; /* Anzahl der eigenen Gleisstücke */
    uint8_t aktiv;   /* 0 = noch nicht gegründet */
    uint8_t computer; /* Charakter + 1, wenn der Computer sie lenkt, sonst 0 */
    uint8_t minusjahre; /* Abschlüsse mit Schulden in Folge, bis EB_PLEITE_JAHRE */
    uint8_t anzahl_anleihen;
    uint8_t anleihen[EB_MAX_ANLEIHEN]; /* Zins in Prozent, die älteste zuerst */
    uint8_t uebernommen; /* Nummer + 1 der Firma, die sie übernommen hat, sonst 0 */
    uint8_t aktien[EB_MAX_FIRMEN];  /* so viele ihrer Aktien hat Firma k */
    uint8_t gekauft[EB_MAX_FIRMEN]; /* so viele davon kaufte k in diesem Jahr */
    uint8_t platz; /* Rang am 1. Januar des Zieljahrs, davor 0, siehe eb_rang.h */
} eb_firma;

/* Zustand einer Aufgabe im Szenario */
#define EB_AUFGABE_OFFEN 0
#define EB_AUFGABE_ERLEDIGT 1
#define EB_AUFGABE_VERPASST 2

/* So viele Jahre merkt sich das Spiel den Firmenwert, siehe eb_rang.h */
#define EB_MAX_VERLAUF 80

typedef struct {
    uint16_t feld;
    uint8_t besitzer; /* Firmennummer + 1, 0 = Platz ist frei */
    uint8_t stadt;    /* Stadt im Einzugsgebiet oder EB_KEINE_STADT */
} eb_bahnhof;

#define EB_WAGEN_LISTEN 64 /* Zweierpotenz */

/* Zustand eines Zuges */
#define EB_ZUG_STEHT 0    /* hat keinen Fahrplan */
#define EB_ZUG_HAELT 1    /* planmäßiger Halt im Bahnhof */
#define EB_ZUG_WARTET 2   /* Strecke ist belegt */
#define EB_ZUG_FAEHRT 3
#define EB_ZUG_OHNE_WEG 4 /* kein Gleis zum nächsten Halt */

typedef struct {
    int32_t einnahmen;      /* Taler, im laufenden Jahr */
    int32_t kosten;         /* Unterhalt im laufenden Jahr, positiv */
    int32_t gewinn_vorjahr;
    uint16_t feld;          /* hier ist er oder hier kommt er her */
    uint16_t naechstes;     /* dorthin fährt er gerade */
    uint16_t bis;           /* bis zu diesem Halteplatz ist der Weg belegt */
    uint16_t weg;           /* zurückgelegt auf dem Gleisstück, 1/256 Feld */
    uint16_t laenge;        /* Länge des Gleisstücks, 1/256 Feld */
    uint16_t schritt;       /* Weg je Tick auf diesem Stück */
    uint16_t schritt_eben;  /* Weg je Tick in der Ebene */
    uint16_t schritt_stufe; /* Weg je Tick eine Höhenstufe aufwärts */
    uint16_t last;          /* Tonnen */
    uint16_t warten;        /* Ticks bis zur Abfahrt */
    uint16_t kaufjahr;
    uint8_t besitzer; /* Firmennummer + 1, 0 = Platz ist frei */
    uint8_t lokart;
    uint8_t zustand;
    uint8_t richtung;
    /* Zugfolge auf Strecken mit Telegraf, siehe eb_zugfolge.h: Zugnummer + 1 im
       selben Abschnitt, 0 = keiner */
    uint8_t vorn;
    uint8_t hinten;
    uint16_t abstand; /* Felder bis zu dem, der vorn fährt */
    uint8_t belegt; /* 1 = feld ist von ihm belegt, 0 = Halteplatz */
    uint8_t halt;   /* Stelle im Fahrplan, die er anfährt */
    uint8_t anzahl_halte;
    uint8_t anzahl_wagen;
    uint8_t halte[EB_MAX_HALTE]; /* Bahnhofsnummern */
    uint8_t wagen[EB_MAX_WAGEN]; /* Ware je Wagen */
    uint8_t ladung[EB_MAX_WAGEN]; /* 0 bis 100 Hundertstel */
    uint8_t herkunft[EB_MAX_WAGEN]; /* Stadt, in der geladen wurde */
    uint16_t ladetag[EB_MAX_WAGEN]; /* Tag seit Spielbeginn */
    eb_nachricht nachricht;  /* Preise der Stadt, aus der er kommt */
    uint8_t nachricht_stadt; /* EB_KEINE_STADT = keine Nachricht an Bord */
    /* An der Weiche einer Ausweichstelle ist erst die Lok, die Wagen hängen noch
       auf dem Gleis davor: so viele Felder weit, 0 = der ganze Zug ist durch */
    uint8_t schwanz;
    uint8_t weiche_her; /* in dieser Richtung liegt das Gleis davor */
    uint16_t weiche;    /* Feld der Weiche */
    /* Hier steht oder dort hält er als Nächstes, nur ein Tipp für eb_zug.c und
       nicht gespeichert. Ob er noch stimmt, zeigt das Netz. */
    uint16_t knoten;
} eb_zug;

/* Ein Feld, das sich zwei Firmen teilen, siehe eb_kreuzung.h */
#define EB_MAX_KREUZUNGEN 128
typedef struct {
    uint16_t feld;
    uint8_t firma[2]; /* Firmennummer + 1 */
    uint8_t gleise[2]; /* je Richtung ein Bit, 0 oder eine gerade Linie */
    uint8_t leitung[2];
} eb_kreuzung;

/* Wegsuche der Gegner, siehe eb_wegsuche.h */
#define EB_SUCHFENSTER 64
#define EB_SUCHE_RAND 6 /* so viele Felder bleiben um Start und Ziel mindestens frei */
#define EB_SUCHE_OFFEN 1024 /* Einträge im Haufen */

/* Zustand der Suche */
#define EB_SUCHE_LAEUFT 0
#define EB_SUCHE_FERTIG 1
#define EB_SUCHE_OHNE_WEG 2 /* kein Weg im Fenster */

typedef struct {
    uint16_t ecke;   /* Feld links oben im Fenster */
    uint16_t start;  /* Stellen im Fenster: y * 64 + x */
    uint16_t ziel;
    uint16_t start_x;
    uint16_t start_y;
    uint16_t anzahl; /* Einträge im Haufen */
    uint8_t firma;
    uint8_t zustand;
    /* Kosten eines Gleisstücks je Geländepaar, erst gerade, dann schräg.
       Aus den Spieldaten abgeleitet */
    uint16_t kosten[2][8][8];
    /* Schätzung: so viel kosten i Felder Ebene gerade, und so viel kommt für
       jedes schräge dazu. Erspart dem 68000 das Multiplizieren */
    uint16_t gerade[EB_SUCHFENSTER];
    uint16_t zuschlag[EB_SUCHFENSTER];
    /* Haufen, der kleinste Eintrag oben: geschätzte Gesamtkosten in den oberen
       16 Bit, dann Richtung zum Ziel (3 Bit ab Bit 12) und Stelle */
    uint32_t offen[EB_SUCHE_OFFEN];
    uint8_t feld[EB_SUCHFENSTER * EB_SUCHFENSTER]; /* Richtung + 1, 0 = offen */
} eb_wegsuche;

/* Woran die Computergegner gerade arbeiten, siehe eb_gegner.c. Eine Planung
   für alle, sie kommen nacheinander an die Reihe. */
typedef struct {
    uint8_t firma;     /* die gerade plant */
    uint8_t schritt;
    uint8_t urteil;    /* Was geschieht mit dem Zug? */
    uint8_t kaufen;    /* 1 = der bewertete Zug wird gekauft, 0 = nur verglichen */
    uint8_t neues_netz; /* 1 = Die Strecke darf irgendwo beginnen */
    uint8_t zug;       /* Zug, der angesehen wird */
    uint8_t zuege;     /* so viele eigene hat er schon gezählt */
    uint8_t lok;       /* die beste im Angebot */
    uint8_t a;         /* Städte, die gerade bewertet werden */
    uint8_t b;
    uint8_t von;       /* bisher bestes Paar oder EB_KEINE_STADT */
    uint8_t nach;
    uint8_t anzahl_wagen;
    uint8_t wagen[EB_MAX_WAGEN];
    uint8_t bahnhof[EB_MAX_STAEDTE]; /* eigener in dieser Stadt, EB_MAX_BAHNHOEFE = keiner */
    int32_t verfuegbar; /* Taler, mit Anleihen */
    int32_t bester;     /* Vorteil des besten Paars, Taler im Jahr */
    uint16_t seit;      /* Tag, an dem die letzte Planung zu Ende war */
    uint16_t warten;    /* Ticks, bis er aufgibt */
    uint16_t tage;      /* Fahrzeit zwischen a und b */
    uint16_t start;     /* Felder am Anfang und Ende der neuen Strecke */
    uint16_t ziel;
    uint16_t wert[2][EB_MAX_WAREN];  /* Erlös je vollem Wagen, hin und zurück */
    uint16_t menge[2][EB_MAX_WAREN]; /* Hundertstel Wagen je Rundfahrt */
    uint8_t sackgasse[EB_MAX_FIRMEN]; /* 1 = Am eigenen Netz lohnte sich zuletzt nichts */
    uint16_t meiden[EB_MAX_FIRMEN][EB_MAX_STAEDTE]; /* vor diesem Jahr nicht noch einmal */
} eb_planung;

/* Was der letzte Bauauftrag verändert hat, für "Rückgängig". Gilt nur im selben
   Tick und gehört deshalb weder in die Prüfsumme noch in den Spielstand:
   Nach dem Laden lässt sich nichts mehr zurücknehmen. */
#define EB_RUECK_FELDER 260
typedef struct {
    uint32_t tick;
    int32_t kasse;
    int32_t posten; /* EB_POSTEN_BAU im laufenden Jahr */
    uint32_t gleise;
    uint16_t anzahl;     /* gemerkte Felder */
    uint8_t firma;       /* Firmennummer + 1, 0 = nichts zurückzunehmen */
    uint8_t bahnhof;     /* geänderter Bahnhof, EB_MAX_BAHNHOEFE = keiner */
    eb_bahnhof bahnhof_vorher;
    uint16_t feld[EB_RUECK_FELDER];
    uint8_t gelaende[EB_RUECK_FELDER];
    uint8_t gleis[EB_RUECK_FELDER];
    uint8_t besitz[EB_RUECK_FELDER];
    uint8_t leitung[EB_RUECK_FELDER];
    uint8_t anzahl_kreuzungen;
    eb_kreuzung kreuzungen[EB_MAX_KREUZUNGEN];
} eb_rueck;

/* Arbeitsspeicher für eb_telegraf_verbinden, ohne Bedeutung für das Spiel */
#define EB_MAX_DRAEHTE 128
typedef struct {
    uint8_t staedte[EB_MAX_STAEDTE / 8]; /* je Stadt ein Bit */
    uint8_t firma;                       /* Firmennummer + 1, 0 = Platz ist frei */
    uint8_t bahnhof;                     /* Stadt des ersten Bahnhofs */
    uint8_t mehrere;                     /* 1 = Bahnhöfe in verschiedenen Städten */
    uint8_t zeile;                       /* hier zuletzt gesehen */
} eb_draht;

typedef struct {
    /* Draht + 1 je Feld, für Kreuzungen zwei übereinander */
    uint8_t zeile[2][2][EB_KARTE_BREITE];
    uint8_t benutzt[2];                /* 1 = nicht alles 0 */
    eb_draht draht[EB_MAX_DRAEHTE];
} eb_drahtplan;

typedef struct {
    const eb_spieldaten *daten; /* nicht Teil der Prüfsumme, dafür die Kennung */
    uint32_t daten_kennung;
    uint32_t tick; /* seit Spielbeginn */
    eb_datum datum;
    eb_zufall zufall;
    uint8_t konjunktur; /* 0 bis EB_KONJUNKTUR_STUFEN - 1 */
    uint8_t aufwaerts;  /* 1 = Trend nach oben */
    uint16_t anzahl_staedte;
    eb_stadt staedte[EB_MAX_STAEDTE];
    eb_firma firmen[EB_MAX_FIRMEN];
    eb_bahnhof bahnhoefe[EB_MAX_BAHNHOEFE];
    eb_zug zuege[EB_MAX_ZUEGE];
    eb_nachricht bekannt[EB_MAX_FIRMEN][EB_MAX_STAEDTE]; /* was die Firma weiß */
    eb_kutsche kutsche[EB_MAX_FIRMEN][EB_MAX_STAEDTE];
    /* Tag seit Spielbeginn. Für sich, damit der 68000 sie schnell durchsieht. */
    uint16_t ankunft[EB_MAX_FIRMEN][EB_MAX_STAEDTE];
    uint8_t am_draht[EB_MAX_FIRMEN][EB_MAX_STAEDTE]; /* 1 = Preise sind aktuell */
    uint8_t anzahl_kreuzungen;
    eb_kreuzung kreuzungen[EB_MAX_KREUZUNGEN]; /* siehe eb_kreuzung.h */
    eb_planung planung;
    /* Nur während einer Suche Teil der Prüfsumme und des Spielstands */
    eb_wegsuche suche;
    eb_karte karte;
    /* Preise der Waren bei dieser Konjunktur, aus ihr abgeleitet, siehe
       eb_bank_grundpreise. Nicht Teil der Prüfsumme. */
    uint16_t grundpreis[EB_MAX_WAREN];
    /* Fahrzeit der Postkutsche aus jeder Stadt, 0 = kein Bahnhof. Aus den
       Bahnhöfen abgeleitet, siehe eb_nachricht_wege. Nicht in der Prüfsumme. */
    uint16_t kutsche_tage[EB_MAX_FIRMEN][EB_MAX_STAEDTE];
    uint8_t kutschen_neu[EB_MAX_FIRMEN]; /* 1 = seitdem noch nicht losgeschickt */
    eb_netz netz; /* aus der Karte abgeleitet, nicht Teil der Prüfsumme */
    eb_rueck rueck;
    eb_drahtplan drahtplan;
    /* Abgeleitet: 1 = Stadt hängt an einer Leitung. Gilt ab dem nächsten Tag. */
    uint8_t draht_plan[EB_MAX_FIRMEN][EB_MAX_STAEDTE];
    /* Firmenwert an jedem 1. Januar seit Spielbeginn, in 1000 Talern. Steht am
       Ende, weil der 68000 die vorderen 32 KB schneller erreicht: Weiter vorn
       kostete es 0,15 ms je Tick. */
    int16_t verlauf[EB_MAX_FIRMEN][EB_MAX_VERLAUF];
    /* Siehe eb_szenario.h */
    uint8_t szenario; /* Nummer + 1 der Firma, die es spielt, 0 = freies Spiel */
    uint8_t aufgaben[EB_MAX_AUFGABEN]; /* EB_AUFGABE_OFFEN ... */
    uint8_t stufe[EB_MAX_FIRMEN]; /* EB_STUFE_..., für Computergegner */
    /* 1 = Leitungen oder Bahnhöfe sind geändert, draht_plan noch nicht. Der nächste
       Tick holt das nach. Abgeleitet, nicht Teil der Prüfsumme. */
    uint8_t draht_alt;
    /* Züge mit schwanz, je Weiche in kurzen Listen, siehe eb_zug.c. Zugnummer + 1,
       0 = Ende. Abgeleitet, steht nicht im Spielstand. */
    uint8_t wagen_liste[EB_WAGEN_LISTEN];
    uint8_t wagen_weiter[EB_MAX_ZUEGE];
} eb_welt;

/* Befehlsarten */
/* Firma gründen, sie erhält das Startkapital. wert = Charakter + 1: Der Computer
   lenkt sie, nummer = wie stark er ist (EB_STUFE_...) */
#define EB_BEFEHL_GRUENDEN 1
/* Gleis ab x, y in die Richtung, laenge Gleisstücke. Mit nummer = 1 gehören
   Bau und Abriss von Gleis zum vorigen Befehl und werden mit ihm zusammen
   zurückgenommen. */
#define EB_BEFEHL_GLEIS 2
#define EB_BEFEHL_GLEIS_ABRISS 3   /* ebenso, Lücken sind erlaubt */
#define EB_BEFEHL_BAHNHOF 4        /* auf x, y */
#define EB_BEFEHL_BAHNHOF_ABRISS 5 /* auf x, y */
/* Signale für die Ausweichstelle, deren Weiche auf x, y liegt, siehe eb_ausweiche.h.
   Fehlt das am anderen Ende, kommt es gleich dazu */
#define EB_BEFEHL_AUSWEICHE 6
#define EB_BEFEHL_AUSWEICHE_ABRISS 7 /* nur das Signal auf x, y */
#define EB_BEFEHL_ZUG_KAUFEN 8    /* im Bahnhof auf x, y, wert = Lokart */
#define EB_BEFEHL_ZUG_WAGEN 9     /* nummer = Zug, liste = Ware je Wagen */
#define EB_BEFEHL_ZUG_FAHRPLAN 10 /* nummer = Zug, liste = Bahnhofsnummern */
#define EB_BEFEHL_ZUG_VERKAUFEN 11
#define EB_BEFEHL_RUECKGAENGIG 12 /* letzten Bauauftrag aus demselben Tick zurücknehmen */
#define EB_BEFEHL_ANLEIHE 13         /* eine Anleihe zum jetzigen Zins ausgeben */
#define EB_BEFEHL_ANLEIHE_ZURUECK 14 /* nummer = Stelle in der Liste der Firma */
/* Telegrafenleitung auf dem Feld x, y und laenge weiteren in die Richtung.
   nummer = 1 wie beim Gleis: Das erste Feld gehört schon zum vorigen Befehl. */
#define EB_BEFEHL_LEITUNG 15
#define EB_BEFEHL_LEITUNG_ABRISS 16
/* nummer = Firma: übernimmt sie mit der Mehrheit der Aktien. Ist sie pleite,
   kauft der Befehl alle ihre Strecken */
#define EB_BEFEHL_UEBERNEHMEN 17
#define EB_BEFEHL_AKTIEN_KAUFEN 18 /* nummer = Firma, anzahl = Aktien */
#define EB_BEFEHL_AKTIEN_VERKAUFEN 19
#define EB_BEFEHL_SZENARIO 20 /* nur im ersten Tick: Diese Firma spielt das Szenario */

typedef struct {
    uint32_t tick; /* gilt nur genau in diesem Tick */
    uint8_t firma; /* wer den Befehl gibt */
    uint8_t art;
    uint8_t x;
    uint8_t y;
    uint8_t richtung; /* 0 = Norden, im Uhrzeigersinn bis 7 */
    uint8_t laenge;
    uint8_t nummer;
    uint8_t wert;
    uint8_t anzahl; /* Einträge in liste */
    uint8_t liste[EB_MAX_LISTE];
} eb_befehl;

/* Ergebnis eines Befehls. Alles außer EB_OK heißt: abgelehnt, nichts geändert. */
#define EB_OK 0
#define EB_FALSCHER_TICK 1
#define EB_FALSCHE_FIRMA 2 /* Nummer ungültig oder Firma nicht gegründet */
#define EB_UNBEKANNTER_BEFEHL 3
#define EB_SCHON_GEGRUENDET 4
#define EB_FALSCHER_WERT 5 /* Richtung oder Länge ungültig */
#define EB_AUSSERHALB 6    /* reicht über den Kartenrand */
#define EB_FREMDER_BESITZ 7
#define EB_GLEIS_KREUZT 8 /* zwei schräge Gleise würden sich kreuzen */
#define EB_ZU_WENIG_GELD 9
#define EB_NICHTS_ZU_TUN 10 /* schon gebaut oder nichts zum Abreißen da */
#define EB_KEIN_GLEIS 11    /* Bahnhof braucht eigenes Gleis */
#define EB_BAHNHOF_IM_WEG 12
#define EB_ZU_VIELE_BAHNHOEFE 13
#define EB_ZUG_IM_WEG 14       /* Strecke oder Halteplatz ist in Benutzung */
#define EB_ZU_DICHT 15         /* zwei Halteplätze direkt nebeneinander */
#define EB_NETZ_VOLL 16        /* zu viele Weichen und Halteplätze */
#define EB_IM_FAHRPLAN 17      /* ein Zug fährt den Bahnhof an */
#define EB_KEIN_BAHNHOF 18
#define EB_KEIN_ZUG 19         /* Nummer ungültig oder fremder Zug */
#define EB_ZU_VIELE_ZUEGE 20
#define EB_NICHT_IM_ANGEBOT 21 /* Lok gibt es in diesem Jahr nicht */
#define EB_ZUG_UNTERWEGS 22    /* geht nur im Bahnhof */
#define EB_FALSCHER_FAHRPLAN 23
#define EB_PLEITE 24
#define EB_KEIN_KREDIT 25   /* der Firmenwert reicht nicht für noch eine Anleihe */
#define EB_KEINE_ANLEIHE 26 /* Nummer ungültig */
#define EB_NOCH_NICHT 27    /* Telegrafen gibt es erst später */
#define EB_NUR_QUER 28      /* Fremdes nur gerade und auf freier Strecke kreuzen */
#define EB_ZU_VIELE_KREUZUNGEN 29
#define EB_KEINE_AKTIEN 30   /* so viele sind nicht frei oder nicht da */
#define EB_JAHRESGRENZE 31   /* mehr darf man in diesem Jahr nicht kaufen */
#define EB_EIGENE_GENUG 32   /* höchstens die Hälfte der eigenen */
#define EB_KEINE_MEHRHEIT 33 /* Übernahme erst mit mehr als der Hälfte */
#define EB_KEIN_NEBENGLEIS 34 /* Signal ohne zweites Gleis daneben */
#define EB_ERGEBNISSE 35 /* Anzahl der Ergebnisse */

/* Benötigte Größe des Speicherblocks in Byte */
uint32_t eb_welt_groesse(void);

/* Legt die Welt im übergebenen Speicherblock an, Beginn am 1. Januar
   des Startjahrs. Die Spieldaten müssen erhalten bleiben.
   Ergebnis 0 (NULL), wenn Daten oder Block fehlen, der Block zu klein ist oder nicht passend
   ausgerichtet ist (68000: gerade Adresse). */
eb_welt *eb_welt_anlegen(void *speicher, uint32_t groesse, uint32_t startwert,
                         const eb_spieldaten *daten);

/* Führt einen Befehl aus. Ergebnis EB_OK oder der Grund der Ablehnung. */
uint8_t eb_welt_befehl(eb_welt *welt, const eb_befehl *befehl);

/* Kostenvorschau: dieselbe Prüfung, ohne etwas zu ändern. kosten in Taler,
   auch bei EB_ZU_WENIG_GELD, bei anderen Ablehnungen 0. */
uint8_t eb_welt_vorschau(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);

/* Nummer des Bahnhofs auf einem Feld, EB_MAX_BAHNHOEFE = keiner */
uint8_t eb_welt_bahnhof(const eb_welt *welt, uint16_t feld);

/* Tag seit Spielbeginn. Nach 182 Jahren beginnt die Zählung von vorn, der
   Abstand zweier Tage stimmt trotzdem. */
uint16_t eb_welt_heute(const eb_welt *welt);

/* Rechnet einen Tick weiter */
void eb_welt_tick(eb_welt *welt);

/* CRC32 über alle Felder in fester Reihenfolge, siehe eb_stand.c */
uint32_t eb_welt_pruefsumme(const eb_welt *welt);

#endif
