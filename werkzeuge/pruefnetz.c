#include "pruefnetz.h"

#include "eb_crc32.h"
#include "eb_nachricht.h"
#include "eb_netz.h"

#define BREITE 240
#define ZUEGE_JE_FIRMA (EB_MAX_ZUEGE / EB_MAX_FIRMEN)
#define BAHNHOEFE_JE_FIRMA (EB_MAX_BAHNHOEFE / EB_MAX_FIRMEN)

uint8_t pruefnetz_befehl(eb_welt *welt, uint8_t firma, uint8_t art, uint8_t x, uint8_t y,
                         uint8_t richtung, uint8_t laenge)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.firma = firma;
    b.art = art;
    b.x = x;
    b.y = y;
    b.richtung = richtung;
    b.laenge = laenge;
    return eb_welt_befehl(welt, &b);
}

/* Zweites Gleis von x, y aus, sechs Felder nach Osten, mit Signalen */
static uint8_t ausweiche(eb_welt *welt, uint8_t firma, uint8_t x, uint8_t y)
{
    uint8_t fehler = EB_OK;

    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, x, y, 1, 1);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, (uint8_t)(x + 1), (uint8_t)(y - 1), 2, 4);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, (uint8_t)(x + 5), (uint8_t)(y - 1), 3, 1);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_AUSWEICHE, x, y, 0, 0);
    return fehler;
}

/* Ebenso nach Süden */
static uint8_t ausweiche_quer(eb_welt *welt, uint8_t firma, uint8_t x, uint8_t y)
{
    uint8_t fehler = EB_OK;

    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, x, y, 3, 1);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, (uint8_t)(x + 1), (uint8_t)(y + 1), 4, 4);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, (uint8_t)(x + 1), (uint8_t)(y + 5), 5, 1);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_AUSWEICHE, x, y, 0, 0);
    return fehler;
}

/* Je Firma eine Leiter: zwei lange Strecken, alle 40 Felder verbunden */
static int strecken(eb_welt *welt, uint8_t firma)
{
    const uint8_t oben = (uint8_t)(firma * 48 + 10);
    const uint8_t unten = (uint8_t)(oben + 24);
    uint8_t fehler = EB_OK;
    uint8_t x;

    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GRUENDEN, 0, 0, 0, 0);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, 0, oben, 2, BREITE);
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, 0, unten, 2, BREITE);
    /* Auf der oberen gibt es Telegraf und dichte Zugfolge */
    fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_LEITUNG, 0, oben, 2, BREITE);
    for (x = 0; x < BREITE; x = (uint8_t)(x + 20)) {
        if (x % 40 == 0) {
            fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_GLEIS, x, oben, 4, 24);
            fehler |= ausweiche_quer(welt, firma, x, (uint8_t)(oben + 10));
        }
        fehler |= ausweiche(welt, firma, x, oben);
        fehler |= ausweiche(welt, firma, x, unten);
        fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_BAHNHOF, (uint8_t)(x + 10), oben, 0, 0);
        fehler |= pruefnetz_befehl(welt, firma, EB_BEFEHL_BAHNHOF, (uint8_t)(x + 10), unten, 0, 0);
    }
    return fehler == EB_OK;
}

static int zug(eb_welt *welt, uint8_t firma, uint8_t nr, uint8_t lokart)
{
    const uint8_t erster = (uint8_t)(firma * BAHNHOEFE_JE_FIRMA);
    const uint16_t feld = welt->bahnhoefe[erster + nr].feld;
    eb_befehl b = {0};
    uint8_t fehler = EB_OK;
    uint8_t i;

    b.tick = welt->tick;
    b.firma = firma;
    b.art = EB_BEFEHL_ZUG_KAUFEN;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    b.wert = lokart;
    fehler |= eb_welt_befehl(welt, &b);

    b.art = EB_BEFEHL_ZUG_WAGEN;
    b.nummer = (uint8_t)(firma * ZUEGE_JE_FIRMA + nr);
    b.anzahl = EB_MAX_WAGEN;
    for (i = 0; i < EB_MAX_WAGEN; i++) {
        b.liste[i] = (uint8_t)((nr + i) % welt->daten->anzahl_waren);
    }
    fehler |= eb_welt_befehl(welt, &b);

    /* Vier Halte kreuz und quer durch das Netz */
    b.art = EB_BEFEHL_ZUG_FAHRPLAN;
    b.anzahl = 4;
    for (i = 0; i < 4; i++) {
        b.liste[i] = (uint8_t)(erster + (nr + 7 * (i + 1)) % BAHNHOEFE_JE_FIRMA);
    }
    fehler |= eb_welt_befehl(welt, &b);
    return fehler == EB_OK;
}

int pruefnetz_bauen(eb_welt *welt, uint8_t lokart)
{
    int gut = 1;
    uint8_t firma, nr;

    for (firma = 0; firma < EB_MAX_FIRMEN; firma++) {
        gut = strecken(welt, firma) && gut;
    }
    for (firma = 0; firma < EB_MAX_FIRMEN; firma++) {
        for (nr = 0; nr < ZUEGE_JE_FIRMA; nr++) {
            gut = zug(welt, firma, nr, lokart) && gut;
        }
    }
    /* Die Bahnhöfe liegen nicht bei Städten. Für volle Last bekommt jeder
       trotzdem eine, das ginge im Spiel nicht. */
    for (nr = 0; nr < EB_MAX_BAHNHOEFE; nr++) {
        welt->bahnhoefe[nr].stadt = (uint8_t)(nr % EB_MAX_STAEDTE);
    }
    for (nr = 0; nr < EB_MAX_FIRMEN; nr++) {
        eb_nachricht_wege(welt, nr);
    }
    return gut;
}

uint32_t pruefnetz_wege(const eb_welt *welt, eb_wegsuche *suche, uint32_t *felder)
{
    uint32_t crc = EB_CRC32_START;
    uint8_t gesucht = 0;
    uint8_t a, b;

    *felder = 0;
    for (a = 0; a < welt->anzahl_staedte; a++) {
        for (b = (uint8_t)(a + 1); b < welt->anzahl_staedte && gesucht < PRUEFNETZ_SUCHEN; b++) {
            uint16_t feld = eb_karte_feld(welt->staedte[a].ort.x, welt->staedte[a].ort.y);
            const uint16_t ziel = eb_karte_feld(welt->staedte[b].ort.x, welt->staedte[b].ort.y);

            if (!eb_wegsuche_start(suche, welt, 0, feld, ziel)) {
                continue;
            }
            gesucht++;
            while (eb_wegsuche_weiter(suche, welt, 1) == EB_SUCHE_LAEUFT) {
                (*felder)++;
            }
            while (feld != ziel) {
                const uint8_t r = eb_wegsuche_richtung(suche, feld);

                if (r > 7) {
                    return 0;
                }
                crc = eb_crc32_u8(crc, r);
                feld = eb_karte_nachbar(feld, r);
            }
        }
    }
    return eb_crc32_ende(crc);
}

uint8_t pruefnetz_gegner(eb_welt *welt)
{
    uint8_t verkauft = 0;
    uint16_t i;
    uint8_t k;

    for (i = 0; i < 3000 && verkauft < 4; i++) {
        for (k = 0; k < EB_MAX_ZUEGE && verkauft < 4; k++) {
            eb_befehl b = {0};

            b.tick = welt->tick;
            b.firma = 1;
            b.nummer = k;
            b.art = EB_BEFEHL_ZUG_VERKAUFEN;
            verkauft = (uint8_t)(verkauft + (eb_welt_befehl(welt, &b) == EB_OK));
        }
        eb_welt_tick(welt);
    }
    welt->firmen[1].computer = 1;
    return (uint8_t)(verkauft == 4);
}
