/* Hörproben von Amiga OCS und Atari ST, am Rechner nachgerechnet: mit denselben
   Quellen wie auf dem Gerät, nur der Tonchip ist hier nachgebaut.
     altklang_amiga hoeren Ordner    schreibt jedes Geräusch als WAV-Datei
     altklang_amiga pruefen          prüft Länge, Pegel und Ruhe danach */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "eb_zeichnen.h"
#include "klang.h"

#define RATE 44100
#define JE_BILD (RATE / 50)
#define FEIN 8 /* so oft rechnet der Chip je Wert */
#define SEKUNDEN 18

static float spur[RATE * SEKUNDEN][2]; /* links, rechts */
static int spurlaenge;

#if EB_EBENEN == 5
#include "ton_amiga.h"

#define GERAET "amiga"
static struct {
    const uint16_t *daten, *als_naechstes;
    uint32_t worte, worte_danach;
    double stelle; /* in Werten */
    int periode, laut, an;
} kanal[EB_KANAELE];

void eb_paula_aus(uint8_t maske)
{
    int k;

    for (k = 0; k < EB_KANAELE; k++) {
        kanal[k].an = (maske >> k & 1) != 0 ? 0 : kanal[k].an;
    }
}

void eb_paula_an(uint8_t maske)
{
    int k;

    for (k = 0; k < EB_KANAELE; k++) {
        if ((maske >> k & 1) != 0) {
            kanal[k].an = 1;
            kanal[k].daten = kanal[k].als_naechstes;
            kanal[k].worte = kanal[k].worte_danach;
            kanal[k].stelle = 0;
        }
    }
}

void eb_paula_daten(uint8_t k, const uint16_t *daten, uint16_t worte)
{
    kanal[k].als_naechstes = daten;
    kanal[k].worte_danach = worte;
}

void eb_paula_periode(uint8_t k, uint16_t periode)
{
    kanal[k].periode = periode;
}

void eb_paula_laut(uint8_t k, uint8_t laut)
{
    kanal[k].laut = laut;
}

static void chip_wert(double ziel[2])
{
    int k;

    ziel[0] = 0;
    ziel[1] = 0;
    for (k = 0; k < EB_KANAELE; k++) {
        const uint32_t i = (uint32_t)kanal[k].stelle;
        uint16_t w;

        if (!kanal[k].an) {
            continue;
        }
        w = kanal[k].daten[i / 2];
        ziel[k == 1 || k == 2] += (double)(int8_t)(i % 2 == 0 ? w >> 8 : w & 255) * kanal[k].laut / 16384;
        kanal[k].stelle += 3546895.0 / kanal[k].periode / RATE / FEIN;
        if (kanal[k].stelle >= 2.0 * kanal[k].worte) {
            kanal[k].stelle -= 2.0 * kanal[k].worte;
            kanal[k].daten = kanal[k].als_naechstes;
            kanal[k].worte = kanal[k].worte_danach;
            if (kanal[k].stelle >= 2.0 * kanal[k].worte) {
                kanal[k].stelle = 0;
            }
        }
    }
}
#else
#include "ton_st.h"

#define GERAET "atari"
static uint8_t reg[EB_YM_REGISTER];
static double ton_zaehler[3], rausch_zaehler;
static int ton_hoch[3], rausch_hoch;
static uint32_t rausch_register = 1;

void eb_ym_schreiben(uint8_t r, uint8_t wert)
{
    reg[r] = wert;
}

static void chip_wert(double ziel[2])
{
    const double schritte = 2000000.0 / 16 / RATE / FEIN;
    double summe = 0;
    int i;

    rausch_zaehler += schritte;
    if (rausch_zaehler >= (reg[6] > 0 ? reg[6] : 1)) {
        rausch_zaehler = 0;
        rausch_register = (rausch_register >> 1) | (((rausch_register ^ (rausch_register >> 3)) & 1) << 16);
        rausch_hoch = (int)(rausch_register & 1);
    }
    for (i = 0; i < 3; i++) {
        const int periode = reg[2 * i] | (reg[2 * i + 1] & 15) << 8;
        const int laut = reg[8 + i] & 15;

        ton_zaehler[i] += 2 * schritte;
        if (ton_zaehler[i] >= (periode > 0 ? periode : 1)) {
            ton_zaehler[i] -= periode > 0 ? periode : 1;
            ton_hoch[i] = !ton_hoch[i];
        }
        if (laut > 0 && (ton_hoch[i] || (reg[7] >> i & 1) != 0)
            && (rausch_hoch || (reg[7] >> (3 + i) & 1) != 0)) {
            summe += pow(2, (laut - 15) / 2.0);
        }
    }
    ziel[0] = summe / 3;
    ziel[1] = ziel[0];
}
#endif

/* Braucht die Oberfläche, hier zeichnet aber niemand */
void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    (void)x, (void)y, (void)breite, (void)hoehe, (void)farbe;
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    (void)x, (void)y, (void)text, (void)farbe;
}

uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert)
{
    (void)art, (void)x, (void)y, (void)breite, (void)hoehe, (void)wert;
    return 0;
}

static double glatt[2], mitte[2];

static void bild(void)
{
    int i, k, seite;

    eb_klangwerk_bild();
    for (i = 0; i < JE_BILD && spurlaenge < RATE * SEKUNDEN; i++, spurlaenge++) {
        double w[2] = {0, 0}, v[2];

        for (k = 0; k < FEIN; k++) {
            chip_wert(v);
            w[0] += v[0] / FEIN;
            w[1] += v[1] / FEIN;
        }
        for (seite = 0; seite < 2; seite++) {
            /* Der Ausgang dämpft die Höhen und lässt keinen Gleichstrom durch */
            glatt[seite] += (w[seite] - glatt[seite]) * 0.6;
            mitte[seite] += (glatt[seite] - mitte[seite]) * 0.003;
            spur[spurlaenge][seite] = (float)(glatt[seite] - mitte[seite]);
        }
    }
}

static void aufnehmen(uint16_t klaenge, int fahrt, int tempo, int bilder)
{
    int i;

    for (i = 0; i < 300; i++) { /* Abstand zum vorigen, damit keine Sperre gilt */
        spurlaenge = 0;
        bild();
    }
    spurlaenge = 0;
    eb_klangwerk_einstellen(EB_LAUTSTAERKEN, (uint8_t)fahrt, (uint8_t)tempo);
    eb_klangwerk_spielen(klaenge);
    for (i = 0; i < bilder; i++) {
        bild();
    }
    eb_klangwerk_einstellen(EB_LAUTSTAERKEN, 0, 1);
}

static double lauteste(int von, int bis)
{
    double max = 0;
    int i, seite;

    for (i = von; i < bis; i++) {
        for (seite = 0; seite < 2; seite++) {
            max = fabs(spur[i][seite]) > max ? fabs(spur[i][seite]) : max;
        }
    }
    return max;
}

static void zahl(FILE *f, uint32_t wert, int bytes)
{
    for (; bytes > 0; bytes--) {
        fputc((int)(wert & 255), f);
        wert >>= 8;
    }
}

static int schreiben(const char *ordner, int nummer, const char *name)
{
    char pfad[1024];
    int i, seite;
    FILE *f;

    snprintf(pfad, sizeof(pfad), "%s/" GERAET "-%02d-%s.wav", ordner, nummer, name);
    f = fopen(pfad, "wb");
    if (f == NULL) {
        fprintf(stderr, "%s laesst sich nicht schreiben\n", pfad);
        return 1;
    }
    fputs("RIFF", f);
    zahl(f, 36 + 4 * (uint32_t)spurlaenge, 4);
    fputs("WAVEfmt ", f);
    zahl(f, 16, 4);
    zahl(f, 1, 2);
    zahl(f, 2, 2);
    zahl(f, RATE, 4);
    zahl(f, 4 * RATE, 4);
    zahl(f, 4, 2);
    zahl(f, 16, 2);
    fputs("data", f);
    zahl(f, 4 * (uint32_t)spurlaenge, 4);
    for (i = 0; i < spurlaenge; i++) {
        for (seite = 0; seite < 2; seite++) {
            const double w = spur[i][seite] * 32000;

            zahl(f, (uint16_t)(int16_t)(w > 32767 ? 32767 : w < -32767 ? -32767 : w), 2);
        }
    }
    return fclose(f) != 0;
}

/* Dieselben Namen und Nummern wie bei klangprobe */
static const char *const namen[EB_KLAENGE] = {
    "klick", "gleis", "bahnhof", "abriss", "nein", "telegraf", "kasse",
    "erloes", "pfiff", "zeitung", "glocke", "titelmelodie"};

int main(int argc, char *argv[])
{
    const char *ordner = argc == 3 && strcmp(argv[1], "hoeren") == 0 ? argv[2] : NULL;
    int fehler = 0;
    int n;

    if (ordner == NULL && !(argc == 2 && strcmp(argv[1], "pruefen") == 0)) {
        fprintf(stderr, "Aufruf: altklang hoeren Ordner | pruefen\n");
        return 1;
    }
    for (n = 0; n <= EB_KLAENGE; n++) {
        const int fahrt = n == EB_KLAENGE;
        const int bilder = n == EB_KLANG_MELODIE ? 860 : fahrt ? 300 : 130;
        double laut, danach;

        aufnehmen((uint16_t)(fahrt ? 0 : 1u << n), fahrt ? 255 : 0, 1, bilder);
        laut = lauteste(0, spurlaenge);
        printf("%-13s Spitze %.2f", fahrt ? "fahrt" : namen[n], laut);
        if (ordner != NULL) {
            fehler += schreiben(ordner, n + 1, fahrt ? "fahrt" : namen[n]);
        }
        while (eb_klangwerk_beschaeftigt()) {
            bild();
        }
        aufnehmen(0, 0, 1, 50);
        danach = lauteste(0, spurlaenge);
        printf(", danach %.4f%s\n", danach, laut < 0.02 || laut > 1.02 || danach > 0.002 ? "  FEHLER" : "");
        fehler += laut < 0.02 || laut > 1.02 || danach > 0.002;
    }
    /* Ausgeschaltet ist nichts zu hören, auch nicht mitten in der Melodie */
    aufnehmen(1u << EB_KLANG_MELODIE, 0, 1, 50);
    eb_klangwerk_einstellen(0, 255, 1);
    spurlaenge = 0;
    for (n = 0; n < 100; n++) {
        bild();
    }
    if (lauteste(RATE, spurlaenge) > 0.002) {
        printf("FEHLER: ausgeschaltet und doch zu hören\n");
        fehler++;
    }
    printf("%s\n", fehler == 0 ? "Alles in Ordnung" : "Es gab FEHLER");
    return fehler != 0;
}
