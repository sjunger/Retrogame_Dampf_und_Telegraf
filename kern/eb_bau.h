/* Gleise und Bahnhöfe: planen (prüfen, Kosten berechnen) und ausführen.

   Ein Gleisstück verbindet die Mitten zweier benachbarter Felder, auch schräg.
   Es kostet den Mittelwert beider Geländepreise, schräg das 1,4-fache.
   Regeln:
   - Ein Feld mit Gleis gehört einer Firma, andere dürfen es nur gerade
     überqueren, siehe eb_kreuzung.h.
   - Zwei schräge Gleisstücke dürfen sich nicht zwischen den Feldern kreuzen.
   - Ein Bahnhof steht auf einem Feld mit eigenem Gleis, höchstens einer je Feld.
   - Für Ausweichstellen gilt dasselbe. Zwei Halteplätze (Bahnhof oder
     Ausweichstelle) dürfen nicht direkt durch ein Gleisstück verbunden sein.
   - Unter einem Halteplatz muss mindestens ein Gleisstück bleiben.
   - Was ein Zug gerade benutzt, lässt sich nicht abreißen. */
#ifndef EB_BAU_H
#define EB_BAU_H

#include <stdint.h>

#include "eb_welt.h"

/* Prüft einen Baubefehl einer gegründeten Firma, ohne etwas zu ändern.
   Ergebnis EB_OK oder der Grund der Ablehnung. kosten in Taler. */
uint8_t eb_bau_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);

/* Führt einen Befehl aus, den eb_bau_planen erlaubt hat, ohne zu bezahlen */
void eb_bau_ausfuehren(eb_welt *welt, const eb_befehl *befehl);

/* Vor dem Bezahlen und Ausführen: merkt sich, was der Befehl verändert */
void eb_bau_merken(eb_welt *welt, const eb_befehl *befehl);

/* "Rückgängig", wie eb_bau_planen und eb_bau_ausfuehren. Kosten sind negativ,
   wenn es Geld zurückgibt. */
uint8_t eb_bau_rueck_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);
void eb_bau_rueck_ausfuehren(eb_welt *welt);

/* Kosten eines Gleisstücks vom Feld in die Richtung. Das Nachbarfeld muss
   auf der Karte liegen. */
int32_t eb_bau_gleiskosten(const eb_welt *welt, uint16_t feld, uint8_t richtung);

#endif
