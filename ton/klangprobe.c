/* Schreibt jedes Geräusch als WAV-Datei zum Anhören:
     klangprobe Ordner */
#include <stdio.h>

#include "eb_toene.h"

static const char *const namen[EB_TOENE] = {
    "klick", "gleis", "bahnhof", "abriss", "nein", "telegraf", "kasse",
    "erloes", "pfiff", "zeitung", "glocke", "titelmelodie", "auspuffschlag"};

static void zahl(FILE *f, uint32_t wert, int bytes)
{
    for (; bytes > 0; bytes--) {
        fputc((int)(wert & 255), f);
        wert >>= 8;
    }
}

int main(int argc, char *argv[])
{
    uint8_t n;

    if (argc != 2) {
        fprintf(stderr, "Aufruf: klangprobe Ordner\n");
        return 1;
    }
    eb_toene_rechnen();
    for (n = 0; n < EB_TOENE; n++) {
        const uint32_t laenge = eb_toene_laenge(n);
        const int16_t *werte = eb_toene_werte(n);
        char datei[1024];
        uint32_t i;
        FILE *f;

        snprintf(datei, sizeof(datei), "%s/%02d-%s.wav", argv[1], n + 1, namen[n]);
        f = fopen(datei, "wb");
        if (f == NULL) {
            fprintf(stderr, "%s laesst sich nicht schreiben\n", datei);
            return 1;
        }
        fputs("RIFF", f);
        zahl(f, 36 + 2 * laenge, 4);
        fputs("WAVEfmt ", f);
        zahl(f, 16, 4);
        zahl(f, 1, 2);
        zahl(f, 1, 2);
        zahl(f, EB_TON_RATE, 4);
        zahl(f, 2 * EB_TON_RATE, 4);
        zahl(f, 2, 2);
        zahl(f, 16, 2);
        fputs("data", f);
        zahl(f, 2 * laenge, 4);
        for (i = 0; i < laenge; i++) {
            zahl(f, (uint16_t)werte[i], 2);
        }
        if (fclose(f) != 0) {
            return 1;
        }
        printf("%s\n", datei);
    }
    return 0;
}
