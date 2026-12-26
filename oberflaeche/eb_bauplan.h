/* Bauplan: Was würde das Werkzeug an dieser Stelle tun, was kostet es und
   geht das überhaupt? Ein Plan besteht aus Befehlen an den Kern, die
   zusammen einen Auftrag bilden. */
#ifndef EB_BAUPLAN_H
#define EB_BAUPLAN_H

#include <stdint.h>

#include "eb_welt.h"

#define EB_WERKZEUG_HAND 0 /* Karte verschieben */
#define EB_WERKZEUG_GLEIS 1
#define EB_WERKZEUG_BAHNHOF 2
#define EB_WERKZEUG_AUSWEICHE 3
#define EB_WERKZEUG_ABRISS 4
#define EB_WERKZEUG_TELEGRAF 5
#define EB_WERKZEUGE 6 /* Anzahl */

#define EB_PLAN_BEFEHLE 8

typedef struct {
    eb_befehl befehle[EB_PLAN_BEFEHLE];
    int32_t kosten;   /* auch, wenn das Geld nicht reicht */
    uint8_t anzahl;   /* 0 = hier gibt es nichts zu tun oder zu melden */
    uint8_t ergebnis; /* EB_OK oder der Grund, warum es nicht geht */
} eb_bauplan;

/* Plant für ein Werkzeug. Gleis und Abriss führen von a nach b, gerade und
   schräg in höchstens zwei Stücken: beim Bau auf dem günstigeren der beiden
   Wege. Liegen a und b auf demselben Feld, entfernt der Abriss, was dort
   steht: zuerst Bahnhof oder Ausweichstelle, dann das Gleis, zuletzt die
   Telegrafenleitung. Eine Leitung führt wie ein Gleis von a nach b. */
void eb_bauplan_rechnen(eb_bauplan *plan, const eb_welt *welt, uint8_t firma, uint8_t werkzeug,
                        eb_ort a, eb_ort b);

/* Führt den Plan aus, ganz oder gar nicht. Ergebnis wie eb_welt_befehl. */
uint8_t eb_bauplan_ausfuehren(const eb_bauplan *plan, eb_welt *welt);

#endif
