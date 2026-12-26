#include "eingaben.h"

/* Alles in der Reihenfolge, in der es geschah: Dauert ein Bild einmal länger,
   geht kein Klick verloren, und jeder trifft die Stelle, an der die Maus war. */
#define EREIGNISSE 64 /* Zweierpotenz */
static volatile eb_handgriff ereignisse[EREIGNISSE];
static volatile uint8_t erstes, letztes; /* gleich = keine da */
static uint8_t maustasten;               /* zuletzt gemeldet */
static volatile uint8_t pfeile;

/* Ergebnis 0 = kein Platz mehr */
static uint8_t melden(uint8_t art, uint8_t wert, int16_t dx, int16_t dy)
{
    const uint8_t naechstes = (uint8_t)((letztes + 1) & (EREIGNISSE - 1));
    volatile eb_handgriff *e = &ereignisse[letztes];

    if (naechstes == erstes) {
        return 0;
    }
    e->art = art;
    e->wert = wert;
    e->dx = dx;
    e->dy = dy;
    letztes = naechstes;
    return 1;
}

/* Bewegungen hintereinander werden zu einer zusammengefasst. Das älteste Ereignis
   bleibt dabei unberührt: Vielleicht liest das Spiel es gerade. */
void eb_eingaben_maus(int16_t dx, int16_t dy)
{
    const uint8_t juengstes = (uint8_t)((letztes - 1) & (EREIGNISSE - 1));
    volatile eb_handgriff *e = &ereignisse[juengstes];

    if (erstes != letztes && juengstes != erstes && e->art == EB_EREIGNIS_MAUS) {
        e->dx = (int16_t)(e->dx + dx);
        e->dy = (int16_t)(e->dy + dy);
    } else {
        (void)melden(EB_EREIGNIS_MAUS, 0, dx, dy);
    }
}

uint8_t eb_eingaben_knoepfe(uint8_t knoepfe)
{
    if (((knoepfe ^ maustasten) & 2) != 0 && melden(EB_EREIGNIS_LINKS, (uint8_t)(knoepfe >> 1), 0, 0)) {
        maustasten ^= 2;
    }
    if (((knoepfe ^ maustasten) & 1) != 0 && melden(EB_EREIGNIS_RECHTS, (uint8_t)(knoepfe & 1), 0, 0)) {
        maustasten ^= 1;
    }
    return (uint8_t)(knoepfe == maustasten);
}

void eb_eingaben_pfeil(uint8_t pfeil, uint8_t gedrueckt)
{
    pfeile = (uint8_t)(gedrueckt ? pfeile | pfeil : pfeile & ~pfeil);
}

void eb_eingaben_taste(uint8_t taste)
{
    (void)melden(EB_EREIGNIS_TASTE, taste, 0, 0);
}

uint8_t eb_eingaben_da(void)
{
    return (uint8_t)(erstes != letztes);
}

uint8_t eb_eingaben_holen(eb_handgriff *e)
{
    if (erstes == letztes) {
        return 0;
    }
    *e = ereignisse[erstes];
    erstes = (uint8_t)((erstes + 1) & (EREIGNISSE - 1));
    return 1;
}

uint8_t eb_eingaben_pfeile(void)
{
    return pfeile;
}

void eb_eingaben_verwerfen(void)
{
    uint8_t i;

    pfeile = 0;
    for (i = erstes; i != letztes; i = (uint8_t)((i + 1) & (EREIGNISSE - 1))) {
        volatile eb_handgriff *e = &ereignisse[i];

        if (e->art == EB_EREIGNIS_TASTE || (e->art != EB_EREIGNIS_MAUS && e->wert != 0)) {
            /* In dieser Reihenfolge: Der Interrupt darf jederzeit dazwischenkommen */
            e->dx = 0;
            e->dy = 0;
            e->art = EB_EREIGNIS_MAUS;
        }
    }
}
