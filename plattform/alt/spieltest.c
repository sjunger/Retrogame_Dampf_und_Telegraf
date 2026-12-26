/* Bedienungstest: spielt mit dem, was Tastatur und Maus melden würden. Der
   Kern ist das Kapitel "Die erste Strecke" aus dem Handbuch. Nach jedem Schritt
   muss das Bild Punkt für Punkt so aussehen, als wäre es ganz neu gezeichnet.
   Dazu Sprachwahl, Speichern und Laden, auf Diskette oder Festplatte.
   Ergebnis in TEST.TXT, von der Festplatte gestartet auch Bilder. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ablage.h"
#include "ablauf.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_menue.h"
#include "eb_overlay.h"
#include "geraet.h"
#include "klang.h"
#include "leinwand.h"
#include "pruefhilfe.h"
#include "sprachwahl.h"
#include "tastencodes.h"
#include "zelle.h"

#define START 6 /* Düsseldorf */
#define ZIEL 3  /* Elberfeld-Barmen */

#define s (&eb_ablauf_spiel)

static int16_t stadt_x(uint8_t stadt)
{
    return (int16_t)((s->welt->staedte[stadt].ort.x << s->ansicht.stufe)
                     + (1 << s->ansicht.stufe >> 1) - s->ansicht.karte_x);
}

static int16_t stadt_y(uint8_t stadt)
{
    return (int16_t)((s->welt->staedte[stadt].ort.y << s->ansicht.stufe)
                     + (1 << s->ansicht.stufe >> 1) - s->ansicht.karte_y + EB_LEISTE_HOEHE);
}

static void auf_stadt(uint8_t stadt)
{
    klicken(stadt_x(stadt), stadt_y(stadt));
}

/* --- Bilder --- */

static uint8_t merke[(uint32_t)EB_BILD_HOEHE * EB_BILD_ZEILE] __attribute__((aligned(4)));

/* Vergleicht einen Bildschirm mit dem gemerkten Bild */
static uint16_t unterschiede(const uint8_t *schirm, int16_t *x, int16_t *y)
{
    const uint8_t *m = merke;
    uint16_t anzahl = 0;
    int16_t zx, zy;

    for (zy = 0; zy < EB_BILD_HOEHE; zy++, m += EB_BILD_ZEILE, schirm += EB_BILD_ZEILE) {
        if (memcmp(m, schirm, EB_BILD_ZEILE) == 0) {
            continue;
        }
        for (zx = 0; zx < EB_BILD_ZEILE; zx++) {
            if (m[zx] != schirm[zx]) {
                if (anzahl == 0) {
                    *x = zx;
                    *y = zy;
                }
                anzahl++;
            }
        }
    }
    return anzahl;
}

static const uint8_t *sichtbar(void)
{
    uint8_t *schirm = eb_leinwand_schirm((uint8_t)(eb_spielbild_sichtbar() == eb_leinwand_schirm(1)));

    eb_leinwand_rand_leeren(schirm);
    return schirm;
}

static void bild_pruefen(const char *wo)
{
    static uint8_t muster = 0x5A;
    int16_t x = 0;
    int16_t y = 0;
    uint16_t anzahl;
    uint8_t *anderer;

    (void)schritt(3); /* beide Bildspeicher und die untere Leiste */
    memcpy(merke, sichtbar(), sizeof(merke));
    anderer = eb_leinwand_schirm((uint8_t)(eb_spielbild_sichtbar() == eb_leinwand_schirm(0)));
    eb_leinwand_rand_leeren(anderer);
    anzahl = unterschiede(anderer, &x, &y);
    if (anzahl != 0) {
        gut = 0;
        melden("FEHLER: %s: Die beiden Bildspeicher sind verschieden (%u, zuerst Byte %d in Zeile %d)\n",
               wo, (unsigned)anzahl, x, y);
    }
    /* Auch wenn sich ein Dateizugriff den Bildspeicher geliehen hat */
    anderer = eb_leinwand_puffer(&anzahl);
    memset(anderer, 0x5A, anzahl);
    /* Reste neben Leisten und Fenstern dürfen nie auf den Schirm kommen. Das Muster
       wechselt, sonst steht vom vorigen Vergleich noch dasselbe dort */
    muster = (uint8_t)~muster;
    memset(eb_leinwand_deckbild(), muster, sizeof(merke));
    eb_spielbild_alles_neu();
    (void)schritt(2);
    anzahl = unterschiede(sichtbar(), &x, &y);
    if (anzahl != 0) {
        gut = 0;
        melden("FEHLER: %s: Das Bild war nicht auf dem neuesten Stand (%u, zuerst Byte %d in Zeile %d)\n",
               wo, (unsigned)anzahl, x, y);
    }
}

static void bild_sichern(const char *name)
{
    const uint8_t *schirm;
    int16_t y;

    if (!eb_laufwerk_festplatte()) {
        return; /* auf der Diskette ist dafür kein Platz */
    }
    (void)schritt(3);
    schirm = eb_spielbild_sichtbar();
    (void)eb_geraet_dateien(1);
    if (eb_geraet_oeffnen(name, 1)) {
        for (y = 0; y < EB_BILD_HOEHE; y++, schirm += EB_BILD_ZEILE) {
            (void)eb_geraet_schreiben(0, schirm, EB_BILD_ZEILE);
        }
        (void)eb_geraet_schliessen();
    }
    (void)eb_geraet_dateien(0);
}

/* --- Zeiten --- */

static uint32_t uhr;

static void stoppuhr(void)
{
    uhr = eb_geraet_ms();
}

static void zeit_melden(const char *was)
{
    melden("%s: %lu ms\n", was, (unsigned long)(eb_geraet_ms() - uhr));
}

static uint16_t langsamste = 9999;     /* Zehntel Bilder je Sekunde */
static uint16_t langsamste_nah = 9999; /* nur die nahe Karte */
static uint8_t schnell; /* 1 = vierfach, dafür gilt beim Verschieben keine Grenze */

static void stehen(const char *name)
{
    uint32_t dauer;
    uint16_t tempo;

    stoppuhr();
    (void)schritt(60);
    dauer = eb_geraet_ms() - uhr;
    tempo = (uint16_t)(600000UL / dauer);
    melden("%s: %u.%u Bilder/s\n", name, (unsigned)(tempo / 10), (unsigned)(tempo % 10));
}

/* Hält Pfeiltasten gedrückt. Ergebnis in Zehntel Bildern je Sekunde */
static void fahren(const char *name, uint8_t t1, uint8_t t2, uint8_t zurueck1, uint8_t zurueck2)
{
    uint32_t dauer;
    uint16_t tempo;
    uint8_t k;

    stoppuhr();
    for (k = 0; k < 2; k++) {
        const uint8_t a = k ? zurueck1 : t1;
        const uint8_t b = k ? zurueck2 : t2;

        eb_geraet_taste_melden(a, 1);
        eb_geraet_taste_melden(b, 1);
        (void)schritt(15);
        eb_geraet_taste_melden(a, 0);
        eb_geraet_taste_melden(b, 0);
    }
    dauer = eb_geraet_ms() - uhr;
    tempo = (uint16_t)(300000UL / dauer);
    if (!schnell) {
        langsamste = tempo < langsamste ? tempo : langsamste;
        if (s->ansicht.stufe == EB_STUFE_NAH) {
            langsamste_nah = tempo < langsamste_nah ? tempo : langsamste_nah;
        }
    }
    melden("%s: %u.%u Bilder/s\n", name, (unsigned)(tempo / 10), (unsigned)(tempo % 10));
}

/* --- Ton --- */

static uint16_t gehoert; /* alle Geräusche seit dem letzten Mal */

/* Wartet, ohne das Spiel weiterlaufen zu lassen. Ergebnis 1 = der Tonchip spielte */
static uint8_t horchen(uint16_t ms)
{
    const uint32_t beginn = eb_geraet_ms();
    uint8_t da = 0;

    while (eb_geraet_ms() - beginn < ms) {
        da |= eb_geraet_ton_laeuft();
    }
    gehoert = (uint16_t)(gehoert | eb_klangwerk_gespielt());
    return da;
}

static void geraeusch_pruefen(uint8_t klang, const char *was)
{
    uint8_t da;

    /* Bis das Bild steht, kann ein kurzes Geräusch schon vorbei sein. Der Chip
       wird deshalb mit einem zweiten geprüft */
    (void)horchen(0);
    pruefen((uint8_t)(gehoert >> klang & 1), was);
    eb_klangwerk_spielen((uint16_t)(1u << klang));
    da = horchen(300);
    pruefen(da, was);
    gehoert = 0;
}

/* --- Der Test --- */

static void menue_und_start(void)
{
    (void)schritt(2);
    pruefen((uint8_t)(s->kein_spiel && s->fenster == EB_FENSTER_MENUE), "Startmenue");
    pruefen(s->mit_ton, "Ton bereit");
    geraeusch_pruefen(EB_KLANG_MELODIE, "Titelmelodie");
    bild_pruefen("Startmenue");
    taste(T_L);
    pruefen((uint8_t)!s->englisch, "Taste L wechselt die Sprache");
    bild_pruefen("Deutsch");
    /* Fehlt die Datei, bleibt es bei der alten Sprache */
    (void)eb_geraet_dateien(1);
    pruefen(eb_laufwerk_umbenennen(eb_textdatei(1), "WEG.DAT"), "Umbenennen");
    (void)eb_geraet_dateien(0);
    taste(T_L);
    pruefen((uint8_t)!s->englisch, "Ohne Textdatei bleibt die Sprache");
    bild_pruefen("ohne Textdatei");
    (void)eb_geraet_dateien(1);
    pruefen(eb_laufwerk_umbenennen("WEG.DAT", eb_textdatei(1)), "Umbenennen zurueck");
    (void)eb_geraet_dateien(0);
    taste(T_L);
    pruefen(s->englisch, "Taste L noch einmal");
    bild_sichern("MENUE.IMG");
    taste(T_L);
    pruefen((uint8_t)!s->englisch, "Taste L wechselt zurueck");
    stoppuhr();
    im_fenster(150, 66);
    zeit_melden("Neues Spiel");
    pruefen((uint8_t)(!s->kein_spiel && s->fenster == EB_FENSTER_ETAPPE), "Neues Spiel");
    bild_pruefen("Aufgaben");
    im_fenster(240, 156);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_KEINES && s->welt->firmen[3].aktiv),
            "Aufgaben schliessen");
    bild_pruefen("Karte nah");
}

static void maus_pruefen(void)
{
    const int16_t x = s->ansicht.karte_x;
    const int16_t y = s->ansicht.karte_y;
    uint8_t i;

    /* Karte langsam ziehen: 12 mal 3 Punkte */
    maus_zu(200, 60);
    maustaste(2);
    (void)schritt(1);
    for (i = 0; i < 12; i++) {
        paket(-3, 2);
        (void)schritt(1);
    }
    pruefen(s->ansicht.zieht, "Karte greifen");
    maustaste(0);
    (void)schritt(1);
    pruefen((uint8_t)(!s->ansicht.zieht && s->ansicht.karte_x == x + (EB_BILD_RASTER > 1 ? 32 : 36) && s->ansicht.karte_y == y - 24
                      && s->fenster == EB_FENSTER_KEINES),
            "Karte mit der linken Maustaste ziehen");
    bild_pruefen("nach dem Ziehen");
    /* Dasselbe zurück mit der rechten */
    maustaste(1);
    maus_zu((int16_t)(s->ansicht.maus_x + 36), (int16_t)(s->ansicht.maus_y - 24));
    maustaste(0);
    (void)schritt(1);
    pruefen((uint8_t)(s->ansicht.karte_x == x && s->ansicht.karte_y == y), "Rechte Maustaste zieht");
    /* Rand: Die Maus bleibt im Bild */
    maus_zu(-500, -500);
    (void)schritt(1);
    pruefen((uint8_t)(s->ansicht.maus_x == 0 && s->ansicht.maus_y == 0), "Maus am Rand");
    bild_pruefen("Maus in der Ecke");
    maus_zu(EB_BILD_BREITE - 1, EB_BILD_HOEHE - 1);
    (void)schritt(1);
    bild_pruefen("Maus in der anderen Ecke");
    /* Knopf für die Sprache */
    klicken(312, 5);
    pruefen(s->englisch, "Knopf wechselt die Sprache");
    klicken(312, 5);
}

static void erste_strecke(void)
{
    const eb_firma *f = &s->welt->firmen[0];
    const eb_zug *zug = 0;
    int32_t kasse;
    uint32_t gleise;
    uint8_t i, nr;

    auf_stadt(START);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_STADT && s->fenster_stadt == START),
            "Klick auf die Stadt");
    bild_pruefen("Fenster Stadt");
    bild_sichern("STADT.IMG");
    taste(T_ESC);
    stoppuhr();
    taste(T_MINUS);
    zeit_melden("Zoomen auf mittel");
    pruefen((uint8_t)(s->ansicht.stufe == EB_STUFE_NAH - 1), "Taste Minus");
    eb_geraet_taste_melden(T_RECHTS, 1);
    for (i = 0; i < 60 && stadt_x(ZIEL) > 280; i++) {
        (void)schritt(1);
    }
    eb_geraet_taste_melden(T_RECHTS, 0);
    (void)schritt(1);
    pruefen((uint8_t)(stadt_x(ZIEL) <= 280 && stadt_x(START) > 30), "Pfeiltaste");
    bild_pruefen("Karte mittel");

    /* Gleis ziehen: erst die Vorschau, dann abbrechen, dann wirklich */
    kasse = f->kasse;
    gleise = f->gleise;
    taste(T_G);
    maus_zu(stadt_x(START), stadt_y(START));
    maustaste(2);
    (void)schritt(1);
    maus_zu(stadt_x(ZIEL), stadt_y(ZIEL));
    stoppuhr();
    (void)schritt(1);
    zeit_melden("Vorschau fuer 27 Felder");
    pruefen((uint8_t)(s->baut && s->plan.ergebnis == EB_OK && s->plan.kosten > 0), "Bauvorschau");
    bild_pruefen("Bauvorschau");
    bild_sichern("GLEIS.IMG");
    maustaste(3);
    maustaste(2);
    maustaste(0);
    (void)schritt(1);
    pruefen((uint8_t)(!s->baut && f->gleise == gleise), "Rechtsklick bricht das Ziehen ab");
    maus_zu(stadt_x(START), stadt_y(START));
    maustaste(2);
    maus_zu(stadt_x(ZIEL), stadt_y(ZIEL));
    (void)schritt(1);
    pruefen((uint8_t)(s->baut == 1), "Ziehen im selben Bild");
    maustaste(0);
    (void)schritt(1);
    pruefen((uint8_t)(f->gleise > gleise && f->kasse < kasse), "Gleis bauen");
    geraeusch_pruefen(EB_KLANG_GLEIS, "Hammer beim Gleisbau");
    (void)horchen(1500);
    pruefen((uint8_t)!horchen(200), "Danach ist es still");
    bild_pruefen("Gleis gebaut");
    taste(T_Z);
    pruefen((uint8_t)(f->gleise == gleise && f->kasse == kasse), "Taste Z nimmt es zurueck");
    bild_pruefen("Gleis zurueckgenommen");
    maus_zu(stadt_x(START), stadt_y(START));
    maustaste(2);
    (void)schritt(1);
    maus_zu(stadt_x(ZIEL), stadt_y(ZIEL));
    maustaste(0);
    (void)schritt(1);

    taste(T_B);
    auf_stadt(START);
    maus_zu((int16_t)(stadt_x(ZIEL) - 40), stadt_y(ZIEL));
    bild_pruefen("Bahnhof planen");
    auf_stadt(ZIEL);
    taste(T_ESC);
    pruefen((uint8_t)(f->gleise > gleise && s->werkzeug == EB_WERKZEUG_HAND), "Bahnhoefe bauen");
    bild_pruefen("Bahnhoefe");

    taste(T_T);
    im_fenster(40, 155);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_KAUF), "Kauffenster");
    bild_pruefen("Kauffenster");
    im_fenster(270, 50);
    nr = s->fenster_zug;
    zug = &s->welt->zuege[nr];
    if (!pruefen((uint8_t)(s->fenster == EB_FENSTER_ZUG && zug->besitzer == 1), "Lok kaufen")) {
        return;
    }
    (void)horchen(0); /* bis das neue Fenster steht, sind sie verklungen */
    pruefen((uint8_t)(gehoert >> EB_KLANG_KASSE & 1), "Muenzen beim Kauf");
    for (i = 0; i < 6; i++) {
        im_fenster(125, (int16_t)(i < 3 ? 70 : 81));
    }
    im_fenster(40, 155);
    pruefen((uint8_t)(zug->anzahl_wagen == 6), "Wagen anhaengen");
    bild_pruefen("Fenster Zug");
    bild_sichern("ZUG.IMG");
    im_fenster(150, 155);
    auf_stadt(START);
    eb_geraet_taste_melden(T_RECHTS, 1); /* die andere Stadt ins Bild holen */
    for (i = 0; i < 60 && stadt_x(ZIEL) > 300; i++) {
        (void)schritt(1);
    }
    eb_geraet_taste_melden(T_RECHTS, 0);
    (void)schritt(1);
    auf_stadt(ZIEL);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_FAHRPLAN && s->anzahl_halte == 2), "Fahrplan");
    bild_pruefen("Fahrplan");
    bild_sichern("FAHRPLAN.IMG");
    im_fenster(40, 47);
    pruefen((uint8_t)(zug->anzahl_halte == 2), "Fahrplan fertig");
    taste(T_ESC);
    eb_geraet_taste_melden(T_LINKS, 1); /* zurück, der Pfiff ist nur im Bild zu hören */
    for (i = 0; i < 60 && stadt_x(START) < 60; i++) {
        (void)schritt(1);
    }
    eb_geraet_taste_melden(T_LINKS, 0);
    (void)schritt(1);

    /* Losfahren. Tempo 3 gibt es nur auf dem Amiga 1200 mit 256 Farben */
    taste(T_LEER);
    pruefen(eb_spiel_laeuft(s), "Leertaste laesst die Zeit laufen");
    taste(T_DREI);
    pruefen((uint8_t)(s->tempo == (eb_geraet_tempo == 3 ? 3 : 1)), "Taste 3, vierfaches Tempo");
    taste(T_ZWEI);
    pruefen((uint8_t)(s->tempo == 2), "Taste 2");
    for (i = 0; i < 200 && zug->zustand != EB_ZUG_FAEHRT; i++) {
        (void)schritt(1);
    }
    /* Die Glocke zur ersten Aufgabe läutet noch, der Pfiff wartet auf sie */
    (void)schritt(1);
    (void)horchen(1600);
    pruefen((uint8_t)(gehoert >> EB_KLANG_PFIFF & 1), "Pfiff bei der Abfahrt");
    stoppuhr(); /* nach Zeit, nicht nach Bildern: Die sind auf jedem Gerät anders lang */
    for (i = 0; i < 20 || eb_geraet_ms() - uhr < 1000; i += i < 20) {
        (void)schritt(1);
    }
    (void)horchen(1500);
    i = horchen(600);
    if (!i) {
        melden("Fahrgeraeusch: Staerke %u, Zug auf Feld %u, %u\n", (unsigned)eb_klang_fahrt(s),
               (unsigned)(zug->feld & 255), (unsigned)(zug->feld >> 8));
    }
    pruefen((uint8_t)i, "Fahrgeraeusch");
    taste(T_LEER);
    pruefen((uint8_t)(!eb_spiel_laeuft(s) && zug->zustand == EB_ZUG_FAEHRT), "Der Zug faehrt");
    bild_pruefen("Zug unterwegs");
    bild_sichern("FAHRT.IMG");
    for (i = 0; i < 3; i++) {
        uint16_t k;

        taste(T_LEER);
        for (k = 0; k < 60; k++) {
            (void)schritt(1);
            if (s->fenster >= EB_FENSTER_ZEITUNG) {
                taste(T_ESC);
            }
        }
        taste(T_LEER);
        bild_pruefen("nach laengerer Fahrt");
    }
    pruefen((uint8_t)(zug->einnahmen > 0 || zug->gewinn_vorjahr != 0), "Der Zug verdient Geld");
}

static void fenster_pruefen(void)
{
    static const struct {
        uint8_t code, fenster;
        const char *name;
    } proben[] = {{T_T, EB_FENSTER_ZUEGE, "Zuege"},     {T_F, EB_FENSTER_BANK, "Bank"},
                  {T_O, EB_FENSTER_BOERSE, "Boerse"},  {T_R, EB_FENSTER_RANG, "Rangliste"},
                  {T_E, EB_FENSTER_AUFGABEN, "Aufgaben"}, {T_S, EB_FENSTER_SPEICHERN, "Speichern"}};
    uint8_t i;

    for (i = 0; i < sizeof(proben) / sizeof(proben[0]); i++) {
        stoppuhr();
        taste(proben[i].code);
        zeit_melden(proben[i].name);
        pruefen((uint8_t)(s->fenster == proben[i].fenster), proben[i].name);
        bild_pruefen(proben[i].name);
        while (s->fenster != EB_FENSTER_KEINES) {
            taste(T_ESC);
        }
    }
    bild_pruefen("Fenster zu");
}

/* Nur mit 256 Farben. Die Farben ändern sich, während das Spiel läuft */
static void auslastung_pruefen(void)
{
    const uint8_t stufe = s->ansicht.stufe;
    uint8_t farbig = 0;
    uint16_t feld;

    pruefen((uint8_t)(s->overlay == EB_OVERLAY_AUSLASTUNG), "Karte Auslastung");
    for (feld = 0; feld < EB_KARTE_FELDER && !farbig; feld++) {
        farbig = (uint8_t)(s->welt->karte.gleise[feld] != 0
                           && eb_auslastung_feld(s->auslastung, &s->welt->karte, feld) > 0);
    }
    pruefen(farbig, "Auslastung gemessen");
    bild_pruefen("Karte Auslastung");
    bild_sichern("BELEGT.IMG");
    taste(T_PLUS);
    taste(T_EINS);
    fahren(" Auslastung nah, schraeg", T_RECHTS, T_RUNTER, T_LINKS, T_HOCH);
    taste(T_LEER);
    (void)schritt(DURCHGANG);
    bild_pruefen("Auslastung nach dem Verschieben");
    while (s->ansicht.stufe != stufe) {
        taste(T_MINUS);
    }
}

static void karten_pruefen(void)
{
    static const char *const stufen[3] = {"weit", "mittel", "nah"};
    uint8_t i;

    maus_zu(200, 90);
    (void)schritt(1);
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            taste(T_MINUS);
        } else {
            taste(T_PLUS);
        }
        eb_ansicht_zentrieren(&s->ansicht, s->welt->staedte[START].ort.x,
                              s->welt->staedte[START].ort.y);
        melden("Stufe %s\n", stufen[i]);
        bild_pruefen(stufen[i]);
        fahren(" waagerecht, Pause", T_RECHTS, T_RECHTS, T_LINKS, T_LINKS);
        fahren(" schraeg, Pause", T_RECHTS, T_RUNTER, T_LINKS, T_HOCH);
        bild_pruefen("nach den Pfeiltasten");
        taste(T_EINS);
        fahren(" schraeg, einfach", T_RECHTS, T_RUNTER, T_LINKS, T_HOCH);
        if (eb_geraet_tempo == 3) {
            taste(T_DREI);
            stehen(" steht, vierfach");
            schnell = 1;
            fahren(" schraeg, vierfach", T_RECHTS, T_RUNTER, T_LINKS, T_HOCH);
            schnell = 0;
            taste(T_EINS);
        }
        taste(T_LEER);
        if (i == 0) {
            bild_sichern("WEIT.IMG");
            taste(T_K);
            pruefen((uint8_t)(s->overlay == EB_OVERLAY_ANGEBOT), "Karte Angebot");
            bild_pruefen("Karte Angebot weit");
            taste(T_ESC);
        }
        if (i == 2) {
            bild_sichern("NAH.IMG");
        }
    }
    taste(T_MINUS);
    taste(T_K);
    bild_pruefen("Karte Angebot");
    bild_sichern("ANGEBOT.IMG");
    taste(T_W);
    bild_pruefen("naechste Ware");
    taste(T_K);
    pruefen((uint8_t)(s->overlay == EB_OVERLAY_NACHFRAGE), "Karte Nachfrage");
    bild_pruefen("Karte Nachfrage");
    taste(T_K);
    if (EB_EBENEN == 8) {
        auslastung_pruefen();
        taste(T_K);
    }
    pruefen((uint8_t)(s->overlay == EB_OVERLAY_TELEGRAF), "Karte Telegraf");
    bild_pruefen("Karte Telegraf");
    bild_sichern("TELEGRAF.IMG");
    taste(T_K);
    pruefen((uint8_t)(s->overlay == EB_OVERLAY_KEINES), "Karten aus");
    bild_pruefen("Karten aus");
}

/* Mehr Klicks auf einmal, als in ein Bild passen */
static void reihenfolge_pruefen(void)
{
    uint8_t i;

    for (i = 0; i < 5; i++) {
        eb_geraet_taste_melden(T_G, 1);
        eb_geraet_taste_melden(T_G, 0);
        eb_geraet_taste_melden(T_B, 1);
        eb_geraet_taste_melden(T_B, 0);
    }
    (void)schritt(1);
    pruefen((uint8_t)(s->werkzeug == EB_WERKZEUG_BAHNHOF), "Tasten in der richtigen Reihenfolge");
    for (i = 0; i < 200; i++) { /* läuft über, darf aber nichts durcheinanderbringen */
        eb_geraet_taste_melden(T_G, 1);
        paket(1, 0);
    }
    (void)schritt(1);
    taste(T_ESC);
    pruefen((uint8_t)(s->werkzeug == EB_WERKZEUG_HAND), "Viele Eingaben auf einmal");
}

/* --- Speichern und Laden --- */

static void weiterspielen(void)
{
    uint8_t i;

    taste(T_EINS);
    for (i = 0; i < 10; i++) {
        (void)schritt(1);
    }
    taste(T_LEER);
}

static void speichern_pruefen(void)
{
    const uint8_t diskette = (uint8_t)!eb_laufwerk_festplatte();
    uint32_t vorher, nachher;
    uint8_t versuch;

    melden("Spielstaende auf %s\n", diskette ? "Diskette" : "Festplatte");
    pruefen((uint8_t)(s->ablage->ohne_auto == diskette), "Automatisch nur auf Festplatte");
    vorher = summe();
    taste(T_S);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_SPEICHERN && s->plaetze[1].zustand == EB_PLATZ_LEER),
            "Platz 2 ist leer");
    stoppuhr();
    platz_klicken(1);
    zeit_melden("Speichern");
    pruefen((uint8_t)(s->meldung == TXT_GESPEICHERT && s->plaetze[1].zustand == EB_PLATZ_GUT
                      && !s->geaendert),
            "Speichern");
    pruefen((uint8_t)(summe() == vorher), "Speichern aendert nichts");
    melden("Pruefsumme STAND2: %08lX\n", (unsigned long)vorher);
    bild_pruefen("Gespeichert");
    /* Die Übersicht noch einmal von der Diskette */
    taste(T_ESC);
    stoppuhr();
    taste(T_S);
    zeit_melden("Uebersicht lesen");
    pruefen((uint8_t)(s->plaetze[1].zustand == EB_PLATZ_GUT
                      && s->plaetze[1].kasse == s->welt->firmen[0].kasse),
            "Platz 2 in der Uebersicht");
    while (s->fenster != EB_FENSTER_KEINES) {
        taste(T_ESC);
    }
    weiterspielen();
    nachher = summe();
    pruefen((uint8_t)(nachher != vorher && s->geaendert), "Weiterspielen");
    stoppuhr();
    laden(1, 1);
    zeit_melden("Laden mit Menue");
    pruefen((uint8_t)(summe() == vorher), "Geladen ist der alte Stand");
    pruefen(s->englisch == 0, "Sprache bleibt beim Laden");
    bild_pruefen("nach dem Laden");
    if (!diskette) {
        pruefen((uint8_t)(s->plaetze[EB_PLAETZE_HAND].zustand == EB_PLATZ_GUT), "Automatischer Stand");
        laden(EB_PLAETZE_HAND, 0);
        pruefen((uint8_t)(summe() == nachher), "Automatischer Stand geladen");
    }
    /* Überschreiben erst beim zweiten Klick */
    weiterspielen();
    vorher = summe();
    taste(T_S);
    platz_klicken(1);
    pruefen((uint8_t)(s->meldung == TXT_UEBERSCHREIBEN && s->geaendert), "Nachfrage vor dem Ueberschreiben");
    if (diskette) {
        /* Volle Diskette: Der alte Stand muss erhalten bleiben */
        static const uint8_t null[512];
        uint16_t i;

        (void)eb_geraet_dateien(1);
        pruefen(eb_geraet_oeffnen("VOLL.TMP", 1), "Fuelldatei");
        for (i = 0; i < 2000 && eb_geraet_schreiben(0, null, sizeof(null)); i++) {
        }
        (void)eb_geraet_schliessen();
        (void)eb_geraet_dateien(0);
        melden("Diskette gefuellt\n");
        platz_klicken(1);
        pruefen((uint8_t)(s->meldung == TXT_DISKETTE_FEHLER && s->geaendert), "Volle Diskette");
        bild_pruefen("Volle Diskette");
        (void)eb_geraet_dateien(1);
        eb_laufwerk_loeschen("VOLL.TMP");
        (void)eb_geraet_dateien(0);
        while (s->fenster != EB_FENSTER_KEINES) {
            taste(T_ESC);
        }
        laden(1, 1);
        pruefen((uint8_t)(summe() != vorher), "Alter Stand nach voller Diskette");
        weiterspielen();
        vorher = summe();
        taste(T_S);
        platz_klicken(1);
    }
    platz_klicken(1);
    pruefen((uint8_t)(s->meldung == TXT_GESPEICHERT), "Ueberschreiben");
    melden("Pruefsumme STAND2: %08lX\n", (unsigned long)vorher);
    while (s->fenster != EB_FENSTER_KEINES) {
        taste(T_ESC);
    }
    /* Eine andere Diskette darf das Spiel nicht anrühren */
    if (diskette && eb_geraet_diskette(1)) {
        taste(T_S);
        platz_klicken(2);
        pruefen((uint8_t)(s->meldung == TXT_DISKETTE_FEHLER), "Falsche Diskette");
        (void)eb_geraet_diskette(0);
        /* Der Emulator legt sie erst nach einer Weile ein */
        for (versuch = 0; versuch < 4 && s->meldung != TXT_GESPEICHERT; versuch++) {
            stoppuhr();
            platz_klicken(2);
        }
        zeit_melden("Speichern nach dem Wechsel");
        melden("Versuche: %u\n", (unsigned)versuch);
        pruefen((uint8_t)(s->meldung == TXT_GESPEICHERT), "Wieder die richtige Diskette");
        while (s->fenster != EB_FENSTER_KEINES) {
            taste(T_ESC);
        }
        taste(T_S);
        pruefen((uint8_t)(s->plaetze[0].zustand == EB_PLATZ_GUT && s->plaetze[1].zustand == EB_PLATZ_GUT
                          && s->plaetze[2].zustand == EB_PLATZ_GUT),
                "Alle drei Plaetze lesbar");
        while (s->fenster != EB_FENSTER_KEINES) {
            taste(T_ESC);
        }
        melden("Diskettenwechsel geprueft\n");
    }
    /* Ein Spielstand vom Desktop, wenn einer dabei ist */
    if (s->plaetze[0].zustand == EB_PLATZ_GUT) {
        laden(0, 0);
        melden("Pruefsumme STAND1: %08lX\n", (unsigned long)summe());
        bild_pruefen("Spielstand vom Desktop");
    }
}

static void ende_pruefen(void)
{
    weiterspielen();
    taste(T_ESC);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_MENUE), "Esc oeffnet das Menue");
    if (eb_laufwerk_festplatte()) {
        maus_zu((int16_t)(eb_fenster_x(s) + 150), (int16_t)(eb_fenster_y(s) + 126));
        maustaste(2);
        maustaste(0);
        pruefen((uint8_t)!eb_ablauf_schritt(), "Beenden speichert automatisch");
        return;
    }
    im_fenster(150, 126);
    pruefen((uint8_t)!s->beenden, "Nachfrage vor dem Beenden");
    bild_pruefen("Nachfrage");
    maustaste(2);
    maustaste(0);
    pruefen((uint8_t)!eb_ablauf_schritt(), "Spiel beenden");
}

static void sprachwahl_pruefen(void)
{
    uint8_t wahl;
    int16_t x;
    uint8_t ohne;

    /* Ohne Titelbild geht es auch */
    (void)eb_geraet_dateien(1);
    pruefen(eb_laufwerk_umbenennen(eb_leinwand_titelbild(), "WEG.DAT"), "Titelbild umbenennen");
    (void)eb_geraet_dateien(0);
    eb_sprachwahl_start();
    pruefen((uint8_t)(eb_sprachwahl_schritt() == EB_WAHL_OFFEN), "Sprachwahl ohne Titelbild");
    ohne = eb_leinwand_punkt(eb_leinwand_schirm(1), 5, EB_BILD_HOEHE - 5);
    (void)eb_geraet_dateien(1);
    pruefen(eb_laufwerk_umbenennen("WEG.DAT", eb_leinwand_titelbild()), "Titelbild zurueck");
    (void)eb_geraet_dateien(0);
    stoppuhr();
    eb_sprachwahl_start();
    zeit_melden("Titelbild laden");
    pruefen((uint8_t)(eb_sprachwahl_schritt() == EB_WAHL_OFFEN), "Sprachwahl wartet");
    /* Unten steht die Brücke, dieselbe Zeile ist sonst einfarbig */
    for (x = 0; x < 64 && eb_leinwand_punkt(eb_leinwand_schirm(0), x, EB_BILD_HOEHE - 5) == ohne; x++) {
    }
    pruefen((uint8_t)(x < 64), "Titelbild");
    /* Die Maus beginnt in der Mitte */
    paket((int8_t)(eb_sprachwahl_x(1) - EB_BILD_BREITE / 2),
          (int8_t)(eb_sprachwahl_y() - EB_BILD_HOEHE / 2));
    pruefen((uint8_t)(eb_sprachwahl_schritt() == EB_WAHL_OFFEN), "Sprachwahl, Maus");
    if (eb_laufwerk_festplatte()) {
        const uint8_t *schirm = eb_leinwand_schirm(0);
        int16_t y;

        (void)eb_geraet_dateien(1);
        if (eb_geraet_oeffnen("WAHL.IMG", 1)) {
            for (y = 0; y < EB_BILD_HOEHE; y++, schirm += EB_BILD_ZEILE) {
                (void)eb_geraet_schreiben(0, schirm, EB_BILD_ZEILE);
            }
            (void)eb_geraet_schliessen();
        }
        (void)eb_geraet_dateien(0);
    }
    maustaste(2);
    maustaste(0);
    wahl = eb_sprachwahl_schritt();
    pruefen((uint8_t)(wahl == EB_WAHL_ENGLISCH), "Klick auf English");
    eb_geraet_taste_melden(T_EINS, 1);
    eb_geraet_taste_melden(T_EINS, 0);
    do {
        wahl = eb_sprachwahl_schritt();
    } while (wahl == EB_WAHL_OFFEN);
    pruefen((uint8_t)(wahl == EB_WAHL_DEUTSCH), "Taste 1");
    (void)eb_sprachwahl_schritt();
}

static int test(void)
{
    uint32_t frei;

    eb_laufwerk_start();
    if (!eb_geraet_start()) {
        return 1;
    }
    frei = eb_geraet_frei();
    if (!eb_geraet_uebernehmen()) {
        return 1;
    }
    pruefen(eb_geraet_eingaben_pruefen(), "Tastatur und Maus melden sich");
    sprachwahl_pruefen();
    stoppuhr();
    if (!pruefen(eb_ablauf_start(1), "Spielstart")) {
        eb_geraet_freigeben();
        return 1;
    }
    zeit_melden("Spielstart");
    pruefen(s->englisch, "Englisch gewaehlt");
    menue_und_start();
    maus_pruefen();
    erste_strecke();
    fenster_pruefen();
    karten_pruefen();
    reihenfolge_pruefen();
    speichern_pruefen();
    ende_pruefen();
    melden("Langsamstes Verschieben: %u.%u Bilder/s\n", (unsigned)(langsamste / 10),
           (unsigned)(langsamste % 10));
    melden("Langsamstes, nahe Karte: %u.%u Bilder/s\n", (unsigned)(langsamste_nah / 10),
           (unsigned)(langsamste_nah % 10));
    melden("Frei neben dem Programm: %lu Byte\n", (unsigned long)frei);
    melden("%s\nfertig\n", gut ? "Alles in Ordnung" : "Es gab FEHLER");
    bericht_schreiben("TEST.TXT");
    eb_geraet_freigeben();
    eb_laufwerk_ende();
    return 0;
}

int main(void)
{
    (void)eb_geraet_ausfuehren(test);
    eb_geraet_ende(1);
    return 0;
}
