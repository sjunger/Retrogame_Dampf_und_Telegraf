/* Programm für Amiga und Atari ST. Der Ablauf steht in ablauf.c. */
#include "ablauf.h"
#include "geraet.h"
#include "sprachwahl.h"

/* Ergebnis 0 = der Spieler möchte aufhören */
static uint8_t beginnen(void)
{
    eb_sprachwahl_start();
    for (;;) {
        const uint8_t wahl = eb_sprachwahl_schritt();

        if (wahl == EB_WAHL_ENDE) {
            return 0;
        }
        if (wahl != EB_WAHL_OFFEN) {
            if (eb_ablauf_start(wahl)) {
                return 1;
            }
            eb_sprachwahl_fehlt(wahl);
        }
    }
}

static int spielen(void)
{
    int ergebnis = 20;

    eb_laufwerk_start();
    if (eb_geraet_start() && eb_geraet_uebernehmen()) {
        if (beginnen()) {
            while (eb_ablauf_schritt()) {
            }
        }
        ergebnis = 0;
    }
    eb_geraet_freigeben();
    eb_laufwerk_ende();
    return ergebnis;
}

int main(void)
{
    return eb_geraet_ausfuehren(spielen);
}
