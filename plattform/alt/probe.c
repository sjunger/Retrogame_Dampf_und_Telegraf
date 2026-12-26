/* Machbarkeitsprobe für Phase 5a: Läuft das ganze Spiel auf Amiga 500 und Atari
   ST? Misst Fenster, Karte mit fahrenden Zügen und das Speichern auf Diskette.
   Die Ergebnisse stehen danach auf dem Bildschirm und in PROBE.TXT. */
#include <stdarg.h>
#include <stdio.h>

#include "eb_auslastung.h"
#include "eb_fenster.h"
#include "eb_pruefdaten.h"
#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "geraet.h"
#include "klang.h"
#include "pruefnetz.h"
#include "zelle.h"

#define DATEI_STAND "PROBE.SAV"
#define DATEI_NEU "PROBE.TMP"
#define DATEI_TEXT "PROBE.TXT"

static eb_welt welt;
static eb_spiel spiel;
static char bericht[3600];
static uint16_t bericht_laenge;
static uint8_t gut = 1;
/* Liegt diese Datei auf der Diskette, läuft die Probe im Emulator: Sie sichert
   dann Bilder und schaltet ihn am Ende ab. */
#define DATEI_EMULATOR "EMULATOR"
static uint8_t im_emulator;
/* Und liegt diese darauf, misst sie nur die Karte und kürzer: zum Ausprobieren */
#define DATEI_KURZ "KURZ"
static uint8_t kurz;

static void melden(const char *form, ...)
{
    va_list werte;

    if (bericht_laenge < sizeof(bericht) - 160) {
        va_start(werte, form);
        bericht_laenge = (uint16_t)(bericht_laenge + vsprintf(bericht + bericht_laenge, form, werte));
        va_end(werte);
    }
}

static void pruefen(uint8_t ergebnis, const char *was)
{
    if (!ergebnis) {
        gut = 0;
        melden("FEHLER: %s\n", was);
    }
}

/* --- Stapel: Muster eintragen und nachsehen, wie weit es überschrieben ist --- */

#define MUSTER 0xA5
static uint8_t *stapel_unten;
static uint8_t *stapel_oben;

static void __attribute__((noinline)) stapel_faerben(void)
{
    uint8_t *p;

    stapel_unten = eb_geraet_stapel();
    stapel_oben = eb_stapelzeiger();
    for (p = stapel_unten; p < stapel_oben - 128; p++) {
        *p = MUSTER;
    }
}

static uint32_t stapel_belegt(void)
{
    const uint8_t *p = stapel_unten;

    while (p < stapel_oben && *p == MUSTER) {
        p++;
    }
    return (uint32_t)(stapel_oben - p);
}

/* --- Fenster --- */

typedef struct {
    const char *name;
    uint8_t taste; /* 0 = Fenster einer Stadt */
} fensterprobe;

static void fenster_messen(void)
{
    static const fensterprobe proben[] = {
        {"Stadt", 0},           {"Zuege", EB_TASTE_ZUEGE},       {"Bank", EB_TASTE_BANK},
        {"Boerse", EB_TASTE_BOERSE}, {"Rangliste", EB_TASTE_RANG}, {"Aufgaben", EB_TASTE_AUFGABEN}};
    uint32_t vorher;
    uint8_t i, k;

    eb_geraet_ganzes_bild(1);
    vorher = eb_geraet_ms();
    for (k = 0; k < 10; k++) {
        eb_spiel_leiste_oben(&spiel);
    }
    melden("Leiste oben: %lu ms\n", (unsigned long)(eb_geraet_ms() - vorher) / 10);
    vorher = eb_geraet_ms();
    for (k = 0; k < 10; k++) {
        eb_spiel_bauleiste(&spiel);
    }
    melden("Bauleiste: %lu ms\nFenster zeichnen:", (unsigned long)(eb_geraet_ms() - vorher) / 10);
    for (i = 0; i < sizeof(proben) / sizeof(proben[0]); i++) {
        if (proben[i].taste == 0) {
            eb_fenster_oeffnen(&spiel, EB_FENSTER_STADT, 0, EB_MAX_BAHNHOEFE);
        } else {
            eb_spiel_taste(&spiel, proben[i].taste);
        }
        pruefen((uint8_t)(spiel.fenster != EB_FENSTER_KEINES), proben[i].name);
        vorher = eb_geraet_ms();
        for (k = 0; k < 4; k++) {
            eb_fenster_zeichnen(&spiel);
        }
        melden(" %s %lu ms", proben[i].name, (unsigned long)(eb_geraet_ms() - vorher) / 4);
        eb_fenster_schliessen(&spiel);
    }
    melden("\n");
    eb_geraet_ganzes_bild(0);
}

/* --- Karte mit fahrenden Zügen --- */

static void bild_sichern(const char *name)
{
    static uint8_t zeile[160]; /* zwei Punkte je Byte */
    int16_t x, y;

    if (!im_emulator) {
        return;
    }
    (void)eb_geraet_dateien(1);
    if (eb_geraet_oeffnen(name, 1)) {
        for (y = 0; y < eb_geraet_hoehe; y++) {
            for (x = 0; x < 320; x += 2) {
                zeile[x >> 1] = (uint8_t)((eb_geraet_punkt(x, y) << 4)
                                          | (eb_geraet_punkt((int16_t)(x + 1), y) & 15));
            }
            (void)eb_geraet_schreiben(0, zeile, 160);
        }
        (void)eb_geraet_schliessen();
    }
    (void)eb_geraet_dateien(0);
}

/* Mitte des Ausschnitts dort, wo die meisten Züge nahe beieinander sind */
static void dichteste_stelle(void)
{
    uint8_t i, k;
    uint8_t meiste = 0;
    uint16_t feld = 0;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const uint16_t f = welt.zuege[i].feld;
        uint8_t nahe = 0;

        for (k = 0; k < EB_MAX_ZUEGE; k++) {
            const int16_t dx = (int16_t)((welt.zuege[k].feld & 255) - (f & 255));
            const int16_t dy = (int16_t)((welt.zuege[k].feld >> 8) - (f >> 8));

            nahe = (uint8_t)(nahe + (dx > -9 && dx < 9 && dy > -5 && dy < 5));
        }
        if (nahe > meiste) {
            meiste = nahe;
            feld = f;
        }
    }
    eb_ansicht_zentrieren(&spiel.ansicht, (uint8_t)(feld & 255), (uint8_t)(feld >> 8));
}

/* Die Zeitung hielte das Spiel an */
static void weiterspielen(void)
{
    if (spiel.fenster != EB_FENSTER_KEINES) {
        eb_fenster_schliessen(&spiel);
    }
}

static void fahren(const char *name, uint8_t tempo, int16_t dx, int16_t dy, uint16_t bilder)
{
    uint32_t anfang, dauer, letzte;
    uint32_t ticks = 0;
    uint32_t fahrzeuge = 0;
    uint8_t meiste = 0;
    uint8_t tag = 0;
    uint16_t i;

    bilder = kurz ? (uint16_t)(bilder * 2 / 5) : bilder;
    if (dx == 0 && dy == 0) {
        dichteste_stelle();
    }
    eb_spiel_tempo(&spiel, tempo);
    for (i = 0; i < 3; i++) {
        (void)eb_geraet_bild(&spiel, 1);
    }
    anfang = eb_geraet_ms();
    letzte = anfang;
    for (i = 0; i < bilder; i++) {
        const uint32_t jetzt = eb_geraet_ms();
        uint8_t anzahl;

        weiterspielen();
        ticks += eb_spiel_zeit(&spiel, jetzt - letzte);
        if (spiel.mit_ton) {
            eb_klangwerk_weiter(&spiel, jetzt);
        }
        letzte = jetzt;
        if (i == bilder / 2) { /* zurück, damit der Kartenrand nicht im Weg ist */
            dx = (int16_t)-dx;
            dy = (int16_t)-dy;
        }
        eb_ansicht_schieben(&spiel.ansicht, dx, dy);
        anzahl = eb_geraet_bild(&spiel, (uint8_t)(tag != welt.datum.tag));
        tag = welt.datum.tag;
        fahrzeuge += anzahl;
        meiste = anzahl > meiste ? anzahl : meiste;
    }
    dauer = eb_geraet_ms() - anfang;
    melden("%s: %lu.%lu Bilder/s, %lu.%lu Ticks/s, Fahrzeuge %lu, hoechstens %u\n", name,
           (unsigned long)(bilder * 1000UL / dauer), (unsigned long)(bilder * 10000UL / dauer % 10),
           (unsigned long)(ticks * 1000UL / dauer), (unsigned long)(ticks * 10000UL / dauer % 10),
           (unsigned long)(fahrzeuge / bilder), (unsigned)meiste);
}

/* Das neue Spiel, wie es am Anfang steht: Verschieben ab der ersten Stadt */
static void karte_messen(void)
{
    eb_geraet_karte_neu();
    fahren("Rhein und Ruhr, waagerecht 16, Pause", 0, 16, 0, 60);
    fahren("Rhein und Ruhr, schraeg 16, Pause", 0, 16, 16, 60);
    fahren("Rhein und Ruhr, schraeg 16, einfach", 1, 16, 16, 60);
}

static void zuege_messen(void)
{
    static const char *const stufen[3] = {"nah", "mittel", "weit"};
    uint32_t vorher, nur_kern, mit_oberflaeche;
    uint16_t i;
    uint8_t k;

    pruefen((uint8_t)(eb_welt_anlegen(&welt, (uint32_t)sizeof(welt), 1838, &eb_pruefdaten) != NULL),
            "Pruefwelt");
    welt.datum.jahr = 1900;
    pruefen((uint8_t)pruefnetz_bauen(&welt, 4), "Pruefnetz");
    for (i = 0; i < 400; i++) {
        eb_welt_tick(&welt);
    }
    spiel.mit_ton = eb_geraet_mit_ton();
    spiel.lautstaerke = 3;
    pruefen(eb_spiel_start(&spiel, &welt, 0, 320, eb_geraet_hoehe), "Spielstart");
    vorher = eb_geraet_ms();
    for (i = 0; i < 200; i++) {
        eb_welt_tick(&welt);
    }
    nur_kern = eb_geraet_ms() - vorher;
    eb_spiel_tempo(&spiel, 1);
    vorher = eb_geraet_ms();
    for (i = 0; i < 200; i++) {
        weiterspielen();
        (void)eb_spiel_zeit(&spiel, 100);
    }
    mit_oberflaeche = eb_geraet_ms() - vorher;
    melden("Tick: Kern %lu.%lu ms, mit Oberflaeche %lu.%lu ms\n", (unsigned long)nur_kern / 200,
           (unsigned long)nur_kern / 20 % 10, (unsigned long)mit_oberflaeche / 200,
           (unsigned long)mit_oberflaeche / 20 % 10);

    fahren("nah, steht, einfach", 1, 0, 0, 100);
    bild_sichern("NAH.IMG");
    if (!kurz) {
        fahren("nah, steht, doppelt", 2, 0, 0, 100);
    }
    fahren("nah, steht, vierfach", 3, 0, 0, 100);
    fahren("nah, waagerecht 16, einfach", 1, 16, 0, 100);
    fahren("nah, schraeg 16, Pause", 0, 16, 16, 100);
    fahren("nah, schraeg 16, einfach", 1, 16, 16, 100);
    if (!kurz) {
        fahren("nah, schraeg 16, doppelt", 2, 16, 16, 100);
    }
    for (k = 1; k < 3; k++) {
        eb_spiel_zoom(&spiel, 0);
        eb_geraet_karte_neu();
        vorher = eb_geraet_ms();
        (void)eb_geraet_bild(&spiel, 1);
        melden("Zoomen auf %s: %lu ms\n", stufen[k], (unsigned long)(eb_geraet_ms() - vorher));
        fahren(k == 1 ? "mittel, steht, einfach" : "weit, steht, einfach", 1, 0, 0, 60);
        bild_sichern(k == 1 ? "MITTEL.IMG" : "WEIT.IMG");
        fahren(k == 1 ? "mittel, schraeg 16, einfach" : "weit, schraeg 16, einfach", 1, 16, 16, 60);
    }
}

/* --- Speichern und Laden --- */

static uint32_t gezaehlt;

static uint8_t nur_zaehlen(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    (void)daten;
    gezaehlt += laenge;
    return 1;
}

static void diskette_messen(void)
{
    const uint32_t summe = eb_welt_pruefsumme(&welt);
    uint32_t t0 = eb_geraet_ms();
    uint32_t t1, t2, t3, t4;
    uint8_t ergebnis;

    pruefen((uint8_t)(eb_stand_speichern(&welt, nur_zaehlen, 0) == EB_STAND_OK), "Rechnen");
    t1 = eb_geraet_ms();
    (void)eb_geraet_dateien(1);
    ergebnis = (uint8_t)(eb_geraet_oeffnen(DATEI_NEU, 1)
                         && eb_stand_speichern(&welt, eb_geraet_schreiben, 0) == EB_STAND_OK);
    ergebnis = (uint8_t)(eb_geraet_schliessen() && ergebnis);
    ergebnis = (uint8_t)(ergebnis && eb_geraet_ersetzen(DATEI_NEU, DATEI_STAND));
    t2 = eb_geraet_ms();
    pruefen(ergebnis, "Speichern auf Diskette");
    if (ergebnis) {
        pruefen((uint8_t)(eb_geraet_oeffnen(DATEI_STAND, 0)
                          && eb_stand_pruefen(&eb_pruefdaten, eb_geraet_lesen, 0) == EB_STAND_OK),
                "Spielstand pruefen");
        (void)eb_geraet_schliessen();
        t3 = eb_geraet_ms();
        pruefen((uint8_t)(eb_geraet_oeffnen(DATEI_STAND, 0)
                          && eb_stand_laden(&welt, &eb_pruefdaten, eb_geraet_lesen, 0) == EB_STAND_OK
                          && eb_welt_pruefsumme(&welt) == summe),
                "Laden von Diskette");
        (void)eb_geraet_schliessen();
        t4 = eb_geraet_ms();
        melden("Spielstand: %lu Byte, rechnen %lu ms, speichern %lu ms, pruefen %lu ms, laden %lu ms\n",
               (unsigned long)gezaehlt, (unsigned long)(t1 - t0), (unsigned long)(t2 - t1),
               (unsigned long)(t3 - t2), (unsigned long)(t4 - t3));
        melden("Pruefsumme nach dem Laden: %08lX\n", (unsigned long)eb_welt_pruefsumme(&welt));
    }
    (void)eb_geraet_dateien(0);
    /* Läuft danach alles weiter? */
    for (ergebnis = 0; ergebnis < 5; ergebnis++) {
        eb_welt_tick(&welt);
        (void)eb_geraet_bild(&spiel, 1);
    }
}

/* Die kleine C-Bibliothek verträgt keine langen Texte am Stück */
static void zeilenweise_ausgeben(void)
{
    uint16_t i;

    for (i = 0; i < bericht_laenge; i++) {
        if (bericht[i] == '\n') {
            (void)putchar('\r');
        }
        (void)putchar(bericht[i]);
    }
}

static int probe(void)
{
    const uint32_t frei = eb_geraet_frei();
    uint32_t vorher, neu;

    eb_laufwerk_start();
    im_emulator = eb_geraet_oeffnen(DATEI_EMULATOR, 0);
    if (im_emulator) {
        (void)eb_geraet_schliessen();
        kurz = eb_geraet_oeffnen(DATEI_KURZ, 0);
        if (kurz) {
            (void)eb_geraet_schliessen();
        }
    }
    printf("Messung, Dauer 2 bis 3 Minuten.\nBitte warten ...\n");
    if (!eb_geraet_start()) {
        printf("FEHLER: zu wenig Speicher, frei %lu Byte\n", (unsigned long)frei);
        eb_geraet_ende(im_emulator);
        return 20;
    }
    melden("%s\nFrei beim Start: %lu Byte\nSeit dem Einschalten: %lu ms\n", eb_geraet_name, (unsigned long)frei,
           (unsigned long)eb_geraet_ms());
    vorher = eb_geraet_ms();
    pruefen(eb_spielstand_neue_welt(&welt, &eb_standarddaten, 0, 3, EB_STUFE_LEICHT), "neues Spiel");
    pruefen(eb_spielstand_szenario(&welt, 0), "Szenario");
    neu = eb_geraet_ms() - vorher;
    spiel.mit_ton = eb_geraet_mit_ton();
    spiel.lautstaerke = 3;
    pruefen(eb_spiel_start(&spiel, &welt, 0, 320, eb_geraet_hoehe), "Spielstart");
    melden("Neues Spiel anlegen: %lu ms\n", (unsigned long)neu);
    melden("Frei neben dem Programm: %lu Byte\n", (unsigned long)eb_geraet_frei());
    melden("Davon belegt: Welt %lu, Oberflaeche %lu, Bild %lu Byte. Auslastung braucht %lu\n",
           (unsigned long)sizeof(welt), (unsigned long)sizeof(spiel),
           (unsigned long)eb_geraet_bildspeicher(), (unsigned long)sizeof(eb_auslastung));

    if (!eb_geraet_uebernehmen()) {
        printf("FEHLER: kein Farbmonitor\n");
        eb_geraet_ende(im_emulator);
        return 20;
    }
    neu = eb_geraet_anzeige_pruefen();
    melden("Anzeige: %s (%u)\n", neu == 0 ? "in Ordnung" : "FEHLER", (unsigned)neu);
    pruefen((uint8_t)(neu == 0), "Anzeige");
    stapel_faerben();
    if (!kurz) {
        fenster_messen();
    }
    karte_messen();
    zuege_messen();
    if (!kurz) {
        diskette_messen();
    }
    melden("Stapel: %lu von %lu Byte\n", (unsigned long)stapel_belegt(),
           (unsigned long)(stapel_oben - stapel_unten));
    eb_geraet_freigeben();

    melden("%s\nfertig\n", gut ? "Alles in Ordnung" : "Es gab FEHLER");
    zeilenweise_ausgeben();
    (void)eb_geraet_dateien(1);
    if (eb_geraet_oeffnen(DATEI_TEXT, 1)) {
        (void)eb_geraet_schreiben(0, (const uint8_t *)bericht, bericht_laenge);
        (void)eb_geraet_schliessen();
    }
    (void)eb_geraet_dateien(0);
    eb_laufwerk_ende();
    eb_geraet_ende(im_emulator);
    return 0;
}

int main(void)
{
    return eb_geraet_ausfuehren(probe);
}
