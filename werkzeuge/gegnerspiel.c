/* Zum Balancieren: Computergegner spielen unter sich. Zeigt je Jahr, was aus
   ihren Firmen wird. Liest daten/spiel, ein neuer Build ist nach einer
   Änderung nicht nötig.

   Aufruf: gegnerspiel [Datenordner] [Kartennummer] [Jahre] [jedes Jahr = 1]
                       [Gegner] [leicht|mittel|schwer]
   Kartennummer 0 ist die Karte von Rhein und Ruhr, jede andere eine Zufallskarte.
   Gegner: 1 bis 3 = nur dieser aus gegner.txt, sonst alle drei */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_bank.h"
#include "eb_boerse.h"
#include "eb_welt.h"
#include "spieldaten_lesen.h"

static spieldaten_t s;
static eb_welt welt;

static void zeile(uint8_t firma)
{
    const eb_firma *f = &welt.firmen[firma];
    eb_firmenwert wert;
    int zuege = 0, bahnhoefe = 0, haengt = 0, alt = 0, wagen = 0, fracht = 0, i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *z = &welt.zuege[i];

        if (z->besitzer == firma + 1) {
            int j;

            zuege++;
            wagen += z->anzahl_wagen;
            for (j = 0; j < z->anzahl_wagen; j++) {
                fracht += welt.daten->waren[z->wagen[j]].erzeugt == 0;
            }
            haengt += z->zustand == EB_ZUG_OHNE_WEG;
            alt += welt.datum.jahr - z->kaufjahr > welt.daten->lokarten[z->lokart].lebensdauer;
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        bahnhoefe += welt.bahnhoefe[i].besitzer == firma + 1;
    }
    eb_bank_wert(&welt, firma, &wert);
    printf("  %u  %-10s  Kasse %8ld  Wert %8ld  Erloes %7ld  Zuege %2d  Fracht %3d %%  Bahnhoefe %2d  Gleis %4lu"
           "  Anleihen %2u%s%s%s  Kurs %6ld  Aktien",
           (unsigned)welt.datum.jahr, s.gegner[f->computer - 1], (long)f->kasse, (long)wert.summe,
           (long)f->letztes_jahr[EB_POSTEN_ERLOES], zuege,
           wagen > 0 ? fracht * 100 / wagen : 0, bahnhoefe, (unsigned long)f->gleise,
           (unsigned)f->anzahl_anleihen, haengt ? "  OHNE WEG" : "", alt ? "  ALTE LOK" : "",
           f->aktiv ? "" : f->uebernommen ? "  UEBERNOMMEN" : "  PLEITE", (long)f->kurs);
    /* Wem gehört sie? Erst der freie Teil, dann Gegner 1 bis 3 */
    printf(" %u", (unsigned)eb_boerse_frei(&welt, firma));
    for (i = 1; i <= EB_CHARAKTERE; i++) {
        printf("/%u", (unsigned)f->aktien[i]);
    }
    printf("\n");
}

int main(int argc, char *argv[])
{
    const int stufe = stufe_lesen(&argc, argv);
    const char *ordner = argc > 1 ? argv[1] : "daten/spiel";
    const uint32_t karte = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : 1838;
    const int jahre = argc > 3 ? atoi(argv[3]) : 40;
    const int alle = argc > 4 && atoi(argv[4]) != 0;
    const int nur = argc > 5 ? atoi(argv[5]) : 0;
    eb_befehl b = {0};
    int jahr, i;
    uint8_t k;

    if (!spieldaten_lesen(ordner, &s) || (karte == 0 && !startkarte_daneben_lesen(ordner, &s))) {
        return 1;
    }
    if (eb_welt_anlegen(&welt, (uint32_t)sizeof(welt), karte, &s.daten) == NULL) {
        return 1;
    }
    b.art = EB_BEFEHL_GRUENDEN;
    for (k = 1; k <= EB_CHARAKTERE; k++) {
        b.firma = k;
        b.wert = k;
        b.nummer = (uint8_t)stufe;
        if ((nur < 1 || nur > EB_CHARAKTERE || nur == k) && eb_welt_befehl(&welt, &b) != EB_OK) {
            return 1;
        }
    }
    printf("Karte %lu\n", (unsigned long)karte);
    for (jahr = 1; jahr <= jahre; jahr++) {
        for (i = 0; i < (int)EB_TICKS_PRO_JAHR; i++) {
            eb_welt_tick(&welt);
        }
        if (alle || jahr % 10 == 0 || jahr == 3) {
            for (k = 1; k <= EB_CHARAKTERE; k++) {
                if (welt.firmen[k].computer != 0) {
                    zeile(k);
                }
            }
        }
    }
    return 0;
}
