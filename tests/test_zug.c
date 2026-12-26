/* Tests für Züge, Fahrplan, Wegsuche und Ausweichstellen */
#include <stdio.h>
#include <string.h>

#include "eb_ausweiche.h"
#include "eb_pruefdaten.h"
#include "eb_zug.h"
#include "pruefnetz.h"
#include "test_kern.h"

#define tue pruefnetz_befehl

static uint8_t zugbefehl(eb_welt *w, uint8_t firma, uint8_t art, uint8_t nummer, uint8_t anzahl,
                         uint8_t a, uint8_t b, uint8_t c)
{
    eb_befehl befehl = {0};

    befehl.tick = w->tick;
    befehl.firma = firma;
    befehl.art = art;
    befehl.nummer = nummer;
    befehl.anzahl = anzahl;
    befehl.liste[0] = a;
    befehl.liste[1] = b;
    befehl.liste[2] = c;
    return eb_welt_befehl(w, &befehl);
}

static uint8_t kaufen(eb_welt *w, uint8_t firma, uint8_t x, uint8_t y, uint8_t lokart)
{
    eb_befehl b = {0};

    b.tick = w->tick;
    b.firma = firma;
    b.art = EB_BEFEHL_ZUG_KAUFEN;
    b.x = x;
    b.y = y;
    b.wert = lokart;
    return eb_welt_befehl(w, &b);
}

/* Ebene mit Strecke von (10,50) nach (50,50), Bahnhöfe 0 und 1 an den Enden */
static eb_welt *teststrecke(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1, &eb_pruefdaten);

    memset(w->karte.gelaende, EB_EBENE, EB_KARTE_FELDER);
    w->anzahl_staedte = 0; /* hier geht es nur ums Fahren */
    tue(w, 0, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    tue(w, 1, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    tue(w, 0, EB_BEFEHL_GLEIS, 10, 50, 2, 40);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 10, 50, 0, 0);
    tue(w, 0, EB_BEFEHL_BAHNHOF, 50, 50, 0, 0);
    return w;
}

/* Zweites Gleis von (x, y) nach (x + breite, y), hoehe Felder oberhalb */
static void nebengleis(eb_welt *w, uint8_t x, uint8_t y, uint8_t breite, uint8_t hoehe)
{
    tue(w, 0, EB_BEFEHL_GLEIS, x, y, 1, hoehe);
    tue(w, 0, EB_BEFEHL_GLEIS, (uint8_t)(x + hoehe), (uint8_t)(y - hoehe), 2,
        (uint8_t)(breite - 2 * hoehe));
    tue(w, 0, EB_BEFEHL_GLEIS, (uint8_t)(x + breite - hoehe), (uint8_t)(y - hoehe), 3, hoehe);
}

static uint8_t signal_da(const eb_welt *w, uint8_t x, uint8_t y)
{
    return eb_karte_ausweichstelle(&w->karte, eb_karte_feld(x, y));
}

/* Ticks, bis der Zug im Bahnhof hält. 100000 = kommt nicht an */
static int fahrzeit(eb_welt *w, uint8_t zug, uint8_t bahnhof)
{
    int ticks = 0;

    while (ticks < 100000
           && !(w->zuege[zug].zustand == EB_ZUG_HAELT
                && w->zuege[zug].feld == w->bahnhoefe[bahnhof].feld)) {
        eb_welt_tick(w);
        ticks++;
    }
    return ticks;
}

/* Folgt ein Zug einem anderen, gehören ihm die Felder bis zu diesem */
int belegung_stimmt(const eb_welt *w)
{
    static uint8_t gesehen[EB_KARTE_FELDER];
    int belegt = 0;
    int gut = 1;
    uint32_t i;

    memset(gesehen, 0, sizeof(gesehen));
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *z = &w->zuege[i];
        uint16_t feld;
        int schritte = 0;

        if (z->besitzer == 0 || z->zustand != EB_ZUG_FAEHRT) {
            continue;
        }
        if (z->belegt) {
            gut = gut && eb_karte_belegt(&w->karte, z->feld) && !gesehen[z->feld];
            gesehen[z->feld] = 1;
            belegt++;
        }
        if (z->vorn != 0) {
            const eb_zug *vorn = &w->zuege[z->vorn - 1];

            gut = gut && vorn->hinten == i + 1 && vorn->bis == z->bis
                  && z->abstand >= w->daten->telegraf_abstand;
        }
        for (feld = z->naechstes; feld != z->bis && gut; schritte++) {
            if (z->vorn != 0 && feld == w->zuege[z->vorn - 1].feld) {
                gut = schritte + 1 == z->abstand;
                break;
            }
            gut = eb_karte_belegt(&w->karte, feld) && !gesehen[feld] && schritte < 1000;
            gesehen[feld] = 1;
            belegt++;
            feld = eb_karte_nachbar(feld, eb_karte_wegrichtung(&w->karte, feld));
        }
    }
    for (i = 0; i < EB_KARTE_FELDER; i++) {
        belegt -= eb_karte_belegt(&w->karte, (uint16_t)i);
    }
    return gut && belegt == 0;
}

/* Das laufend gepflegte Netz muss dem neu aufgebauten gleichen */
static int netz_stimmt(const eb_welt *w)
{
    static eb_netz neu;

    return eb_netz_aufbauen(&neu, &w->karte) && neu.anzahl == w->netz.anzahl
           && memcmp(neu.feld, w->netz.feld, neu.anzahl * sizeof(neu.feld[0])) == 0;
}

static void test_fahren(void)
{
    eb_welt *w = teststrecke();
    int32_t kasse = w->firmen[0].kasse;
    const eb_lokart *lok = &eb_pruefdaten.lokarten[0];
    int hin, i;

    pruefe(kaufen(w, 0, 10, 50, 4) == EB_NICHT_IM_ANGEBOT && kaufen(w, 0, 11, 50, 0) == EB_KEIN_BAHNHOF
               && kaufen(w, 1, 10, 50, 0) == EB_FREMDER_BESITZ
               && kaufen(w, 0, 10, 50, 99) == EB_FALSCHER_WERT,
           "Zug: Kauf nur im Angebot und im eigenen Bahnhof");
    pruefe(kaufen(w, 0, 10, 50, 0) == EB_OK && w->firmen[0].kasse == kasse - 8000,
           "Zug: gekauft und bezahlt");
    kasse = w->firmen[0].kasse;
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_WAGEN, 0, 2, 2, 2, 0) == EB_OK
               && w->firmen[0].kasse == kasse - 800 && w->zuege[0].last == 12,
           "Wagen: zwei Kohlewagen kosten 800 Taler und wiegen leer 12 Tonnen");
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_WAGEN, 0, 3, 0, 2, 2) == EB_OK
               && w->firmen[0].kasse == kasse - 1400,
           "Wagen: nur der neue Postwagen kostet");
    zugbefehl(w, 0, EB_BEFEHL_ZUG_WAGEN, 0, 1, 2, 0, 0);
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 1, 1, 0, 0) == EB_FALSCHER_FAHRPLAN
               && zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 3, 0, 1, 0) == EB_FALSCHER_FAHRPLAN
               && zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 0, 7, 0) == EB_FALSCHER_FAHRPLAN
               && zugbefehl(w, 1, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 0, 1, 0) == EB_KEIN_ZUG,
           "Fahrplan: ein Halt, doppelter Halt, fehlender Bahnhof, fremder Zug");
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0) == EB_OK
               && w->zuege[0].zustand == EB_ZUG_FAEHRT,
           "Fahrplan: der Zug fährt sofort los");
    pruefe(belegung_stimmt(w) && eb_karte_belegt(&w->karte, eb_karte_feld(49, 50)),
           "Strecke: bis zum nächsten Bahnhof belegt");

    /* 40 Felder bei 30 km/h und 4/256 Feld je Tick und km/h: 10240 / 120 */
    hin = fahrzeit(w, 0, 1);
    pruefe(hin == 86, "Fahrzeit: 40 Felder mit 30 km/h dauern 86 Ticks");
    pruefe(belegung_stimmt(w) && !eb_karte_belegt(&w->karte, eb_karte_feld(30, 50)),
           "Strecke: nach der Ankunft wieder frei");
    for (i = 0; w->zuege[0].zustand == EB_ZUG_HAELT && i < 100; i++) {
        eb_welt_tick(w);
    }
    pruefe(i == 8 && fahrzeit(w, 0, 0) == 86, "Aufenthalt: zwei Tage, dann geht es zurück");

    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, 50, 50, 0, 0) == EB_IM_FAHRPLAN
               && tue(w, 0, EB_BEFEHL_BAHNHOF_ABRISS, 10, 50, 0, 0) == EB_ZUG_IM_WEG,
           "Abriss: Bahnhof mit Zug oder im Fahrplan bleibt stehen");
    for (i = 0; w->zuege[0].zustand == EB_ZUG_HAELT && i < 100; i++) {
        eb_welt_tick(w);
    }
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 30, 50, 2, 1) == EB_ZUG_IM_WEG
               && zugbefehl(w, 0, EB_BEFEHL_ZUG_VERKAUFEN, 0, 0, 0, 0, 0) == EB_ZUG_UNTERWEGS,
           "Abriss: nicht vor einem fahrenden Zug, Verkauf nur im Bahnhof");
    fahrzeit(w, 0, 1);
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 30, 50, 2, 1) == EB_OK, "Abriss: hinter ihm schon");
    for (i = 0; i < 50; i++) {
        eb_welt_tick(w);
    }
    pruefe(w->zuege[0].zustand == EB_ZUG_OHNE_WEG, "Weg: ohne Gleis wartet der Zug");
    tue(w, 0, EB_BEFEHL_GLEIS, 30, 50, 2, 1);
    pruefe(fahrzeit(w, 0, 0) < 100, "Weg: nach der Reparatur fährt er weiter");
    kasse = w->firmen[0].kasse;
    pruefe(zugbefehl(w, 0, EB_BEFEHL_ZUG_VERKAUFEN, 0, 0, 0, 0, 0) == EB_OK
               && w->firmen[0].kasse == kasse + 4200 && w->zuege[0].besitzer == 0,
           "Verkauf: die Hälfte von Lok und Wagen kommt zurück");

    pruefe(eb_zug_tempo(&eb_pruefdaten, lok, 60, 0) == 30 && eb_zug_tempo(&eb_pruefdaten, lok, 120, 0) == 15
               && eb_zug_tempo(&eb_pruefdaten, lok, 60, 1) == 15
               && eb_zug_tempo(&eb_pruefdaten, lok, 30, 1) == 30
               && eb_zug_tempo(&eb_pruefdaten, lok, 800, 15) == 3,
           "Tempo: Last und Steigung bremsen, ganz stehen bleibt niemand");
}

/* Zwei Züge pendeln gegeneinander über Ausweichstellen dieser Breite. Ergebnis:
   Ankünfte des Zuges, der seltener ankommt. links: Ticks auf dem falschen Gleis,
   zugleich: Ticks, in denen Wagen beider Züge auf demselben Feld stehen */
#define SPUR 6 /* Felder, so weit reichen acht Wagen */
static int pendeln(uint8_t breite, uint8_t wagen, int unten, int *links, int *zugleich)
{
    eb_welt *w = teststrecke();
    uint16_t spur[2][SPUR] = {{0}};
    int ankuenfte[2] = {0, 0};
    uint8_t halt[2] = {0, 0};
    uint8_t x, z;
    int i, k, n;

    for (x = 16; x + breite < 48; x = (uint8_t)(x + breite + 6)) {
        if (unten) {
            tue(w, 0, EB_BEFEHL_GLEIS, x, 50, 3, 1);
            tue(w, 0, EB_BEFEHL_GLEIS, (uint8_t)(x + 1), 51, 2, (uint8_t)(breite - 2));
            tue(w, 0, EB_BEFEHL_GLEIS, (uint8_t)(x + breite - 1), 51, 1, 1);
        } else {
            nebengleis(w, x, 50, breite, 1);
        }
        tue(w, 0, EB_BEFEHL_AUSWEICHE, x, 50, 0, 0);
    }
    for (z = 0; z < 2; z++) {
        eb_befehl b = {0};

        kaufen(w, 0, z == 0 ? 10 : 50, 50, 0);
        b.tick = w->tick;
        b.art = EB_BEFEHL_ZUG_WAGEN;
        b.nummer = z;
        b.anzahl = wagen;
        (void)eb_welt_befehl(w, &b);
        zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, z, 2, (uint8_t)(1 - z), z, 0);
    }
    *links = *zugleich = 0;
    for (i = 0; i < 20000; i++) {
        eb_welt_tick(w);
        for (z = 0; z < 2; z++) {
            const eb_zug *zug = &w->zuege[z];
            const uint8_t reihe = (uint8_t)(zug->feld >> 8);

            if (zug->feld != spur[z][0]) {
                memmove(&spur[z][1], &spur[z][0], sizeof(spur[z]) - sizeof(spur[z][0]));
                spur[z][0] = zug->feld;
            }
            ankuenfte[z] += zug->halt != halt[z];
            halt[z] = zug->halt;
            /* Nach Osten ist rechts unten, nach Westen oben */
            if (zug->zustand == EB_ZUG_FAEHRT && w->karte.gleise[zug->feld] == 0x44
                && (w->karte.gleise[eb_karte_feld((uint8_t)(zug->feld & 255),
                                                  (uint8_t)(unten ? 101 - reihe : 99 - reihe))]
                    == 0x44)) {
                *links += (zug->richtung == 2) != (reihe == (unten ? 51 : 50));
            }
        }
        for (k = 0; k < SPUR; k++) {
            for (n = 0; n < SPUR; n++) {
                /* Nicht am Bahnhof, und nicht auf der Weiche: Gezeichnet wartet der
                   Zug ein Stück davor */
                if (spur[0][k] == spur[1][n] && (spur[0][k] & 255) > 16
                    && (spur[0][k] & 255) < 44 && !eb_karte_ausweichstelle(&w->karte, spur[0][k])) {
                    ++*zugleich;
                    k = n = SPUR;
                }
            }
        }
    }
    return ankuenfte[0] < ankuenfte[1] ? ankuenfte[0] : ankuenfte[1];
}

static void test_rechts(void)
{
    int links[4], zugleich[4], ankuenfte[4];

    ankuenfte[0] = pendeln(6, 8, 0, &links[0], &zugleich[0]);
    ankuenfte[1] = pendeln(6, 8, 1, &links[1], &zugleich[1]);
    ankuenfte[2] = pendeln(4, 2, 0, &links[2], &zugleich[2]);
    ankuenfte[3] = pendeln(4, 8, 0, &links[3], &zugleich[3]);
    printf("   (Ankünfte %d %d %d %d, links %d %d %d %d, zugleich %d %d %d %d)\n", ankuenfte[0],
           ankuenfte[1], ankuenfte[2], ankuenfte[3], links[0], links[1], links[2], links[3],
           zugleich[0], zugleich[1], zugleich[2], zugleich[3]);
    pruefe(links[0] == 0 && links[1] == 0 && links[2] == 0 && links[3] == 0,
           "Ausweichstelle: Züge fahren immer rechts, auf beiden Seiten der Strecke");
    pruefe(zugleich[0] == 0 && zugleich[1] == 0,
           "Ausweichstelle: keine Wagen beider Züge auf demselben Feld, auch nicht mit acht");
    pruefe(ankuenfte[0] > 50 && ankuenfte[3] > 20,
           "Ausweichstelle: ein zu langer Zug kommt langsamer durch, bleibt aber nicht stecken");
}

static void test_wege(void)
{
    eb_welt *w = teststrecke();
    int zeit, i;
    uint8_t x;

    /* Umweg über Norden, kürzer als die lange Schleife im Süden */
    tue(w, 0, EB_BEFEHL_GLEIS, 20, 50, 1, 5);
    tue(w, 0, EB_BEFEHL_GLEIS, 25, 45, 2, 5);
    tue(w, 0, EB_BEFEHL_GLEIS, 30, 45, 3, 5);
    kaufen(w, 0, 10, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    pruefe(fahrzeit(w, 0, 1) == 86, "Wegsuche: der kürzere, gerade Weg gewinnt");
    tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 25, 50, 2, 1);
    zeit = fahrzeit(w, 0, 0);
    /* 30 gerade und 10 schräge Stücke: (30 * 256 + 10 * 362) / 120, dazu 8 Ticks Halt */
    pruefe(zeit == 103, "Wegsuche: nach einem Abriss über den Umweg");

    /* Berg: eine Stufe hinauf, eine hinunter */
    w = teststrecke();
    w->karte.gelaende[eb_karte_feld(30, 50)] = (1 << 4) | EB_HUEGEL;
    kaufen(w, 0, 10, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_WAGEN, 0, 3, 2, 2, 2);
    /* Von Hand beladen, das Gewicht rechnet der Kern beim Abfahren aus */
    memset(w->zuege[0].ladung, 100, 3);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    zeit = fahrzeit(w, 0, 1);
    pruefe(zeit > 86 && zeit < 92, "Steigung: ein Hügel kostet einen schweren Zug Zeit");

    /* Gegenverkehr ohne Ausweichstelle: einer wartet, bis der andere da ist */
    w = teststrecke();
    kaufen(w, 0, 10, 50, 0);
    kaufen(w, 0, 50, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 0, 1, 0);
    pruefe(w->zuege[0].zustand == EB_ZUG_FAEHRT && w->zuege[1].zustand == EB_ZUG_WARTET,
           "Eingleisig: der zweite Zug wartet");
    zeit = fahrzeit(w, 1, 0);
    pruefe(zeit > 170 && zeit < 180, "Eingleisig: er fährt, sobald die Strecke frei ist");

    /* Mit Ausweichstelle in der Mitte begegnen sie sich dort */
    w = teststrecke();
    pruefe(tue(w, 0, EB_BEFEHL_AUSWEICHE, 60, 60, 0, 0) == EB_KEIN_GLEIS
               && tue(w, 0, EB_BEFEHL_AUSWEICHE, 30, 50, 0, 0) == EB_KEIN_NEBENGLEIS,
           "Ausweichstelle: nicht ohne zweites Gleis");
    nebengleis(w, 28, 50, 4, 1);
    i = w->firmen[0].kasse;
    pruefe(tue(w, 0, EB_BEFEHL_AUSWEICHE, 30, 50, 0, 0) == EB_KEIN_NEBENGLEIS
               && tue(w, 0, EB_BEFEHL_AUSWEICHE, 28, 50, 0, 0) == EB_OK && signal_da(w, 28, 50)
               && signal_da(w, 32, 50)
               && w->firmen[0].kasse == i - 2 * (int32_t)eb_pruefdaten.ausweichstelle
               && tue(w, 0, EB_BEFEHL_AUSWEICHE, 32, 50, 0, 0) == EB_NICHTS_ZU_TUN
               && tue(w, 0, EB_BEFEHL_BAHNHOF, 28, 50, 0, 0) == EB_NICHTS_ZU_TUN,
           "Ausweichstelle: ein Klick auf die Weiche setzt beide Signale");
    pruefe(tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 30, 50, 2, 1) == EB_BAHNHOF_IM_WEG
               && tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 30, 49, 2, 1) == EB_BAHNHOF_IM_WEG
               && tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 20, 50, 2, 9) == EB_BAHNHOF_IM_WEG,
           "Ausweichstelle: kein Gleis davon abreißen, solange Signale stehen");
    kaufen(w, 0, 10, 50, 0);
    kaufen(w, 0, 50, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 0, 1, 0);
    pruefe(tue(w, 0, EB_BEFEHL_AUSWEICHE_ABRISS, 28, 50, 0, 0) == EB_ZUG_IM_WEG,
           "Ausweichstelle: kein Abriss, wenn ein Zug dorthin fährt");
    zeit = fahrzeit(w, 1, 0);
    pruefe(zeit < 95, "Ausweichstelle: beide kommen fast ohne Warten durch");

    /* Beide zugleich zwischen den Signalen, jeder auf seinem Gleis */
    w = teststrecke();
    nebengleis(w, 24, 50, 12, 1);
    tue(w, 0, EB_BEFEHL_AUSWEICHE, 36, 50, 0, 0);
    kaufen(w, 0, 10, 50, 0);
    kaufen(w, 0, 50, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 0, 1, 0);
    zeit = 0;
    for (i = 0; i < 80; i++) {
        const int oben0 = (w->zuege[0].feld >> 8) == 49, oben1 = (w->zuege[1].feld >> 8) == 49;
        const int x0 = w->zuege[0].feld & 255, x1 = w->zuege[1].feld & 255;

        zeit += oben0 != oben1 && x0 > 24 && x0 < 36 && x1 > 24 && x1 < 36;
        eb_welt_tick(w);
    }
    pruefe(zeit > 3 && belegung_stimmt(w), "Ausweichstelle: zwei Züge nebeneinander");

    test_rechts();

    /* Zu kurz, zu lang, zu dicht */
    w = teststrecke();
    nebengleis(w, 20, 50, 3, 1);
    nebengleis(w, 11, 50, 5, 1);
    pruefe(tue(w, 0, EB_BEFEHL_AUSWEICHE, 20, 50, 0, 0) == EB_KEIN_NEBENGLEIS
               && tue(w, 0, EB_BEFEHL_AUSWEICHE, 16, 50, 0, 0) == EB_ZU_DICHT,
           "Ausweichstelle: mindestens vier Felder und nicht direkt neben einem Bahnhof");
    tue(w, 0, EB_BEFEHL_GLEIS, 30, 50, 0, 8);
    tue(w, 0, EB_BEFEHL_GLEIS, 30, 42, 2, 5);
    tue(w, 0, EB_BEFEHL_GLEIS, 35, 42, 4, 8);
    pruefe(tue(w, 0, EB_BEFEHL_AUSWEICHE, 30, 50, 0, 0) == EB_KEIN_NEBENGLEIS,
           "Ausweichstelle: kein Umweg von mehr als dem Doppelten");

    /* Zwei Ausweichstellen an derselben Weiche, dazu einzelner Abriss */
    w = teststrecke();
    nebengleis(w, 20, 50, 5, 1);
    nebengleis(w, 25, 50, 5, 1);
    pruefe(tue(w, 0, EB_BEFEHL_AUSWEICHE, 25, 50, 0, 0) == EB_OK && signal_da(w, 20, 50)
               && signal_da(w, 25, 50) && signal_da(w, 30, 50)
               && tue(w, 0, EB_BEFEHL_AUSWEICHE_ABRISS, 20, 50, 0, 0) == EB_OK
               && !signal_da(w, 20, 50) && signal_da(w, 25, 50) && netz_stimmt(w)
               && tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 22, 49, 2, 1) == EB_BAHNHOF_IM_WEG
               && tue(w, 0, EB_BEFEHL_AUSWEICHE_ABRISS, 25, 50, 0, 0) == EB_OK
               && tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 22, 49, 2, 1) == EB_OK,
           "Ausweichstelle: mehrere an einer Weiche, einzeln wieder abbauen");

    /* Alter Spielstand: Signal auf einfachem Gleis, Züge begegnen sich dort */
    w = teststrecke();
    eb_karte_ausweichstelle_setzen(&w->karte, eb_karte_feld(30, 50), 1);
    eb_netz_feld_geaendert(&w->netz, &w->karte, eb_karte_feld(30, 50));
    kaufen(w, 0, 10, 50, 0);
    kaufen(w, 0, 50, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 1, 2, 0, 1, 0);
    pruefe(fahrzeit(w, 1, 0) < 95, "Alte Ausweichstelle: wirkt weiter");

    /* Neben gerader und schräger Strecke, wie es Computergegner tun */
    w = teststrecke();
    tue(w, 0, EB_BEFEHL_GLEIS, 60, 60, 3, 20);
    pruefe(eb_ausweiche_bauen(w, 0, eb_karte_feld(20, 50), 2) && signal_da(w, 20, 50)
               && signal_da(w, 26, 50) && !eb_ausweiche_bauen(w, 0, eb_karte_feld(22, 50), 2)
               && !eb_ausweiche_bauen(w, 0, eb_karte_feld(11, 50), 2)
               && !eb_ausweiche_bauen(w, 0, eb_karte_feld(30, 50), 1)
               && eb_ausweiche_bauen(w, 0, eb_karte_feld(65, 65), 3) && signal_da(w, 65, 65)
               && signal_da(w, 70, 70) && netz_stimmt(w),
           "Ausweichstelle: baut sich neben gerades und schräges Gleis");

    /* Neuer Bahnhof mitten in einem belegten Weg */
    w = teststrecke();
    kaufen(w, 0, 10, 50, 0);
    zugbefehl(w, 0, EB_BEFEHL_ZUG_FAHRPLAN, 0, 2, 1, 0, 0);
    eb_welt_tick(w);
    pruefe(tue(w, 0, EB_BEFEHL_BAHNHOF, 30, 50, 0, 0) == EB_OK && fahrzeit(w, 0, 1) == 85
               && belegung_stimmt(w),
           "Umbau: ein neuer Bahnhof unterwegs stört den fahrenden Zug nicht");

    /* So viele Knoten, bis das Netz voll ist */
    w = teststrecke();
    w->firmen[0].kasse = 2000000000;
    for (i = 0; i < 6; i++) {
        tue(w, 0, EB_BEFEHL_GLEIS, 0, (uint8_t)(100 + 4 * i), 2, 250);
        for (x = 0; x < 250; x = (uint8_t)(x + 3)) {
            tue(w, 0, EB_BEFEHL_GLEIS, x, (uint8_t)(100 + 4 * i), 4, 1);
        }
    }
    pruefe(w->netz.anzahl == EB_MAX_KNOTEN && netz_stimmt(w)
               && tue(w, 0, EB_BEFEHL_GLEIS, 200, 60, 2, 5) == EB_NETZ_VOLL
               && tue(w, 0, EB_BEFEHL_GLEIS_ABRISS, 13, 50, 2, 1) == EB_NETZ_VOLL,
           "Netz: bei 384 Knoten ist Schluss, ohne Folgen für das Netz");
}

/* 64 Züge im großen Netz über viele Jahre */
static void test_grossbetrieb(void)
{
    eb_welt *w = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    int halte[EB_MAX_ZUEGE] = {0};
    uint8_t vorher[EB_MAX_ZUEGE];
    int gut = 1;
    int netz = 1;
    int wenigste = 1000000;
    int gewartet[EB_MAX_ZUEGE] = {0};
    int laengstes = 0;
    int unterwegs = 0;
    eb_zufall z;
    int32_t i;
    int k;

    pruefe(pruefnetz_bauen(w, 0) && w->zuege[EB_MAX_ZUEGE - 1].besitzer == EB_MAX_FIRMEN
               && w->bahnhoefe[EB_MAX_BAHNHOEFE - 1].besitzer == EB_MAX_FIRMEN,
           "Großbetrieb: 96 Bahnhöfe und 64 Züge gebaut");
    for (i = 0; i < 14400; i++) {
        for (k = 0; k < EB_MAX_ZUEGE; k++) {
            vorher[k] = w->zuege[k].zustand;
        }
        eb_welt_tick(w);
        for (k = 0; k < EB_MAX_ZUEGE; k++) {
            halte[k] += w->zuege[k].zustand == EB_ZUG_HAELT && vorher[k] != EB_ZUG_HAELT;
            gewartet[k] = w->zuege[k].zustand == EB_ZUG_WARTET ? gewartet[k] + 1 : 0;
            laengstes = gewartet[k] > laengstes ? gewartet[k] : laengstes;
            unterwegs += w->zuege[k].zustand == EB_ZUG_FAEHRT;
        }
        if (i % 20 == 0) {
            gut = gut && belegung_stimmt(w);
        }
    }
    for (k = 0; k < EB_MAX_ZUEGE; k++) {
        wenigste = halte[k] < wenigste ? halte[k] : wenigste;
    }
    pruefe(gut, "Großbetrieb: zehn Jahre ohne Zusammenstoß");
    pruefe(wenigste >= 20 && laengstes <= 400,
           "Großbetrieb: jeder Zug kommt voran, keiner wartet länger als 100 Tage");
    printf("   (mindestens %d Halte je Zug, längstes Warten %d Tage, im Schnitt fahren %d)\n",
           wenigste, laengstes / 4, unterwegs / 14400);

    /* Jetzt wird im laufenden Betrieb wild umgebaut */
    eb_zufall_start(&z, 5);
    for (i = 0; i < 20000; i++) {
        const uint8_t nr = (uint8_t)eb_zufall_bis(&z, EB_MAX_BAHNHOEFE);
        const uint16_t mitte = w->bahnhoefe[nr].feld;
        const uint8_t firma = (uint8_t)(nr / 24);

        tue(w, firma, (uint8_t)(EB_BEFEHL_GLEIS + eb_zufall_bis(&z, 6)),
            (uint8_t)((mitte & 255) + eb_zufall_bis(&z, 12) - 4),
            (uint8_t)((mitte >> 8) + eb_zufall_bis(&z, 3)), (uint8_t)eb_zufall_bis(&z, 8),
            (uint8_t)(1 + eb_zufall_bis(&z, 4)));
        if (i % 4 == 0) {
            zugbefehl(w, firma, EB_BEFEHL_ZUG_FAHRPLAN,
                      (uint8_t)(firma * 16 + eb_zufall_bis(&z, 16)), 3,
                      (uint8_t)(firma * 24 + eb_zufall_bis(&z, 24)),
                      (uint8_t)(firma * 24 + eb_zufall_bis(&z, 24)),
                      (uint8_t)(firma * 24 + eb_zufall_bis(&z, 24)));
        }
        eb_welt_tick(w);
        if (i % 20 == 0) {
            gut = gut && belegung_stimmt(w) && widerspruchsfrei(w);
            netz = netz && netz_stimmt(w);
        }
    }
    pruefe(gut, "Umbau im Betrieb: weiter kein Zusammenstoß, alles passt zusammen");
    pruefe(netz, "Umbau im Betrieb: gepflegtes Netz gleicht dem neu aufgebauten");
}

void test_zug(void)
{
    /* Abschnitt 9 der Spezifikation: 144 KB Karte + 80 KB für den Rest */
    pruefe(sizeof(eb_welt) <= (size_t)224 * 1024, "Speicher: Spielwelt höchstens 224 KB");
    printf("   (Spielwelt: %lu Byte)\n", (unsigned long)sizeof(eb_welt));
    test_fahren();
    test_wege();
    test_grossbetrieb();
}
