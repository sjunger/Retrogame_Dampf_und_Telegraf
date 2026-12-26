/* Dauerlauf für die Abnahme von Phase 5a und 5b: das ganze Szenario von 1838 bis 1914
   mit dem echten Spiel, seinen Fenstern, Zeitungen und Spielständen. Die Befehle
   stammen aus LAUF.DAT, mitgeschrieben am Desktop von werkzeuge/mitschnitt.c.
   Zu jedem Jahresbeginn muss die Prüfsumme dieselbe sein wie dort.

   Dazwischen läuft die Zeit so schnell, wie das Gerät rechnen kann. Einmal in
   zehn Jahren läuft das Spiel einige Sekunden ganz normal, und das Bild wird in
   allen Zoomstufen und Fenstern geprüft. Ergebnis in LAUF.TXT. */
#include <string.h>

#include "ablauf.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_kalender.h"
#include "eb_menue.h"
#include "eb_spielstand.h"
#include "eb_szenario.h"
#include "geraet.h"
#include "leinwand.h"
#include "pruefhilfe.h"
#include "tastencodes.h"

#define ERGEBNIS "LAUF.TXT"
#define TEMPO eb_geraet_tempo                      /* das höchste auf diesem Gerät */
#define TICK_MS (100 >> (eb_geraet_tempo - 1)) /* so lange dauert ein Tick dabei */
#define LADEN 1876     /* in diesem Jahr wird gespeichert und neu geladen */
#define STOCKT_MS 250
#define ART_SUMME 0
#define ART_ENDE 255
#define ABSTAND 25     /* so viele Ticks kann ein Bild höchstens überspringen */
#define ECHTZEIT 50    /* Ticks im normalen Spiel, einfach sind das 5 Sekunden, und in jedem Tempo */
#define FAHRT 15       /* so viele Bilder hin und zurück beim Verschieben */
#define FAHRT_TICKS 150 /* mehr vergehen dabei nicht, auch bei 2 Bildern je Sekunde */

#define s (&eb_ablauf_spiel)

static uint8_t mitschnitt[42000] __attribute__((aligned(2)));
static uint16_t mitschnitt_laenge, stelle;
static uint8_t zeitungen, etappen, auswertungen;
static uint16_t falsche_summen;

static uint8_t mitschnitt_laden(void)
{
    (void)eb_geraet_dateien(1);
    if (eb_geraet_oeffnen("LAUF.DAT", 0)) {
        mitschnitt_laenge = eb_geraet_lesen(0, mitschnitt, sizeof(mitschnitt));
        (void)eb_geraet_schliessen();
    }
    (void)eb_geraet_dateien(0);
    return (uint8_t)(mitschnitt_laenge > 3 && mitschnitt_laenge < sizeof(mitschnitt)
                     && mitschnitt[mitschnitt_laenge - 1] == ART_ENDE);
}

/* --- Stapel: Muster eintragen und nachsehen, wie weit es überschrieben ist --- */

#define MUSTER 0xA5
static uint8_t *stapel_unten, *stapel_oben;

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

/* --- Bilder --- */

/* Zeichnet, ohne dass die Zeit läuft */
static void zeichnen(uint8_t anzahl)
{
    eb_spiel_tempo(s, EB_TEMPO_PAUSE);
    (void)schritt(anzahl);
}

static uint32_t bildsumme(uint8_t nummer)
{
    uint8_t *schirm = eb_leinwand_schirm(nummer);
    const uint32_t *p = (const uint32_t *)(const void *)schirm;
    uint32_t summe_neu = 0;
    uint16_t i;

    eb_leinwand_rand_leeren(schirm);
    for (i = 0; i < (uint16_t)((uint32_t)EB_BILD_HOEHE * EB_BILD_ZEILE / 4); i++) {
        summe_neu = (summe_neu << 1 | summe_neu >> 31) ^ p[i];
    }
    return summe_neu;
}

/* Beide Bildspeicher müssen gleich sein und so aussehen wie ganz neu gezeichnet */
static void bild_pruefen(const char *wo)
{
    uint32_t vorher;

    zeichnen(DURCHGANG);
    vorher = bildsumme(0);
    if (vorher != bildsumme(1)) {
        gut = 0;
        melden("FEHLER: %u %s: Die beiden Bildspeicher sind verschieden\n",
               (unsigned)s->welt->datum.jahr, wo);
    }
    eb_spielbild_alles_neu();
    zeichnen(3);
    if (vorher != bildsumme(0)) {
        gut = 0;
        melden("FEHLER: %u %s: Das Bild war nicht auf dem neuesten Stand\n",
               (unsigned)s->welt->datum.jahr, wo);
    }
}

static void alles_ansehen(void)
{
    static const uint8_t tasten[] = {T_F, T_O, T_R, T_T, T_E};
    static const char *const namen[] = {"Bank", "Boerse", "Rangliste", "Zuege", "Aufgaben"};
    uint8_t i;

    bild_pruefen("Karte nah");
    taste(T_MINUS);
    bild_pruefen("Karte mittel");
    taste(T_K);
    while (s->overlay != 0) {
        bild_pruefen("Zusatzkarte");
        taste(T_K);
    }
    taste(T_MINUS);
    bild_pruefen("Karte weit");
    taste(T_PLUS);
    taste(T_PLUS);
    for (i = 0; i < sizeof(tasten); i++) {
        taste(tasten[i]);
        pruefen((uint8_t)(s->fenster != EB_FENSTER_KEINES), namen[i]);
        bild_pruefen(namen[i]);
        while (s->fenster != EB_FENSTER_KEINES && s->fenster != EB_FENSTER_MENUE) {
            taste(T_ESC);
        }
    }
}

/* --- Zeit --- */

static uint32_t rechenzeit;  /* seit dem letzten Bericht */
static uint32_t langsamster; /* Tick */
static uint32_t langsamster_wann;
static uint16_t ruckler; /* Ticks, bei denen das Spiel sichtbar stockt */
static uint16_t gerechnet;

/* Zeitung, Etappe und Auswertung zeigen und wieder schließen */
static void fenster_schliessen(void)
{
    while (s->fenster >= EB_FENSTER_MENUE) {
        zeitungen = (uint8_t)(zeitungen + (s->fenster == EB_FENSTER_ZEITUNG));
        etappen = (uint8_t)(etappen + (s->fenster == EB_FENSTER_ETAPPE));
        auswertungen = (uint8_t)(auswertungen + (s->fenster == EB_FENSTER_ZIEL));
        if (s->welt->datum.jahr % 10 == 0 || s->fenster != EB_FENSTER_ZEITUNG) {
            bild_pruefen("Zeitung oder Auswertung");
        } else {
            zeichnen(1);
        }
        taste(T_ESC);
    }
}

static void ein_tick(void)
{
    const uint8_t speichert = (uint8_t)(!s->ablage->ohne_auto
                                        && (s->welt->tick + 1) % EB_TICKS_PRO_JAHR == 0);
    const uint32_t beginn = eb_geraet_ms();
    uint32_t dauer;

    eb_spiel_tempo(s, TEMPO);
    (void)eb_spiel_zeit(s, (uint32_t)(TICK_MS - s->rest_ms));
    if (!speichert) { /* sonst zählt die Festplatte mit */
        dauer = eb_geraet_ms() - beginn;
        rechenzeit += dauer;
        if (dauer > langsamster) {
            langsamster = dauer;
            langsamster_wann = s->welt->tick;
        }
        ruckler = (uint16_t)(ruckler + (dauer > STOCKT_MS));
        gerechnet++;
    }
    (void)eb_geraet_dateien(0);
    fenster_schliessen();
}

/* Das Spiel, wie es der Spieler erlebt, die Karte steht */
static void echtzeit(uint8_t tempo, const char *name)
{
    const uint32_t anfang = s->welt->tick;
    const uint32_t bis = anfang + ECHTZEIT;
    uint32_t beginn, dauer;
    uint16_t bilder = 0;

    zeichnen(3);
    eb_spiel_tempo(s, tempo);
    beginn = eb_geraet_ms();
    while (s->welt->tick < bis && s->fenster < EB_FENSTER_MENUE) {
        (void)schritt(1);
        bilder++;
    }
    dauer = eb_geraet_ms() - beginn;
    eb_spiel_tempo(s, EB_TEMPO_PAUSE);
    dauer = dauer > 0 ? dauer : 1;
    melden("  Spiel, %s: %lu Ticks und %u.%u Bilder je Sekunde\n", name,
           (unsigned long)((s->welt->tick - anfang) * 1000 / dauer),
           (unsigned)((uint32_t)bilder * 1000 / dauer),
           (unsigned)((uint32_t)bilder * 10000 / dauer % 10));
}

/* Die nahe Karte schräg hin und zurück, während das Spiel läuft */
static void verschieben(void)
{
    static const uint8_t pfeile[2][2] = {{T_RECHTS, T_RUNTER}, {T_LINKS, T_HOCH}};
    uint32_t beginn, dauer;
    uint8_t i;

    zeichnen(3);
    eb_spiel_tempo(s, 1);
    beginn = eb_geraet_ms();
    for (i = 0; i < 2; i++) {
        eb_geraet_taste_melden(pfeile[i][0], 1);
        eb_geraet_taste_melden(pfeile[i][1], 1);
        (void)schritt(FAHRT);
        eb_geraet_taste_melden(pfeile[i][0], 0);
        eb_geraet_taste_melden(pfeile[i][1], 0);
    }
    dauer = eb_geraet_ms() - beginn;
    eb_spiel_tempo(s, EB_TEMPO_PAUSE);
    (void)schritt(1);
    melden("  Karte schraeg verschieben, einfach: %u.%u Bilder je Sekunde\n",
           (unsigned)(2000UL * FAHRT / dauer), (unsigned)(20000UL * FAHRT / dauer % 10));
}

static void bericht(void)
{
    uint16_t zuege = 0;
    uint16_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zuege = (uint16_t)(zuege + (s->welt->zuege[i].besitzer != 0));
    }
    melden("%u: %u Zuege, Tick im Mittel %lu.%lu ms, laengster %lu ms (Tick %lu), %u ueber %u ms\n",
           (unsigned)s->welt->datum.jahr, (unsigned)zuege,
           (unsigned long)(rechenzeit / gerechnet),
           (unsigned long)(rechenzeit * 10 / gerechnet % 10), (unsigned long)langsamster,
           (unsigned long)langsamster_wann, (unsigned)ruckler, STOCKT_MS);
    rechenzeit = 0;
    langsamster = 0;
    ruckler = 0;
    gerechnet = 0;
}

/* --- Spielstände --- */

static void speichern(uint8_t platz)
{
    uint32_t beginn;

    eb_spiel_tempo(s, EB_TEMPO_PAUSE);
    taste(T_S);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_SPEICHERN), "Fenster Speichern");
    beginn = eb_geraet_ms();
    platz_klicken(platz);
    melden("  Speichern: %lu ms\n", (unsigned long)(eb_geraet_ms() - beginn));
    pruefen((uint8_t)(s->plaetze[platz].zustand == EB_PLATZ_GUT && !s->geaendert), "Speichern");
    while (s->fenster != EB_FENSTER_KEINES) {
        taste(T_ESC);
    }
}

static void speichern_und_laden(void)
{
    const uint32_t vorher = summe();
    uint32_t beginn;

    speichern(0);
    /* Verändert die Welt, damit das Laden etwas zu tun hat */
    s->welt->firmen[0].kasse ^= 0x55;
    s->welt->tick ^= 1;
    pruefen((uint8_t)(summe() != vorher), "Spielwelt veraendert");
    beginn = eb_geraet_ms();
    laden(0, 0);
    melden("  Laden mit Menue: %lu ms\n", (unsigned long)(eb_geraet_ms() - beginn));
    pruefen((uint8_t)(summe() == vorher), "Geladen ist derselbe Stand");
    eb_spiel_tempo(s, EB_TEMPO_PAUSE);
}

/* --- Mitschnitt --- */

static uint16_t zahl16(void)
{
    const uint16_t z = (uint16_t)(mitschnitt[stelle] << 8 | mitschnitt[stelle + 1]);

    stelle = (uint16_t)(stelle + 2);
    return z;
}

static void befehl(uint8_t art)
{
    static eb_befehl b;
    uint8_t ergebnis;

    b.tick = s->welt->tick;
    b.firma = 0;
    b.art = art;
    b.x = mitschnitt[stelle++];
    b.y = mitschnitt[stelle++];
    b.richtung = mitschnitt[stelle++];
    b.laenge = mitschnitt[stelle++];
    b.nummer = mitschnitt[stelle++];
    b.wert = mitschnitt[stelle++];
    b.anzahl = mitschnitt[stelle++];
    memset(b.liste, 0, sizeof(b.liste));
    if (b.anzahl <= EB_MAX_LISTE) {
        memcpy(b.liste, mitschnitt + stelle, b.anzahl);
        stelle = (uint16_t)(stelle + b.anzahl);
    }
    ergebnis = eb_welt_befehl(s->welt, &b);
    if (ergebnis != EB_OK) {
        gut = 0;
        melden("FEHLER: Tick %lu: Befehl %u abgelehnt (%u)\n", (unsigned long)s->welt->tick,
               (unsigned)art, (unsigned)ergebnis);
    }
}

static void spielen(void)
{
    uint8_t ansehen = 0; /* 1 = Bilder und normales Spiel sind bald wieder dran */
    uint16_t jahr = 0;

    while (stelle < mitschnitt_laenge) {
        const uint32_t ziel = s->welt->tick + zahl16();
        const uint8_t art = mitschnitt[stelle++];

        if (ansehen && ziel - s->welt->tick > (uint32_t)TEMPO * (ECHTZEIT + ABSTAND) + FAHRT_TICKS) {
            alles_ansehen();
            echtzeit(1, "einfach");
            echtzeit(2, "doppelt");
            if (TEMPO == 3) {
                echtzeit(3, "vierfach");
            }
            verschieben();
            ansehen = 0;
        }
        while (s->welt->tick < ziel) {
            ein_tick();
        }
        if (art == ART_ENDE) {
            return;
        }
        if (art != ART_SUMME) {
            befehl(art);
            continue;
        }
        jahr = s->welt->datum.jahr;
        {
            const uint32_t oben = zahl16();
            const uint32_t soll = oben << 16 | zahl16();

            if (summe() != soll) {
                gut = 0;
                if (falsche_summen++ == 0) {
                    melden("FEHLER: Pruefsumme %u weicht ab\n", (unsigned)jahr);
                }
            }
        }
        if (!s->ablage->ohne_auto && jahr > 1838) {
            pruefen((uint8_t)!s->auto_fehler, "Automatisch gespeichert");
        }
        if (jahr % 10 == 4 || jahr == eb_szenario_zieljahr(s->welt)) {
            bericht();
            ansehen = 1;
            if (eb_laufwerk_festplatte()) {
                bericht_schreiben(ERGEBNIS); /* falls der Lauf später hängt */
            }
        }
        if (jahr == LADEN) {
            speichern_und_laden();
        }
    }
}

static int lauf(void)
{
    uint32_t frei, beginn;
    uint16_t ende;

    eb_laufwerk_start();
    if (!eb_geraet_start()) {
        return 1;
    }
    frei = eb_geraet_frei();
    if (!eb_geraet_uebernehmen()) {
        return 1;
    }
    stapel_faerben();
    if (!pruefen(eb_ablauf_start(0), "Spielstart")) {
        eb_geraet_freigeben();
        return 1;
    }
    beginn = eb_geraet_ms();
    (void)schritt(2);
    if (pruefen(mitschnitt_laden(), "LAUF.DAT lesen")) {
        im_fenster(150, 66); /* Neues Spiel, voreingestellt: drei Gegner, Leicht */
        eb_spiel_tempo(s, EB_TEMPO_PAUSE);
        pruefen((uint8_t)(s->fenster == EB_FENSTER_ETAPPE && s->welt->tick == 0), "Neues Spiel");
        taste(T_ESC);
        ende = eb_szenario_zieljahr(s->welt);
        spielen();
        pruefen((uint8_t)(s->welt->datum.jahr == ende + 1), "Die Zeit laeuft bis nach dem Ende");
        pruefen((uint8_t)(zeitungen > ende - 1840 && zeitungen <= ende - 1838 + 1),
                "Jedes Jahr eine Zeitung");
        pruefen((uint8_t)(etappen == EB_ETAPPEN), "Drei Etappen");
        pruefen((uint8_t)(auswertungen == 1), "Eine Auswertung");
        pruefen((uint8_t)(falsche_summen == 0), "Alle Pruefsummen wie am Desktop");
        speichern(1);
        melden("Ende: %lu Ticks, %u Zeitungen, %u Etappen, %u Punkte, Platz %u\n",
               (unsigned long)s->welt->tick, (unsigned)zeitungen, (unsigned)etappen,
               (unsigned)eb_szenario_punkte(s->welt), (unsigned)s->welt->firmen[0].platz);
        melden("Pruefsumme STAND2: %08lX\n", (unsigned long)summe());
    }
    melden("Dauer: %lu s\n", (unsigned long)((eb_geraet_ms() - beginn) / 1000));
    melden("Stapel: %lu von %lu Byte\n", (unsigned long)stapel_belegt(),
           (unsigned long)(stapel_oben - stapel_unten));
    melden("Frei neben dem Programm: %lu Byte\n", (unsigned long)frei);
    melden("%s\nfertig\n", gut ? "Alles in Ordnung" : "Es gab FEHLER");
    bericht_schreiben(ERGEBNIS);
    eb_geraet_freigeben();
    eb_laufwerk_ende();
    return 0;
}

int main(void)
{
    (void)eb_geraet_ausfuehren(lauf);
    eb_geraet_ende(1);
    return 0;
}
