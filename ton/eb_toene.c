#include "eb_toene.h"

#define MS(t) ((uint32_t)(t) * (EB_TON_RATE / 50) / 20)
#define SPITZE 26000 /* so laut ist die lauteste Stelle jedes Geräuschs */

/* Längen in Millisekunden, in der Reihenfolge der Nummern */
#define MELODIE_MS 16000
static const uint16_t dauer[EB_TOENE] = {60,  760, 1900, 900, 380,        1000, 650,
                                         330, 900, 620,  2000, MELODIE_MS, 260};

static int16_t speicher[MS(60 + 760 + 1900 + 900 + 380 + 1000 + 650 + 330 + 900 + 620 + 2000
                           + MELODIE_MS + 260) + EB_TOENE];
static uint32_t anfang[EB_TOENE + 1];

static int32_t arbeit[MS(MELODIE_MS) + 1]; /* hier entsteht ein Geräusch */
static uint32_t ende;                      /* so viele Werte hat es */
static uint32_t zufall;

/* Sinus, winkel 0 bis 2^32 = eine Schwingung, Ergebnis -32768 bis 32768.
   Näherung von Bhaskara I., auf 0,2 % genau */
static int32_t sinus(uint32_t winkel)
{
    const int64_t p = (winkel >> 16) & 0x7FFF;
    const int64_t q = p * (32768 - p);
    const int32_t wert = (int32_t)(16 * q * 32768 / ((int64_t)5 * 32768 * 32768 - 4 * q));

    return (winkel & 0x80000000u) != 0 ? -wert : wert;
}

static int32_t rauschwert(void) /* -32768 bis 32767 */
{
    zufall ^= zufall << 13;
    zufall ^= zufall >> 17;
    zufall ^= zufall << 5;
    return (int32_t)(zufall & 0xFFFF) - 32768;
}

/* Lautstärke im Verlauf: steigt an, bleibt, klingt danach aus. Zeiten in
   Werten, aus = Zeit, in der sie auf ein gutes Drittel fällt */
typedef struct {
    uint32_t an;
    uint32_t halten;
    uint32_t aus;
} verlauf;

typedef struct {
    uint32_t t;
    int32_t staerke; /* 0 bis 2^24 */
} huelle;

static int32_t huelle_weiter(huelle *h, const verlauf *v) /* 0 bis 4096 */
{
    if (h->t < v->an) {
        h->staerke = (int32_t)((int64_t)(1 << 24) * (h->t + 1) / v->an);
    } else if (h->t < v->an + v->halten || v->aus == 0) {
        h->staerke = 1 << 24;
    } else {
        h->staerke -= (int32_t)((uint32_t)h->staerke / v->aus);
        if (h->staerke < (1 << 24) / 2000) {
            h->staerke = 0; /* nicht mehr zu hören */
        }
    }
    h->t++;
    return h->staerke / 4096;
}

static verlauf ms(uint32_t an, uint32_t halten, uint32_t aus)
{
    verlauf v;

    v.an = MS(an) + 1;
    v.halten = MS(halten);
    v.aus = MS(aus) + 1;
    return v;
}

static uint32_t schrittweite(uint32_t millihertz)
{
    return (uint32_t)(((uint64_t)millihertz << 32) / ((uint64_t)1000 * EB_TON_RATE));
}

/* Ein reiner Ton. von und bis in Hertz: Er gleitet während des Anstiegs */
static void ton(uint32_t start, uint32_t von, uint32_t bis, int32_t laut, verlauf v)
{
    huelle h = {0, 0};
    uint32_t winkel = 0, i;

    for (i = start; i < ende; i++) {
        const int32_t s = huelle_weiter(&h, &v);
        const uint32_t hoehe =
            h.t < v.an ? (uint32_t)((int64_t)von * 1000
                                    + ((int64_t)bis - (int64_t)von) * 1000 * h.t / v.an)
                       : bis * 1000;

        if (s == 0 && h.t > v.an) {
            break;
        }
        arbeit[i] += sinus(winkel) / 64 * laut / 512 * s / 4096;
        winkel += schrittweite(hoehe);
    }
}

/* Rauschen, bei dem die Höhe hertz hervorsticht. breit: 1 = pfeifend, 8 = dumpf */
static void rauschen(uint32_t start, uint32_t hertz, int32_t breit, int32_t laut, verlauf v)
{
    /* Zwei Filterstufen, f = 2 * sin(pi * hertz / Rate) in 1/4096 */
    const int32_t f = sinus((uint32_t)(((uint64_t)hertz << 31) / EB_TON_RATE)) / 4;
    huelle h = {0, 0};
    int32_t tief = 0, band = 0;
    uint32_t i;

    for (i = start; i < ende; i++) {
        const int32_t s = huelle_weiter(&h, &v);
        int32_t hoch;

        if (s == 0 && h.t > v.an) {
            break;
        }
        tief += (int32_t)((int64_t)f * band / 4096);
        hoch = rauschwert() / 4 - tief - (int32_t)((int64_t)band * breit / 8);
        band += (int32_t)((int64_t)f * hoch / 4096);
        arbeit[i] += band / 16 * laut / 512 * s / 4096;
    }
}

/* --- Die Geräusche --- */

static void hammer_auf_stahl(uint32_t start, int32_t laut)
{
    ton(start, 1180, 1180, laut / 2, ms(0, 0, 70));
    ton(start, 2390, 2390, laut / 2, ms(0, 0, 50));
    ton(start, 3870, 3870, laut / 3, ms(0, 0, 35));
    ton(start, 5610, 5610, laut / 5, ms(0, 0, 20));
    ton(start, 190, 130, laut * 3 / 4, ms(1, 0, 25));
    rauschen(start, 2400, 6, laut * 3 / 4, ms(0, 0, 6));
}

static void holz(uint32_t start, int32_t laut)
{
    ton(start, 330, 300, laut, ms(1, 0, 28));
    ton(start, 545, 520, laut / 2, ms(1, 0, 18));
    rauschen(start, 900, 6, laut * 2, ms(0, 0, 9));
}

static void glocke(uint32_t start, uint32_t hoehe, int32_t laut)
{
    /* Teiltöne einer Glocke in Hundertsteln des Schlagtons */
    static const uint16_t teil[7] = {50, 100, 120, 150, 200, 272, 384};
    static const uint16_t staerke[7] = {30, 100, 45, 35, 60, 30, 15}; /* Prozent */
    static const uint16_t klingt[7] = {900, 620, 520, 400, 330, 200, 110};
    uint8_t i;

    for (i = 0; i < 7; i++) {
        const uint32_t f = hoehe * teil[i] / 100;

        ton(start, f, f, laut * staerke[i] / 100, ms(1, 0, klingt[i]));
    }
    rauschen(start, 3000, 6, laut / 2, ms(0, 0, 4));
}

static void muenze(uint32_t start, uint32_t hoehe, int32_t laut)
{
    ton(start, hoehe, hoehe, laut, ms(0, 0, 75));
    ton(start, hoehe * 151 / 100, hoehe * 151 / 100, laut / 2, ms(0, 0, 55));
    ton(start, hoehe * 214 / 100, hoehe * 214 / 100, laut / 3, ms(0, 0, 30));
    rauschen(start, 3400, 4, laut / 2, ms(0, 0, 3));
}

static void dampfpfeife(uint32_t start, uint32_t halten, int32_t laut)
{
    static const uint16_t pfeifen[3] = {587, 698, 880}; /* drei Pfeifen zugleich */
    uint8_t i;

    for (i = 0; i < 3; i++) {
        const uint32_t f = pfeifen[i];
        const verlauf v = ms(55, halten, 45);

        ton(start, f * 88 / 100, f, laut, v);
        ton(start, f * 88 / 100 * 2, f * 2, laut / 3, v);
        ton(start, f * 88 / 100 * 3, f * 3, laut / 8, v);
    }
    rauschen(start, 1900, 5, laut / 2, ms(25, halten, 60));
}

/* Das Relais klackt beim Anziehen und leiser beim Loslassen. Gemorst wird EB */
static void telegraf(void)
{
    static const char zeichen[] = ". -...";
    const uint32_t kurz = MS(62);
    uint32_t t = 0;
    uint8_t i;

    for (i = 0; zeichen[i] != 0; i++) {
        if (zeichen[i] == ' ') {
            t += 2 * kurz;
            continue;
        }
        rauschen(t, 2700, 5, 420, ms(0, 0, 7));
        ton(t, 1450, 1450, 380, ms(0, 0, 9));
        ton(t, 520, 520, 420, ms(0, 0, 12));
        t += zeichen[i] == '-' ? 3 * kurz : kurz;
        rauschen(t, 2100, 5, 230, ms(0, 0, 6));
        ton(t, 1100, 1100, 200, ms(0, 0, 8));
        t += kurz;
    }
}

static void schutt(void)
{
    uint32_t t = 0;
    int32_t laut = 1000;

    rauschen(0, 260, 7, 1500, ms(4, 60, 170));
    while (t < MS(560)) {
        rauschen(t, 500 + (uint32_t)(rauschwert() + 32768) / 40, 4, laut, ms(1, 0, 18));
        ton(t, 210, 120, laut / 3, ms(2, 0, 22));
        t += MS(18) + (uint32_t)(rauschwert() + 32768) / 60;
        laut = laut * 94 / 100;
    }
}

static void papier(void)
{
    static const uint16_t beginn[4] = {0, 130, 250, 410};
    static const uint16_t laenge[4] = {70, 60, 110, 30};
    uint8_t i;

    for (i = 0; i < 4; i++) {
        uint32_t t;

        rauschen(MS(beginn[i]), 2600 + 200u * i, 7, 420, ms(laenge[i] / 2, laenge[i] / 3, 30));
        /* Knistern */
        for (t = 0; t < MS(laenge[i]); t += MS(5) + (uint32_t)(rauschwert() + 32768) / 300) {
            rauschen(MS(beginn[i]) + t, 3300, 5, 500 + rauschwert() / 90, ms(0, 0, 2));
        }
    }
}

static void auspuffschlag(void)
{
    rauschen(0, 420, 6, 1500, ms(9, 12, 42));
    rauschen(0, 1500, 7, 480, ms(6, 8, 26));
    ton(0, 120, 74, 420, ms(12, 0, 34));
}

/* --- Titelmelodie, für dieses Spiel geschrieben --- */

#define ACHTEL 230 /* Millisekunden */

static uint32_t notenhoehe(uint8_t note) /* 60 = c', Ergebnis in Hertz */
{
    static const uint32_t oktave[12] = {261626, 277183, 293665, 311127, 329628, 349228,
                                        369994, 391995, 415305, 440000, 466164, 493883};
    uint32_t f = oktave[note % 12];

    for (; note >= 72; note = (uint8_t)(note - 12)) {
        f *= 2;
    }
    for (; note < 60; note = (uint8_t)(note + 12)) {
        f /= 2;
    }
    return (f + 500) / 1000;
}

static void melodie(void)
{
    /* Note und Länge in Achteln, 0 = Pause. Acht Takte */
    static const uint8_t oben[][2] = {
        {67, 2}, {72, 2}, {76, 2}, {74, 1}, {72, 1}, {74, 2}, {71, 2}, {67, 4},
        {69, 2}, {72, 2}, {77, 2}, {76, 1}, {74, 1}, {74, 2}, {76, 1}, {74, 1}, {71, 4},
        {72, 2}, {76, 2}, {79, 2}, {76, 1}, {72, 1}, {81, 2}, {77, 2}, {74, 4},
        {76, 2}, {72, 2}, {74, 2}, {71, 2}, {72, 6}};
    /* Grundton, Quinte und Akkord je Takt */
    static const uint8_t unten[8][4] = {{48, 43, 64, 67}, {43, 50, 62, 67}, {41, 48, 65, 69},
                                        {43, 50, 62, 65}, {48, 43, 64, 67}, {41, 50, 62, 65},
                                        {43, 47, 62, 65}, {48, 43, 64, 67}};
    uint32_t t = 0;
    uint8_t i, k;

    for (i = 0; i < sizeof(oben) / sizeof(oben[0]); i++) {
        const uint32_t f = notenhoehe(oben[i][0]);
        const uint32_t lang = oben[i][1] * (uint32_t)ACHTEL;
        const verlauf v = ms(14, lang * 6 / 10, lang / 7 + 40);

        /* Klang einer kleinen Drehorgel: vor allem ungerade Obertöne */
        ton(t, f, f, 420, v);
        ton(t, 2 * f, 2 * f, 90, v);
        ton(t, 3 * f, 3 * f, 110, v);
        ton(t, 5 * f, 5 * f, 35, v);
        rauschen(t, 3 * f, 2, 60, ms(4, 0, 20));
        t += MS(lang);
    }
    for (i = 0; i < 64; i++) {
        const uint8_t *takt = unten[i / 8];

        t = i * MS(ACHTEL);
        if (i >= 58) {
            break; /* Schlussakkord */
        }
        if (i % 2 == 0) {
            const uint32_t f = notenhoehe(takt[i % 4 / 2]);

            ton(t, f, f, 420, ms(5, 60, 110));
            ton(t, 2 * f, 2 * f, 170, ms(5, 40, 80));
            rauschen(t, 500, 6, i % 8 == 0 ? 420 : 280, ms(5, 10, 30)); /* die Lok fährt mit */
        } else {
            for (k = 2; k < 4; k++) {
                const uint32_t f = notenhoehe(takt[k]);

                ton(t, f, f, 130, ms(6, 50, 50));
                ton(t, 3 * f, 3 * f, 30, ms(6, 40, 40));
            }
            rauschen(t, 900, 6, 170, ms(3, 5, 16));
        }
    }
    for (k = 0; k < 4; k++) {
        const uint32_t f = notenhoehe(unten[7][k]);

        ton(t, f, f, 190, ms(8, 700, 260));
    }
}

/* --- */

static void bauen(uint8_t nummer)
{
    switch (nummer) {
    case EB_KLANG_KLICK:
        ton(0, 1250, 1250, 300, ms(0, 0, 5));
        ton(0, 420, 420, 300, ms(0, 0, 7));
        rauschen(0, 2600, 5, 600, ms(0, 0, 3));
        break;
    case EB_KLANG_GLEIS:
        hammer_auf_stahl(0, 420);
        hammer_auf_stahl(MS(210), 520);
        hammer_auf_stahl(MS(420), 600);
        break;
    case EB_KLANG_BAHNHOF:
        holz(0, 600);
        holz(MS(170), 500);
        holz(MS(340), 700);
        glocke(MS(560), 1046, 420);
        break;
    case EB_KLANG_ABRISS:
        schutt();
        break;
    case EB_KLANG_NEIN:
        ton(0, 175, 165, 600, ms(4, 40, 30));
        ton(0, 350, 330, 240, ms(4, 40, 25));
        ton(0, 525, 495, 160, ms(4, 30, 20));
        ton(MS(150), 131, 123, 700, ms(4, 60, 45));
        ton(MS(150), 262, 246, 280, ms(4, 60, 35));
        ton(MS(150), 393, 369, 180, ms(4, 40, 25));
        break;
    case EB_KLANG_TELEGRAF:
        telegraf();
        break;
    case EB_KLANG_KASSE:
        muenze(0, 2650, 300);
        muenze(MS(70), 3050, 340);
        muenze(MS(125), 2480, 300);
        muenze(MS(215), 3330, 380);
        muenze(MS(262), 2830, 220);
        break;
    case EB_KLANG_ERLOES:
        muenze(0, 2830, 300);
        muenze(MS(75), 3330, 260);
        break;
    case EB_KLANG_PFIFF:
        dampfpfeife(0, 70, 330);
        dampfpfeife(MS(240), 330, 380);
        break;
    case EB_KLANG_ZEITUNG:
        papier();
        break;
    case EB_KLANG_GLOCKE:
        glocke(0, 784, 420);
        glocke(MS(330), 1046, 420);
        break;
    case EB_KLANG_MELODIE:
        melodie();
        break;
    default: /* EB_TON_DAMPF */
        auspuffschlag();
        break;
    }
}

void eb_toene_rechnen(void)
{
    uint8_t n;

    if (anfang[EB_TOENE] != 0) {
        return; /* schon fertig */
    }
    for (n = 0; n < EB_TOENE; n++) {
        const uint32_t weich = MS(8);
        int16_t *ziel = &speicher[anfang[n]];
        int32_t hoechster = 1;
        uint32_t i;

        ende = MS(dauer[n]);
        zufall = 1838u + n;
        for (i = 0; i < ende; i++) {
            arbeit[i] = 0;
        }
        bauen(n);
        for (i = 0; i < ende; i++) {
            const int32_t betrag = arbeit[i] < 0 ? -arbeit[i] : arbeit[i];

            if (i + weich > ende) { /* knackt sonst am Schluss */
                arbeit[i] = (int32_t)((int64_t)arbeit[i] * (ende - 1 - i) / weich);
            }
            hoechster = betrag > hoechster ? betrag : hoechster;
        }
        for (i = 0; i < ende; i++) {
            ziel[i] = (int16_t)((int64_t)arbeit[i] * SPITZE / hoechster);
        }
        anfang[n + 1] = anfang[n] + ende;
    }
}

uint32_t eb_toene_laenge(uint8_t t)
{
    return t < EB_TOENE ? anfang[t + 1] - anfang[t] : 0;
}

const int16_t *eb_toene_werte(uint8_t t)
{
    return &speicher[anfang[t < EB_TOENE ? t : 0]];
}
