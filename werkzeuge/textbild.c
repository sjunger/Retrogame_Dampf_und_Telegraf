/* Zeigt Schrift und alle Texte beider Sprachen als BMP-Bild.
   Aufruf: textbild Datei.bmp
   Oben alle Zeichen, darunter links Deutsch und rechts Englisch.
   Für {1}, {2} usw. wird die Zahl 1.838 eingesetzt, bei Einzahl die 1. */
#include <stdio.h>

#include "bmp.h"
#include "eb_schrift.h"
#include "eb_text.h"

#define BREITE 480
#define HOEHE (60 + (EB_TEXT_ANZAHL + 2) * 11)

static const unsigned char farben[3][3] = {{240, 230, 205}, {45, 35, 30}, {175, 160, 130}};
static unsigned char punkte[BREITE * HOEHE];

static int zeichen_malen(int x, int y, int code)
{
    const int nr = code - EB_SCHRIFT_ERSTES;
    int zx, zy;

    if (nr < 0 || nr >= EB_SCHRIFT_ANZAHL) {
        return 0;
    }
    for (zy = 0; zy < EB_SCHRIFT_HOEHE; zy++) {
        for (zx = 0; zx < 8; zx++) {
            if ((eb_schrift_muster[nr][zy] & (0x80 >> zx)) != 0 && x + zx < BREITE
                && y + zy < HOEHE) {
                punkte[(y + zy) * BREITE + x + zx] = 1;
            }
        }
    }
    return eb_schrift_breite[nr];
}

static int text_malen(int x, int y, const uint8_t *text)
{
    const int links = x;

    for (; *text != 0; text++) {
        if (*text == 10) {
            x = links;
            y += 11;
        } else {
            x += zeichen_malen(x, y, *text);
        }
    }
    return y + 11;
}

int main(int argc, char *argv[])
{
    static const uint8_t *const quelle[2] = {eb_texte_de, eb_texte_en};
    const uint32_t groesse[2] = {EB_TEXTE_DE_GROESSE, EB_TEXTE_EN_GROESSE};
    int i, s, x, y;

    if (argc != 2) {
        fprintf(stderr, "Aufruf: textbild Datei.bmp\n");
        return 1;
    }
    x = 6;
    y = 6;
    for (i = 0; i < EB_SCHRIFT_ANZAHL; i++) {
        if (x > BREITE - 16) {
            x = 6;
            y += 13;
        }
        x += zeichen_malen(x, y, EB_SCHRIFT_ERSTES + i) + 3;
    }
    for (i = 0; i < BREITE; i++) {
        punkte[50 * BREITE + i] = 2;
    }
    for (s = 0; s < 2; s++) {
        eb_texte texte;

        if (!eb_texte_oeffnen(&texte, quelle[s], groesse[s])) {
            fprintf(stderr, "Textdaten sind beschädigt\n");
            return 1;
        }
        y = 58;
        for (i = 0; i < EB_TEXT_ANZAHL; i++) {
            const int eins = i == TXT_TAGE_EINS || i == TXT_TALER_EINS;
            uint8_t zahl[15];
            uint8_t zeile[128];
            const uint8_t *werte[9];
            int w;

            eb_text_zahl(&texte, eins ? 1 : 1838, zahl, sizeof(zahl));
            for (w = 0; w < 9; w++) {
                werte[w] = zahl;
            }
            eb_text_einsetzen(eb_text(&texte, (uint16_t)i), werte, 9, zeile, sizeof(zeile));
            y = text_malen(6 + s * BREITE / 2, y, zeile);
        }
    }
    return bmp_schreiben(argv[1], punkte, BREITE, HOEHE, 3, farben);
}
