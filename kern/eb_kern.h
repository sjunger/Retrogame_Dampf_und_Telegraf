/* Spielkern: reines C99, nur Ganzzahlen, keine Systemaufrufe. */
#ifndef EB_KERN_H
#define EB_KERN_H

#include <stdint.h>

/* Stand der Spielregeln. Wird erhöht, wenn sich die Regeln absichtlich
   ändern und deshalb neue Referenz-Prüfsummen nötig sind. */
#define EB_REGELSTAND ((uint16_t)20)

/* Spielstände von hier an lassen sich noch laden: Vor Stand 19 waren Signale
   ohne zweites Gleis erlaubt und teurer. Vor Stand 20 wichen Züge nicht immer
   rechts aus, und ihre Länge zählte an der Weiche nicht. */
#define EB_REGELSTAND_LADBAR ((uint16_t)18)

/* Regelstand, mit dem der Kern tatsächlich übersetzt wurde. */
uint16_t eb_kern_regelstand(void);

#endif
