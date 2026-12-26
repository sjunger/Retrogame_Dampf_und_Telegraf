/* Tests für Speichern und Laden */
#include <stdio.h>
#include <string.h>

#include "eb_crc32.h"
#include "eb_pruefdaten.h"
#include "eb_stand.h"
#include "eb_standarddaten.h"
#include "pruefnetz.h"
#include "test_kern.h"

typedef struct {
    uint8_t bytes[200000];
    uint32_t laenge;
    uint32_t stelle;
    uint32_t grenze; /* so viel passt auf die Diskette */
    uint16_t stueck; /* höchstens so viel je Lesen, 0 = beliebig */
} scheibe;

static scheibe original, kopie;

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    scheibe *s = wo;

    if (s->laenge + laenge > s->grenze) {
        return 0;
    }
    memcpy(s->bytes + s->laenge, daten, laenge);
    s->laenge += laenge;
    return 1;
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    scheibe *s = wo;

    if (s->stueck != 0 && laenge > s->stueck) {
        laenge = s->stueck;
    }
    if (laenge > s->laenge - s->stelle) {
        laenge = (uint16_t)(s->laenge - s->stelle);
    }
    memcpy(daten, s->bytes + s->stelle, laenge);
    s->stelle += laenge;
    return laenge;
}

static uint8_t speichern(const eb_welt *w, scheibe *s, uint32_t grenze)
{
    s->laenge = s->stelle = 0;
    s->stueck = 0;
    s->grenze = grenze;
    return eb_stand_speichern(w, schreiben, s);
}

static uint8_t pruefen(scheibe *s)
{
    s->stelle = 0;
    return eb_stand_pruefen(&eb_pruefdaten, lesen, s);
}

static uint8_t laden(eb_welt *w, scheibe *s)
{
    s->stelle = 0;
    return eb_stand_laden(w, &eb_pruefdaten, lesen, s);
}

static void crc_erneuern(scheibe *s)
{
    const uint32_t crc =
        eb_crc32_ende(eb_crc32_bytes(EB_CRC32_START, s->bytes, s->laenge - 4));
    int i;

    for (i = 0; i < 4; i++) {
        s->bytes[s->laenge - 4 + (uint32_t)i] = (uint8_t)(crc >> (24 - 8 * i));
    }
}

void test_stand(void)
{
    eb_welt *a = eb_welt_anlegen(&speicher_a, sizeof(speicher_a), 1838, &eb_pruefdaten);
    eb_welt *b = &speicher_b;
    eb_zufall z;
    uint32_t summe, i;
    int gut = 1;
    int geladen = 0;
    int abgelehnt = 0;

    /* Frisch, dann mitten im Betrieb an vielen verschiedenen Ticks */
    pruefe(speichern(a, &original, 200000) == EB_STAND_OK && laden(b, &original) == EB_STAND_OK
               && eb_welt_pruefsumme(a) == eb_welt_pruefsumme(b),
           "Spielstand: neue Welt kommt gleich zurück");
    pruefnetz_bauen(a, 0);
    a->firmen[3].kasse = -1234567;
    for (i = 0; i < 40; i++) {
        int t;

        for (t = 0; t < 97; t++) {
            eb_welt_tick(a);
        }
        memset(b, 0xAA, sizeof(*b));
        gut = gut && speichern(a, &original, 200000) == EB_STAND_OK
              && pruefen(&original) == EB_STAND_OK && laden(b, &original) == EB_STAND_OK
              && eb_welt_pruefsumme(a) == eb_welt_pruefsumme(b)
              && b->firmen[3].kasse == a->firmen[3].kasse
              && speichern(b, &kopie, 200000) == EB_STAND_OK && kopie.laenge == original.laenge
              && memcmp(kopie.bytes, original.bytes, kopie.laenge) == 0;
    }
    pruefe(gut, "Spielstand: 40-mal gespeichert, geladen, wieder gespeichert, immer gleich");
    printf("   (Datei: %lu Byte)\n", (unsigned long)original.laenge);
    for (i = 0; i < 5000; i++) {
        if (i % 50 == 0) {
            const uint16_t feld = (uint16_t)(10 * 256 + 5 + i / 50);

            pruefnetz_befehl(a, 0, EB_BEFEHL_GLEIS, (uint8_t)(feld & 255), 10, 0, 2);
            pruefnetz_befehl(b, 0, EB_BEFEHL_GLEIS, (uint8_t)(feld & 255), 10, 0, 2);
        }
        eb_welt_tick(a);
        eb_welt_tick(b);
        gut = gut && (i % 100 != 0 || eb_welt_pruefsumme(a) == eb_welt_pruefsumme(b));
    }
    pruefe(gut, "Spielstand: die geladene Welt läuft genauso weiter");

    /* Die Prüfsumme entsteht stückweise, auch über die letzten vier Bytes hinweg */
    gut = 1;
    for (original.stueck = 1; original.stueck < 256; original.stueck++) {
        gut = gut && pruefen(&original) == EB_STAND_OK;
        if (original.stueck < 10) {
            gut = gut && laden(b, &original) == EB_STAND_OK;
        }
    }
    pruefe(gut, "Lesen: in Stücken jeder Länge, auch einzelne Bytes");
    original.stueck = 0;

    /* Fehler */
    pruefe(speichern(a, &kopie, 30000) == EB_STAND_SCHREIBFEHLER,
           "Schreiben: volle Diskette wird gemeldet");
    summe = eb_welt_pruefsumme(a);
    kopie = original;
    gut = 1;
    eb_zufall_start(&z, 9);
    for (i = 0; i < 300; i++) {
        const uint32_t stelle =
            8 + eb_zufall_naechste(&z) % (original.laenge - 8);

        kopie.bytes[stelle] = (uint8_t)(kopie.bytes[stelle] ^ (1U << eb_zufall_bis(&z, 8)));
        gut = gut && pruefen(&kopie) == EB_STAND_BESCHAEDIGT;
        kopie.bytes[stelle] = original.bytes[stelle];
    }
    pruefe(gut, "Beschädigt: ein einziges falsches Bit fällt immer auf (300 Stellen)");
    for (i = 0; i < 100; i++) {
        kopie.laenge = eb_zufall_naechste(&z) % original.laenge;
        gut = gut && pruefen(&kopie) != EB_STAND_OK && laden(b, &kopie) != EB_STAND_OK;
    }
    kopie.laenge = original.laenge;
    pruefe(gut && eb_welt_pruefsumme(a) == summe,
           "Beschädigt: abgeschnittene Dateien fallen auf, das laufende Spiel bleibt");
    kopie.bytes[0] = 'X';
    pruefe(pruefen(&kopie) == EB_STAND_FREMD, "Fremde Datei wird erkannt");
    kopie = original;
    kopie.bytes[7]++;
    pruefe(pruefen(&kopie) == EB_STAND_FASSUNG && laden(b, &kopie) == EB_STAND_FASSUNG,
           "Spielstand mit anderen Regeln wird abgelehnt");
    /* Stände von früher: Bei 18 waren die Signalpreise andere, bis 19 fehlten am Ende
       die vier Bytes je Zug, die sich seine Wagen an der Weiche merken */
    {
        const uint32_t neu = 4 * EB_MAX_ZUEGE;
        eb_spieldaten alt = eb_pruefdaten;
        uint32_t kennung;

        alt.ausweichstelle = 1500;
        alt.ausweichstelle_abriss = 200;
        kennung = eb_spieldaten_kennung(&alt);
        (void)laden(b, &original);
        for (i = 0; i < EB_MAX_ZUEGE; i++) {
            b->zuege[i].schwanz = b->zuege[i].weiche_her = 0;
            b->zuege[i].weiche = 0;
        }
        summe = eb_welt_pruefsumme(b);
        kopie = original;
        kopie.laenge -= neu;
        kopie.bytes[7] = 19;
        crc_erneuern(&kopie);
        pruefe(pruefen(&kopie) == EB_STAND_OK && laden(b, &kopie) == EB_STAND_OK
                   && eb_welt_pruefsumme(b) == summe,
               "Alter Spielstand: ohne die Wagen an der Weiche, sonst gleich");
        kopie.bytes[7] = 18;
        crc_erneuern(&kopie);
        pruefe(pruefen(&kopie) == EB_STAND_ANDERE_DATEN && laden(b, &kopie) == EB_STAND_ANDERE_DATEN,
               "Alter Spielstand: nur mit den Preisen von damals");
        for (i = 0; i < 4; i++) {
            kopie.bytes[8 + i] = (uint8_t)(kennung >> (24 - 8 * i));
        }
        crc_erneuern(&kopie);
        pruefe(pruefen(&kopie) == EB_STAND_OK && laden(b, &kopie) == EB_STAND_OK
                   && eb_welt_pruefsumme(b) == summe,
               "Alter Spielstand: lässt sich laden und gilt danach als neuer");
    }
    original.stelle = 0;
    pruefe(eb_stand_pruefen(&eb_standarddaten, lesen, &original) == EB_STAND_ANDERE_DATEN,
           "Spielstand mit anderen Spieldaten wird abgelehnt");

    /* Absichtlich veränderte Dateien mit passender Prüfsumme dürfen das Spiel
       nicht zum Absturz bringen: ablehnen oder spielbar sein */
    for (i = 0; i < 1500; i++) {
        uint32_t stelle = 12 + eb_zufall_naechste(&z) % (original.laenge - 16);
        int t;

        /* Meist Städte, Firmen, Bahnhöfe und Züge treffen, die stehen vorn */
        if (i % 4 != 0) {
            stelle = 12 + eb_zufall_naechste(&z) % 11000;
        }
        kopie = original;
        kopie.bytes[stelle] = (uint8_t)eb_zufall_naechste(&z);
        crc_erneuern(&kopie);
        if (laden(b, &kopie) != EB_STAND_OK) {
            abgelehnt++;
            continue;
        }
        geladen++;
        for (t = 0; t < 300; t++) {
            eb_welt_tick(b);
        }
    }
    pruefe(abgelehnt > 100 && geladen > 100, "Verändert: unsinnige Werte stören das Spiel nicht");
    printf("   (%d abgelehnt, %d spielbar)\n", abgelehnt, geladen);
}
