/* Das laufende Spiel aus Sicht des Spielers: Zeit, Geschwindigkeit, Maus und
   Tasten, dazu die Orte der Züge für flüssige Bewegung. Gemeinsam für alle
   Plattformen. Ändert die Spielwelt nur mit eb_welt_tick und Befehlen. */
#ifndef EB_SPIEL_H
#define EB_SPIEL_H

#include <stdint.h>

#include "eb_ablage.h"
#include "eb_ansicht.h"
#include "eb_auslastung.h"
#include "eb_bauplan.h"
#include "eb_welt.h"

#define EB_TEMPO_PAUSE 0
#define EB_TEMPO_HOECHSTES 3 /* 1 = 10, 2 = 20, 3 = 40 Ticks pro Sekunde */

/* Tasten, von der Plattform übersetzt */
#define EB_TASTE_PAUSE 1
#define EB_TASTE_TEMPO_1 2 /* 3 und 4 sind Tempo 2 und 3 */
#define EB_TASTE_NAEHER 5
#define EB_TASTE_WEITER 6
#define EB_TASTE_SPRACHE 7
#define EB_TASTE_WERKZEUG 8 /* bis 13, in der Reihenfolge von EB_WERKZEUG_... */
#define EB_TASTE_RUECKGAENGIG 14
#define EB_TASTE_ABBRECHEN 15
#define EB_TASTE_ZUEGE 16
#define EB_TASTE_SPEICHERN 17
#define EB_TASTE_ZEITUNG 18
#define EB_TASTE_OVERLAY 19
#define EB_TASTE_WARE 20 /* nächste Ware im Overlay */
#define EB_TASTE_BANK 21
#define EB_TASTE_BOERSE 22
#define EB_TASTE_RANG 23
#define EB_TASTE_AUFGABEN 24
#define EB_TASTE_TON 25 /* aus und wieder an */

/* Knöpfe in der oberen Leiste, von links nach rechts */
#define EB_KNOPF_PAUSE 0 /* 1 bis 3 sind die Geschwindigkeiten */
#define EB_KNOPF_WEITER 4
#define EB_KNOPF_NAEHER 5
#define EB_KNOPF_SPRACHE 6
#define EB_KNOEPFE 7
#define EB_KNOPF_BREITE 14
#define EB_KEIN_KNOPF 255
/* Links davon steht das Datum, dazwischen die Kasse */
#define EB_KASSE_LINKS 104
#define EB_KASSE_RECHTS 206

/* Bauleiste am linken Rand der Karte: Werkzeuge, darunter Rückgängig, Züge,
   Bank, Overlays und Menü */
#define EB_BAUKNOPF_RUECK EB_WERKZEUGE
#define EB_BAUKNOPF_ZUEGE (EB_WERKZEUGE + 1)
#define EB_BAUKNOPF_BANK (EB_WERKZEUGE + 2)
#define EB_BAUKNOPF_OVERLAY (EB_WERKZEUGE + 3)
#define EB_BAUKNOPF_MENUE (EB_WERKZEUGE + 4)
#define EB_BAUKNOEPFE (EB_WERKZEUGE + 5)
#define EB_BAUKNOPF_BREITE 17
#define EB_BAUKNOPF_HOEHE 15

#define EB_FENSTER_KEINES 0
#define EB_FENSTER_STADT 1
#define EB_FENSTER_BAHNHOF 2
#define EB_FENSTER_BANK 3  /* eb_bankfenster.c */
#define EB_FENSTER_BOERSE 4 /* eb_boersenfenster.c */
#define EB_FENSTER_RANG 5   /* eb_rangfenster.c */
#define EB_FENSTER_AUFGABEN 6 /* eb_aufgabenfenster.c */
#define EB_FENSTER_ZUEGE 7 /* ab hier: eb_zugfenster.c */
#define EB_FENSTER_STRECKEN 8
#define EB_FENSTER_KAUF 9
#define EB_FENSTER_ZUG 10
#define EB_FENSTER_FAHRPLAN 11
#define EB_FENSTER_MENUE 12 /* ab hier: eb_menue.c, die Zeit steht */
#define EB_FENSTER_SPEICHERN 13
#define EB_FENSTER_LADEN 14
#define EB_FENSTER_ZEITUNG 15 /* eb_zeitung.c */
#define EB_FENSTER_ETAPPE 16 /* Aufgaben am Ende einer Etappe, eb_aufgabenfenster.c */
#define EB_FENSTER_ZIEL 17 /* Auswertung im Zieljahr, eb_rangfenster.c */

/* Punkt auf der Karte in 1/256 Feld */
typedef struct {
    uint16_t x;
    uint16_t y;
} eb_punkt;

/* Gefahrener Weg eines Zuges als Linienzug, das Neueste zuerst. Daran
   entlang werden Lok und Wagen gezeichnet. */
#define EB_SPUR_PUNKTE 10
typedef struct {
    eb_punkt punkte[EB_SPUR_PUNKTE];
    uint16_t schritt; /* so weit ist er im letzten Tick gekommen */
    uint16_t feld;    /* Feld beim letzten Tick */
    uint8_t anzahl;   /* 0 = kein Zug */
    uint8_t richtung; /* des vordersten Stücks, 255 = noch unklar */
    /* So weit hinter der Spitze im Kern wird die Lok gezeichnet, in 1/256 Feld.
       Dadurch wartet ein Zug vor der Weiche statt darauf. Im Bahnhof 0. */
    uint8_t abzug;
} eb_spur;

/* Wagen umstellen und Verkaufen geht nur im Bahnhof. Bis der Zug dort hält,
   wartet der Auftrag hier. */
typedef struct {
    uint8_t art; /* EB_BEFEHL_ZUG_WAGEN, EB_BEFEHL_ZUG_VERKAUFEN, 0 = keiner */
    uint8_t anzahl;
    uint8_t liste[EB_MAX_WAGEN];
} eb_auftrag;

/* Was die Karte zusätzlich zeigt, siehe eb_overlay.c */
#define EB_OVERLAY_KEINES 0
#define EB_OVERLAY_ANGEBOT 1
#define EB_OVERLAY_NACHFRAGE 2
#define EB_OVERLAY_AUSLASTUNG 3
#define EB_OVERLAY_TELEGRAF 4
#define EB_OVERLAYS 5

/* Hinweis über der Karte, siehe eb_hinweis.c */
#define EB_MAX_HINWEISE 4
typedef struct {
    uint8_t art;
    uint8_t nummer; /* Zug, Lokart, Bahnhof oder Firma */
} eb_hinweis;

typedef struct {
    eb_ansicht ansicht;
    eb_texte texte;
    eb_welt *welt;
    eb_bauplan plan; /* was ein Klick jetzt täte */
    eb_spur spuren[EB_MAX_ZUEGE];
    uint16_t rest_ms; /* Zeit seit dem letzten Tick */
    uint8_t firma;    /* Nummer der eigenen Firma */
    uint8_t englisch;
    uint8_t tempo;
    uint8_t tempo_vor_pause;
    uint8_t werkzeug;    /* EB_WERKZEUG_... */
    uint8_t baut;        /* 1 = zieht gerade mit gedrückter Maustaste */
    uint8_t ziel_gueltig; /* 1 = das Ziel liegt auf der Karte */
    eb_ort start;        /* hier wurde die Taste gedrückt */
    eb_ort ziel;         /* Feld unter der Maus */
    int16_t rechts_x;    /* hier wurde die rechte Taste gedrückt */
    int16_t rechts_y;
    int16_t klick_x;     /* hier wurde die linke Taste gedrückt */
    int16_t klick_y;
    uint8_t fenster;     /* EB_FENSTER_... */
    uint8_t fenster_stadt;
    uint8_t fenster_bahnhof;
    uint8_t fenster_zug;
    uint8_t fenster_seite;
    uint8_t fenster_firma;   /* gewählt im Fenster Börse */
    uint8_t verkauf_fragen; /* 1 = der nächste Klick verkauft wirklich */
    uint16_t meldung;       /* Textnummer in Zugfenster und Menü, 0 = keine */
    uint8_t entwurf[EB_MAX_WAREN]; /* gewünschte Wagen je Ware */
    uint8_t halte[EB_MAX_HALTE];   /* Fahrplan im Entwurf */
    uint8_t anzahl_halte;
    eb_auftrag auftraege[EB_MAX_ZUEGE];
    uint8_t fenster_davor;   /* liegt unter Zeitung und Auswertung */
    uint8_t zeitung_faellig; /* 1 = erscheint, sobald die Maus nichts zieht */
    uint8_t etappe_faellig;  /* 1 = danach kommen die Aufgaben */
    uint8_t ziel_faellig;    /* 1 = danach kommt die Auswertung */
    eb_hinweis hinweise[EB_MAX_HINWEISE];
    uint8_t anzahl_hinweise;
    uint8_t war_im_minus;
    uint16_t hinweis_ms;             /* so lange ist der erste schon zu sehen */
    uint8_t wartetage[EB_MAX_ZUEGE]; /* Tage ohne Weiterfahrt, 255 = gemeldet */
    uint8_t bahnhof_von[EB_MAX_BAHNHOEFE]; /* Besitzer am letzten Tag */
    uint8_t war_pleite[EB_MAX_FIRMEN];
    uint8_t war_aufgabe[EB_MAX_AUFGABEN]; /* EB_AUFGABE_... am letzten Tag */
    uint8_t war_uebernommen[EB_MAX_FIRMEN];
    uint8_t zug_fuhr[EB_MAX_ZUEGE];       /* 1 = fuhr im letzten Tick, siehe eb_klang.c */
    int32_t zug_einnahmen[EB_MAX_ZUEGE];
    uint8_t anteile[EB_MAX_FIRMEN]; /* so viele eigene Aktien hatte Firma k am letzten Tag */
    uint8_t overlay;                 /* EB_OVERLAY_... */
    uint8_t overlay_ware;
    /* Speicher für die Messung, 0 = dieses Overlay gibt es hier nicht. Wie die
       Ablage setzt ihn die Plattform. */
    eb_auslastung *auslastung;
    /* Speichern, Menü und Gegner. eb_spiel_start lässt diese Felder unverändert, vor
       dem ersten Mal müssen sie 0 sein. */
    const eb_ablage *ablage; /* 0 = Speichern geht hier nicht */
    eb_platz plaetze[EB_PLAETZE];
    uint8_t plaetze_bekannt; /* 1 = plaetze wurde schon einmal gelesen */
    uint32_t gesichert;  /* Prüfsumme des zuletzt gesicherten Zustands */
    uint8_t geaendert;   /* 1 = seitdem kann sich etwas geändert haben */
    uint8_t auto_platz;
    uint8_t auto_aus;    /* 1 = nicht automatisch speichern */
    uint8_t auto_fehler; /* 1 = das letzte Mal ging es nicht */
    uint8_t gegner;      /* so viele Computergegner hat ein neues Spiel */
    uint8_t stufe;       /* und so stark sind sie, EB_STUFE_... */
    uint8_t frei;        /* 1 = ein neues Spiel hat kein Szenario */
    uint8_t kein_spiel;  /* 1 = Startmenü, es läuft noch keines */
    uint8_t beenden;     /* 1 = die Plattform soll das Programm beenden */
    uint8_t nachfrage;   /* Knopf, der noch einmal gedrückt werden muss */
    uint8_t meldung_gut; /* 1 = grün statt rot */
    uint8_t tempo_grenze; /* höchstes Tempo auf diesem Gerät, 0 = EB_TEMPO_HOECHSTES */
    uint8_t mit_ton;     /* 1 = die Plattform kann Geräusche abspielen */
    uint8_t lautstaerke; /* 0 = aus, bis EB_LAUTSTAERKEN */
    uint8_t lautstaerke_vorher; /* vor dem Ausschalten */
    uint16_t klaenge;    /* vorgemerkte Geräusche, siehe eb_klang.h */
} eb_spiel;

/* Ergebnis 0 = Texte sind fehlerhaft. Beginnt in Pause, in der Sprache s->englisch. */
uint8_t eb_spiel_start(eb_spiel *s, eb_welt *welt, uint8_t firma, int16_t breite, int16_t hoehe);

/* Ergebnis 0 = die Texte fehlen, dann bleibt die bisherige Sprache */
uint8_t eb_spiel_sprache(eb_spiel *s, uint8_t englisch);

/* So viele Geschwindigkeiten gibt es auf diesem Gerät */
uint8_t eb_spiel_tempo_grenze(const eb_spiel *s);
void eb_spiel_tempo(eb_spiel *s, uint8_t tempo);

/* 1 = Die Zeit läuft: weder Pause noch Menü */
uint8_t eb_spiel_laeuft(const eb_spiel *s);

/* So viel Zeit ist vergangen. Rechnet die fälligen Ticks. Ergebnis: ihre
   Anzahl. Nach einer langen Unterbrechung wird nicht alles nachgeholt. */
uint8_t eb_spiel_zeit(eb_spiel *s, uint32_t ms);

void eb_spiel_taste(eb_spiel *s, uint8_t taste);

/* Maus steht jetzt bei x, y. Auch nach dem Verschieben der Karte aufrufen. */
void eb_spiel_maus(eb_spiel *s, int16_t x, int16_t y);

/* Linke Maustaste an der Mausposition der Ansicht gedrückt oder losgelassen */
void eb_spiel_klick(eb_spiel *s, uint8_t gedrueckt);

/* Rechte Maustaste: ziehen verschiebt die Karte, ein Klick bricht ab */
void eb_spiel_rechtsklick(eb_spiel *s, uint8_t gedrueckt);

/* Bricht das Ziehen ab, sonst schließt es das Fenster, sonst legt es das
   Werkzeug weg, sonst schließt es das Overlay, sonst öffnet es das Menü */
void eb_spiel_abbrechen(eb_spiel *s);

void eb_spiel_werkzeug(eb_spiel *s, uint8_t werkzeug);

/* Nimmt den letzten Bauauftrag zurück, wenn das noch geht */
void eb_spiel_rueckgaengig(eb_spiel *s);
uint8_t eb_spiel_rueck_moeglich(const eb_spiel *s);

/* Knopf der Bauleiste unter der Maus oder EB_KEIN_KNOPF */
uint8_t eb_spiel_bauknopf(const eb_spiel *s);

/* Feld unter der Maus, 0 = Maus ist nicht über der freien Karte */
uint8_t eb_spiel_feld(const eb_spiel *s, eb_ort *ort);

/* Mausrad, naeher = 1 oder 0. Das Feld unter der Maus bleibt stehen. */
void eb_spiel_zoom(eb_spiel *s, uint8_t naeher);

/* Linker Rand eines Knopfs. Geschwindigkeiten über der Grenze haben keinen,
   die übrigen rücken nach rechts. Der Sprachknopf reicht bis zum Bildrand. */
int16_t eb_spiel_knopf_x(const eb_spiel *s, uint8_t knopf);
/* Knopf unter der Maus oder EB_KEIN_KNOPF */
uint8_t eb_spiel_knopf(const eb_spiel *s);

/* 1 = die Maus ist auf der Kasse. Ein Klick öffnet den letzten Abschluss. */
uint8_t eb_spiel_kasse_getroffen(const eb_spiel *s);

/* Stelle auf dem Weg des Zuges, abstand (1/256 Feld) hinter seiner Spitze,
   passend zur Zeit zwischen zwei Ticks. Ergebnis 0 = kein Zug. */
uint8_t eb_spiel_zugort(const eb_spiel *s, uint8_t zug, uint16_t abstand, eb_punkt *ort);

/* Nach Kauf oder Verkauf in der Pause: Der Zug erscheint oder verschwindet sofort */
void eb_spiel_zug_neu(eb_spiel *s, uint8_t zug);

/* Stadt auf diesem Feld oder direkt daneben, sonst EB_KEINE_STADT */
uint8_t eb_spiel_stadt(const eb_spiel *s, uint8_t x, uint8_t y);

const uint8_t *eb_spiel_stadtname(const eb_spiel *s, uint8_t stadt);

/* Name des Unternehmers, nur für fremde Firmen */
const uint8_t *eb_spiel_firmenname(const eb_spiel *s, uint8_t firma);

/* Stadt unter der Maus: ihr Feld, die Felder ringsum oder ihr Name auf der
   Karte. Sonst EB_KEINE_STADT */
uint8_t eb_spiel_stadt_bei_maus(const eb_spiel *s);

/* Mitte der Stadt auf dem Bildschirm und Oberkante ihres Namens darunter */
void eb_spiel_stadt_im_bild(const eb_spiel *s, uint8_t stadt, int16_t *x, int16_t *name_y);

/* Leisten zeichnen, mit den Funktionen aus eb_zeichnen.h */
void eb_spiel_leiste_oben(const eb_spiel *s);
/* Nur der linke Teil der oberen Leiste mit Datum und Kasse */
void eb_spiel_leiste_werte(const eb_spiel *s);
void eb_spiel_leiste_unten(const eb_spiel *s);
void eb_spiel_bauleiste(const eb_spiel *s);
/* Preis oder Hindernis neben der Maus */
void eb_spiel_preisschild(const eb_spiel *s);

#endif
