/* Prüft die Geräusche und den Mischer. Ob sie gut klingen, zeigt nur das Ohr. */
#include <stdio.h>
#include <string.h>

#include "eb_mischer.h"

static int fehler;

static void pruefe(int bedingung, const char *text)
{
    printf("  %s %s\n", bedingung ? "ok    " : "FEHLER", text);
    fehler += !bedingung;
}

static int32_t betrag(int32_t x)
{
    return x < 0 ? -x : x;
}

#define TEIL 441 /* 20 Millisekunden */

/* Lauteste Stelle in den nächsten Millisekunden */
static int32_t lauteste(uint32_t ms)
{
    static int16_t w[TEIL];
    int32_t max = 0;
    uint32_t t, i;

    for (t = 0; t < ms; t += 20) {
        eb_mischer_holen(w, TEIL);
        for (i = 0; i < TEIL; i++) {
            max = betrag(w[i]) > max ? betrag(w[i]) : max;
        }
    }
    return max;
}

static void test_toene(void)
{
    int hoerbar = 1, sauber = 1, mitte = 1;
    uint8_t n;

    printf("Geräusche\n");
    eb_toene_rechnen();
    for (n = 0; n < EB_TOENE; n++) {
        const int16_t *w = eb_toene_werte(n);
        const uint32_t laenge = eb_toene_laenge(n);
        int32_t max = 0;
        int64_t summe = 0;
        uint32_t i;

        for (i = 0; i < laenge; i++) {
            max = betrag(w[i]) > max ? betrag(w[i]) : max;
            summe += w[i];
        }
        hoerbar = hoerbar && laenge > EB_TON_RATE / 50 && max > 20000 && max < 32767;
        sauber = sauber && w[laenge - 1] == 0 && betrag(w[laenge - 20]) < 200;
        mitte = mitte && betrag((int32_t)(summe / (int64_t)laenge)) < 200;
    }
    pruefe(hoerbar, "jedes Geräusch hat Länge und Lautstärke");
    pruefe(sauber, "jedes endet leise, ohne Knacken");
    pruefe(mitte, "jedes schwingt um die Mitte");
    pruefe(eb_toene_laenge(EB_KLANG_MELODIE) <= 20 * EB_TON_RATE, "die Titelmelodie ist kurz");
}

static void test_mischer(void)
{
    const uint16_t alle = (1u << EB_KLAENGE) - 1;
    int32_t laut[EB_LAUTSTAERKEN + 1], erste, zweite;
    int steigt = 1;
    uint8_t i;

    printf("Mischer\n");
    for (i = 0; i <= EB_LAUTSTAERKEN; i++) {
        eb_mischer_start();
        eb_mischer_lautstaerke(i);
        (void)lauteste(400);
        eb_mischer_spielen(1u << EB_KLANG_KASSE);
        laut[i] = lauteste(300);
        steigt = steigt && (i == 0 || laut[i] > laut[i - 1]);
    }
    pruefe(laut[0] == 0, "Stufe 0 ist völlig still");
    pruefe(steigt, "jede Stufe ist lauter als die davor");
    (void)lauteste(1000);
    pruefe(lauteste(200) == 0, "danach ist wieder Ruhe");

    eb_mischer_spielen(alle);
    eb_mischer_spielen(alle);
    eb_mischer_fahrt(255, 3);
    pruefe(lauteste(3000) < 32767, "alles zugleich übersteuert nicht");

    eb_mischer_start();
    eb_mischer_lautstaerke(EB_LAUTSTAERKEN);
    (void)lauteste(400);
    eb_mischer_spielen(1u << EB_KLANG_PFIFF);
    erste = lauteste(1000);
    eb_mischer_spielen(1u << EB_KLANG_PFIFF);
    zweite = lauteste(1000);
    pruefe(erste > 0 && zweite == 0, "gleich darauf pfeift kein zweiter Zug");
    (void)lauteste(5000);
    eb_mischer_spielen(1u << EB_KLANG_PFIFF);
    pruefe(lauteste(1000) > 0, "etwas später wieder");

    eb_mischer_fahrt(255, 1);
    pruefe(lauteste(3000) > 1000, "ein fahrender Zug ist zu hören");
    eb_mischer_fahrt(0, 1);
    (void)lauteste(4000);
    pruefe(lauteste(1000) == 0, "hält er, wird es still");

    eb_mischer_spielen(1u << EB_KLANG_MELODIE);
    pruefe(lauteste(1000) > 0, "die Titelmelodie spielt");
    eb_mischer_melodie_aus();
    (void)lauteste(600);
    pruefe(lauteste(1000) == 0, "sie wird ausgeblendet");
}

int main(void)
{
    test_toene();
    test_mischer();
    printf(fehler == 0 ? "Alles in Ordnung\n" : "Fehler: %d\n", fehler);
    return fehler != 0;
}
