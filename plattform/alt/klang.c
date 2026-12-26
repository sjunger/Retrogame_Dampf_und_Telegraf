#include "klang.h"

#define A 0
#define B 1
#define C 2
#define NUR_C ((uint8_t)(1u << C))

typedef struct {
    uint8_t bild; /* 20 Millisekunden */
    uint8_t stimme, baustein, laut, dauer;
    uint16_t hertz;
} note;
#define ENDE {255, 0, 0, 0, 0, 0}

/* --- Die Geräusche. Vorbild ist ton/eb_toene.c --- */

static const note klick[] = {{0, A, EB_BS_KLICK, 34, 0, 0}, ENDE};
static const note gleis[] = {{0, A, EB_BS_HAMMER, 42, 0, 0}, {10, A, EB_BS_HAMMER, 48, 0, 0},
                             {21, A, EB_BS_HAMMER, 56, 0, 0}, ENDE};
static const note bahnhof[] = {{0, A, EB_BS_HOLZ, 50, 0, 0}, {8, A, EB_BS_HOLZ, 42, 0, 0},
                               {17, A, EB_BS_HOLZ, 58, 0, 0}, {28, A, EB_BS_GLOCKE, 40, 0, 1046},
                               ENDE};
static const note abriss[] = {{0, A, EB_BS_SCHUTT, 60, 0, 0}, ENDE};
static const note nein[] = {{0, A, EB_BS_BRUMM, 40, 2, 170}, {7, A, EB_BS_BRUMM, 46, 3, 127}, ENDE};
/* Gemorst wird EB, das Relais klackt auch beim Loslassen */
static const note telegraf[] = {
    {0, A, EB_BS_RELAIS_AN, 56, 0, 0},  {3, A, EB_BS_RELAIS_AB, 30, 0, 0},
    {12, A, EB_BS_RELAIS_AN, 56, 0, 0}, {21, A, EB_BS_RELAIS_AB, 30, 0, 0},
    {24, A, EB_BS_RELAIS_AN, 56, 0, 0}, {27, A, EB_BS_RELAIS_AB, 30, 0, 0},
    {30, A, EB_BS_RELAIS_AN, 56, 0, 0}, {33, A, EB_BS_RELAIS_AB, 30, 0, 0},
    {36, A, EB_BS_RELAIS_AN, 56, 0, 0}, {39, A, EB_BS_RELAIS_AB, 30, 0, 0}, ENDE};
static const note kasse[] = {{0, A, EB_BS_MUENZE, 34, 0, 2650}, {3, B, EB_BS_MUENZE, 38, 0, 3050},
                             {6, A, EB_BS_MUENZE, 34, 0, 2480}, {11, B, EB_BS_MUENZE, 42, 0, 3330},
                             {13, A, EB_BS_MUENZE, 26, 0, 2830}, ENDE};
static const note erloes[] = {{0, A, EB_BS_MUENZE, 18, 0, 2830}, {4, A, EB_BS_MUENZE, 16, 0, 3330}, ENDE};
/* Drei Pfeifen zugleich, erst kurz, dann lang */
static const note pfiff[] = {
    {0, A, EB_BS_PFEIFE, 14, 4, 587},   {0, B, EB_BS_PFEIFE, 16, 4, 698},
    {0, C, EB_BS_PFEIFE, 16, 4, 880},   {12, A, EB_BS_PFEIFE, 16, 18, 587},
    {12, B, EB_BS_PFEIFE, 18, 18, 698}, {12, C, EB_BS_PFEIFE, 18, 18, 880}, ENDE};
static const note zeitung[] = {{0, A, EB_BS_PAPIER, 44, 0, 0}, ENDE};
static const note glocke[] = {{0, A, EB_BS_GLOCKE, 40, 0, 784}, {16, B, EB_BS_GLOCKE, 52, 0, 1046}, ENDE};

typedef struct {
    const note *noten;
    uint8_t laenge;  /* Bilder, so lange bleibt die Stimme A belegt */
    uint8_t rang;    /* der höhere unterbricht den niedrigeren */
    uint8_t sperre; /* bis zum nächsten Mal, in 16 Bildern: Viele Züge sollen nicht lärmen */
} geraeusch;

/* In der Reihenfolge der Nummern, ohne die Melodie */
static const geraeusch geraeusche[EB_KLANG_MELODIE] = {
    {klick, 3, 0, 0},      {gleis, 32, 3, 0},    {bahnhof, 75, 3, 0},   {abriss, 40, 3, 0},
    {nein, 16, 3, 1},      {telegraf, 42, 2, 5}, {kasse, 24, 3, 0},     {erloes, 14, 1, 8},
    {pfiff, 36, 1, 16},    {zeitung, 31, 2, 2},  {glocke, 65, 2, 4}};

/* Diese warten, bis das laufende Geräusch zu Ende ist, statt auszufallen */
#define WARTET ((uint16_t)((1u << EB_KLANG_TELEGRAF) | (1u << EB_KLANG_ZEITUNG) \
                           | (1u << EB_KLANG_GLOCKE) | (1u << EB_KLANG_PFIFF)))

/* --- Vom Spiel an den Interrupt. Jede Seite schreibt nur, was die andere erwartet --- */

static uint16_t gesammelt;
static volatile uint16_t neue; /* 0 = abgeholt */
static volatile uint16_t gespielt;
static volatile uint8_t lautstaerke, fahrt_ziel, fahrt_tempo = 1, melodie_erlaubt = 1;
static uint32_t fahrt_ms;

void eb_klangwerk_spielen(uint16_t klaenge)
{
    gesammelt = (uint16_t)(gesammelt | klaenge);
    if (gesammelt != 0 && neue == 0) {
        neue = gesammelt;
        gesammelt = 0;
    }
}

void eb_klangwerk_einstellen(uint8_t laut, uint8_t fahrt, uint8_t tempo)
{
    lautstaerke = laut;
    fahrt_ziel = fahrt;
    fahrt_tempo = (uint8_t)(tempo >= 2 ? 2 : 1);
}

void eb_klangwerk_weiter(eb_spiel *s, uint32_t ms)
{
    uint8_t fahrt = fahrt_ziel;

    melodie_erlaubt = s->kein_spiel;
    /* Wo die Züge sind, ändert sich langsam, die Suche kostet aber Zeit */
    if (!eb_spiel_laeuft(s) || s->lautstaerke == 0) {
        fahrt = 0;
        fahrt_ms = 0;
    } else if (ms - fahrt_ms >= 300) {
        fahrt = eb_klang_fahrt(s);
        fahrt_ms = ms;
    }
    eb_klangwerk_einstellen(s->lautstaerke, fahrt, s->tempo);
    eb_klangwerk_spielen(eb_klang_abholen(s));
}

void eb_klangwerk_halt(void)
{
    fahrt_ziel = 0;
    fahrt_ms = 0;
}

uint16_t eb_klangwerk_gespielt(void)
{
    const uint16_t g = gespielt;

    gespielt = 0;
    return g;
}

/* --- Ab hier alles im Interrupt --- */

static const note *naechste; /* 0 = kein Geräusch */
static uint8_t bild, laenge, rang;
static uint8_t belegt; /* Stimmen, auf denen das Geräusch noch spielt */
static uint16_t wartend;
static uint8_t sperren[EB_KLANG_MELODIE];
static uint8_t takt;

static void anfangen(uint8_t nummer)
{
    const geraeusch *g = &geraeusche[nummer];
    const note *n;

    naechste = g->noten;
    bild = 0;
    laenge = g->laenge;
    rang = g->rang;
    belegt = 0;
    for (n = g->noten; n->bild != 255; n++) {
        belegt = (uint8_t)(belegt | (1u << n->stimme));
    }
    sperren[nummer] = g->sperre;
    gespielt = (uint16_t)(gespielt | (1u << nummer));
}

static void geraeusch_waehlen(void)
{
    uint8_t beste = EB_KLANG_MELODIE;
    uint8_t i;

    for (i = 0; i < EB_KLANG_MELODIE; i++) {
        const uint16_t bit = (uint16_t)(1u << i);

        if ((wartend & bit) == 0) {
            continue;
        }
        if (sperren[i] > 0) {
            wartend = (uint16_t)(wartend & ~bit);
        } else if (beste == EB_KLANG_MELODIE || geraeusche[i].rang > geraeusche[beste].rang) {
            beste = i;
        }
    }
    if (beste < EB_KLANG_MELODIE && (naechste == 0 || geraeusche[beste].rang >= rang)
        && (naechste == 0 || (WARTET & (1u << beste)) == 0)) {
        anfangen(beste);
        wartend = (uint16_t)(wartend & ~(1u << beste));
    }
    wartend &= WARTET;
}

static void geraeusch_weiter(void)
{
    if (naechste == 0) {
        return;
    }
    for (; naechste->bild == bild; naechste++) {
        eb_stimme_an(naechste->stimme, naechste->baustein, naechste->hertz, naechste->laut,
                     naechste->dauer);
    }
    if (++bild >= laenge) {
        naechste = 0;
        belegt = 0;
    }
}

/* --- Titelmelodie, dieselbe wie am Desktop --- */

/* Note (60 = c') und Länge in Achteln. Acht Takte */
static const uint8_t oben[][2] = {
    {67, 2}, {72, 2}, {76, 2}, {74, 1}, {72, 1}, {74, 2}, {71, 2}, {67, 4},
    {69, 2}, {72, 2}, {77, 2}, {76, 1}, {74, 1}, {74, 2}, {76, 1}, {74, 1}, {71, 4},
    {72, 2}, {76, 2}, {79, 2}, {76, 1}, {72, 1}, {81, 2}, {77, 2}, {74, 4},
    {76, 2}, {72, 2}, {74, 2}, {71, 2}, {72, 6}};
/* Grundton, Quinte und Akkord je Takt */
static const uint8_t unten[8][4] = {{48, 43, 64, 67}, {43, 50, 62, 67}, {41, 48, 65, 69},
                                    {43, 50, 62, 65}, {48, 43, 64, 67}, {41, 50, 62, 65},
                                    {43, 47, 62, 65}, {48, 43, 64, 67}};
#define SCHLUSS 58 /* ab dieser Achtel klingt nur noch der Schlussakkord */
#define BLENDE 24  /* Bilder, so lange klingt sie beim Spielbeginn aus */

static uint8_t melodie_an;
static uint8_t achtel, achtel_rest, oben_stelle, oben_rest;
static uint8_t blende;

static uint16_t notenhoehe(uint8_t n)
{
    static const uint16_t oktave[12] = {2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951};
    uint8_t schieben = 8; /* oben steht die Oktave ab 96 */

    for (; n >= 12; n = (uint8_t)(n - 12)) {
        schieben--;
    }
    return (uint16_t)((oktave[n] + (1u << schieben >> 1)) >> schieben);
}

static void melodienote(uint8_t stimme, uint8_t baustein, uint8_t n, uint8_t laut, uint8_t dauer)
{
    if ((belegt & (1u << stimme)) == 0) {
        laut = blende > 0 ? (uint8_t)((uint16_t)laut * blende / BLENDE) : laut;
        eb_stimme_an(stimme, baustein, notenhoehe(n), laut, dauer);
    }
}

static void melodie_weiter(void)
{
    const uint8_t *begleitung;

    if (!melodie_an) {
        return;
    }
    if (!melodie_erlaubt && blende == 0) {
        blende = BLENDE;
    } else if (blende > 0 && --blende == 0) {
        melodie_an = 0;
        return;
    }
    if (achtel_rest > 0) {
        achtel_rest--;
        return;
    }
    achtel_rest = (uint8_t)(10 + (achtel & 1)); /* 230 Millisekunden */
    if (achtel == 64) {
        melodie_an = 0;
        return;
    }
    begleitung = unten[achtel >> 3];
    if (oben_rest == 0 && oben_stelle < sizeof oben / sizeof oben[0]) {
        const uint8_t lang = oben[oben_stelle][1];

        melodienote(A, EB_BS_ORGEL, oben[oben_stelle][0], 26, (uint8_t)(lang * 7));
        oben_rest = lang;
        oben_stelle++;
    }
    if (oben_rest > 0) { /* die letzten zwei Achtel sind Pause */
        oben_rest--;
    }
    if (achtel == SCHLUSS) {
        melodienote(B, EB_BS_BASS, begleitung[0], 34, 40);
        melodienote(C, EB_BS_ORGEL, begleitung[2], 14, 40);
    } else if (achtel < SCHLUSS && (achtel & 1) == 0) {
        melodienote(B, EB_BS_BASS, begleitung[(achtel & 2) >> 1], 40, 3);
    } else if (achtel < SCHLUSS) {
        melodienote(C, EB_BS_ORGEL, begleitung[2 + ((achtel & 2) >> 1)], 14, 2);
    }
    achtel++;
}

/* --- Fahrgeräusch: vier Schläge je Umdrehung, der erste etwas kräftiger --- */

static uint8_t fahrt, schlag, schlag_in;

static void fahrt_weiter(void)
{
    static const uint8_t betont[4] = {32, 21, 26, 22};

    if (schlag_in > 0) {
        schlag_in--;
        return;
    }
    if (fahrt == 0 && fahrt_ziel == 0) {
        schlag = 0;
        return;
    }
    fahrt = (uint8_t)(((uint16_t)fahrt + fahrt_ziel) >> 1); /* wird allmählich lauter und leiser */
    if (fahrt > 3 && (belegt & NUR_C) == 0 && !melodie_an) {
        const uint8_t laut = (uint8_t)((uint16_t)betont[schlag] * fahrt >> 8);

        if (laut > 0) {
            eb_stimme_an(C, EB_BS_DAMPF, 0, laut, 0);
        }
    }
    schlag = (uint8_t)((schlag + 1) & 3);
    schlag_in = (uint8_t)(fahrt_tempo == 2 ? 9 : 13);
}

void eb_klangwerk_bild(void)
{
    uint8_t i;

    takt++;
    for (i = 0; (takt & 15) == 0 && i < EB_KLANG_MELODIE; i++) {
        if (sperren[i] > 0) {
            sperren[i]--;
        }
    }
    if (neue != 0) {
        wartend = (uint16_t)(wartend | neue);
        neue = 0;
        if ((wartend & (1u << EB_KLANG_MELODIE)) != 0) {
            melodie_an = 1;
            achtel = 0;
            achtel_rest = 0;
            oben_stelle = 0;
            oben_rest = 0;
            blende = 0;
            gespielt = (uint16_t)(gespielt | (1u << EB_KLANG_MELODIE));
            wartend = (uint16_t)(wartend & ~(1u << EB_KLANG_MELODIE));
        }
    }
    if (wartend != 0) {
        geraeusch_waehlen();
    }
    geraeusch_weiter();
    melodie_weiter();
    fahrt_weiter();
    eb_stimmen_bild(lautstaerke);
}

uint8_t eb_klangwerk_beschaeftigt(void)
{
    return (uint8_t)(naechste != 0 || melodie_an || neue != 0 || wartend != 0);
}
