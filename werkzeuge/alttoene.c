/* Rechnet die Bausteine der Geräusche für den Amiga aus (8 Bit, kurze Stücke), mit
   denselben Formeln wie am Desktop:
     alttoene Ordner
   schreibt eb_alttoene.h und eb_alttoene.c. Gespielt werden sie von
   plattform/amiga/ton_amiga.c. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../ton/eb_toene.c"

#include "../plattform/alt/klang.h"

#define TAKT 3546895 /* der Ton-Takt des Amiga mit PAL */
#define WELLE 32     /* Werte je Schwingung eines gehaltenen Tons */
#define HOECHSTENS 40000

typedef struct {
    int rate, ms, hertz; /* hertz: So hoch klingt er mit dieser Rate, 0 = fest */
} plan;

/* In der Reihenfolge von klang.h, ohne die gehaltenen. Mit 1 MB zählt jedes KB */
static const plan plaene[EB_BS_GEHALTEN] = {
    {11025, 45, 0},    {11025, 160, 0}, {8268, 110, 0},   {6000, 750, 1046}, {14000, 130, 2830},
    {11025, 45, 0},    {11025, 45, 0},  {5000, 640, 0},   {7000, 520, 0},    {5512, 200, 0}};

/* Anteile der Obertöne eines gehaltenen Tons in Prozent */
static const int obertoene[EB_BAUSTEINE - EB_BS_GEHALTEN][5] = {
    {100, 40, 27, 0, 0}, {100, 33, 12, 0, 0}, {100, 21, 26, 0, 8}, {100, 40, 0, 0, 0}};

static signed char werte[HOECHSTENS];
static int anzahl;

static void klingen(int art)
{
    switch (art) {
    case EB_BS_KLICK:
        ton(0, 1250, 1250, 300, ms(0, 0, 5));
        ton(0, 420, 420, 300, ms(0, 0, 7));
        rauschen(0, 2600, 5, 600, ms(0, 0, 3));
        break;
    case EB_BS_HAMMER:
        hammer_auf_stahl(0, 600);
        break;
    case EB_BS_HOLZ:
        holz(0, 600);
        break;
    case EB_BS_GLOCKE:
        glocke(0, 1046, 420);
        break;
    case EB_BS_MUENZE:
        muenze(0, 2830, 300);
        break;
    case EB_BS_RELAIS_AN:
        rauschen(0, 2700, 5, 420, ms(0, 0, 7));
        ton(0, 1450, 1450, 380, ms(0, 0, 9));
        ton(0, 520, 520, 420, ms(0, 0, 12));
        break;
    case EB_BS_RELAIS_AB:
        rauschen(0, 2100, 5, 230, ms(0, 0, 6));
        ton(0, 1100, 1100, 200, ms(0, 0, 8));
        break;
    case EB_BS_SCHUTT:
        schutt();
        break;
    case EB_BS_PAPIER:
        papier();
        break;
    default:
        auspuffschlag();
        break;
    }
}

/* Mit gefenstertem Sinus auf die kleinere Rate umrechnen, sonst pfeift es */
static double gefiltert(double stelle, double grenze)
{
    const int weite = (int)(16 / grenze);
    const int mitte = (int)stelle;
    double summe = 0, gewicht = 0;
    int i;

    for (i = mitte - weite; i <= mitte + weite; i++) {
        const double t = i - stelle;
        const double x = 3.14159265358979 * t * grenze;
        const double g = (fabs(x) < 1e-9 ? 1 : sin(x) / x) * (0.5 + 0.5 * cos(3.14159265358979 * t / (weite + 1)));

        gewicht += g;
        if (i >= 0 && i < (int)ende) {
            summe += g * arbeit[i];
        }
    }
    return summe / gewicht;
}

static int stueck(int art) /* Ergebnis: Worte */
{
    const plan *p = &plaene[art];
    const int laenge = p->rate * p->ms / 1000 / 2 * 2;
    static double w[HOECHSTENS];
    double hoechster = 1;
    int i;

    ende = MS(p->ms);
    zufall = 1838u + (uint32_t)art;
    memset(arbeit, 0, sizeof(arbeit));
    klingen(art);
    for (i = 0; i < laenge; i++) {
        const int blende = laenge / 8;

        w[i] = gefiltert((double)i * EB_TON_RATE / p->rate, 0.92 * p->rate / EB_TON_RATE);
        if (i >= laenge - blende) { /* knackt sonst am Schluss */
            w[i] = w[i] * (laenge - 1 - i) / blende;
        }
        hoechster = fabs(w[i]) > hoechster ? fabs(w[i]) : hoechster;
    }
    for (i = 0; i < laenge; i++) {
        werte[anzahl++] = (signed char)lrint(w[i] * 127 / hoechster);
    }
    return laenge / 2;
}

static int welle(const int *teile)
{
    double w[WELLE], hoechster = 0;
    int i, k;

    for (i = 0; i < WELLE; i++) {
        w[i] = 0;
        for (k = 0; k < 5; k++) {
            w[i] += teile[k] * sin(2 * 3.14159265358979 * i * (k + 1) / WELLE);
        }
        hoechster = fabs(w[i]) > hoechster ? fabs(w[i]) : hoechster;
    }
    for (i = 0; i < WELLE; i++) {
        werte[anzahl++] = (signed char)lrint(w[i] * 127 / hoechster);
    }
    return WELLE / 2;
}

static FILE *anlegen(const char *ordner, const char *name)
{
    char pfad[1024];
    FILE *f;

    snprintf(pfad, sizeof(pfad), "%s/%s", ordner, name);
    f = fopen(pfad, "w");
    if (f == NULL) {
        fprintf(stderr, "%s laesst sich nicht schreiben\n", pfad);
    }
    return f;
}

int main(int argc, char *argv[])
{
    FILE *kopf, *f;
    int i;

    if (argc != 2) {
        fprintf(stderr, "Aufruf: alttoene Ordner\n");
        return 1;
    }
    kopf = anlegen(argv[1], "eb_alttoene.h");
    f = anlegen(argv[1], "eb_alttoene.c");
    if (kopf == NULL || f == NULL) {
        return 1;
    }
    fputs("/* Erzeugt von werkzeuge/alttoene.c, nicht von Hand ändern */\n#ifndef EB_ALTTOENE_H\n"
          "#define EB_ALTTOENE_H\n\n#include <stdint.h>\n\n"
          "typedef struct {\n    uint16_t ab, worte; /* in eb_at_werte */\n"
          "    uint16_t periode;   /* für die eigene Tonhöhe */\n"
          "    uint8_t bilder;     /* so lange klingt er */\n"
          "    uint32_t hoehe;     /* geteilt durch Hertz = Periode */\n} eb_at_baustein;\n\n", kopf);
    fprintf(kopf, "extern const eb_at_baustein eb_at_bausteine[%d];\n"
                  "extern const uint16_t eb_at_stille[1];\n"
                  "extern const uint16_t eb_at_werte[]; /* je Wort zwei Werte */\n\n#endif\n", EB_BAUSTEINE);
    fputs("/* Erzeugt von werkzeuge/alttoene.c, nicht von Hand ändern */\n#include \"eb_alttoene.h\"\n\n"
          "const uint16_t eb_at_stille[1] = {0};\n", f);
    fprintf(f, "const eb_at_baustein eb_at_bausteine[%d] = {\n", EB_BAUSTEINE);
    for (i = 0; i < EB_BAUSTEINE; i++) {
        const int ab = anzahl / 2;

        if (i < EB_BS_GEHALTEN) {
            const plan *p = &plaene[i];
            const int worte = stueck(i);
            const int periode = (TAKT + p->rate / 2) / p->rate;

            fprintf(f, "    {%d, %d, %d, %d, %ld},\n", ab, worte, periode, (p->ms + 19) / 20,
                    (long)((double)TAKT * p->hertz / p->rate));
        } else {
            const int worte = welle(obertoene[i - EB_BS_GEHALTEN]);

            fprintf(f, "    {%d, %d, 252, 0, %d},\n", ab, worte, TAKT / WELLE);
        }
    }
    fputs("};\nconst uint16_t eb_at_werte[] = {", f);
    for (i = 0; i < anzahl; i += 2) {
        fprintf(f, "%s0x%02X%02X,", i % 24 == 0 ? "\n    " : " ", (unsigned)(unsigned char)werte[i],
                (unsigned)(unsigned char)werte[i + 1]);
    }
    fputs("\n};\n", f);
    printf("Bausteine für den Amiga: %d Byte\n", anzahl);
    return fclose(kopf) != 0 || fclose(f) != 0;
}
