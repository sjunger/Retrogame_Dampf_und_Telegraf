#import "/handbuch/vorlage.typ": *

#let (w1, w2) = gespielt.wagen.map(w => (name: waren.at(w.at(0)).name, kennung: waren.at(w.at(0)).kennung, anzahl: w.at(1)))
// Diese Sätze stehen unten. Stimmt etwas davon nicht mehr, bitte anpassen.
#assert(w1.kennung == "post" and w2.kennung == "passagiere")
#assert(betriebe-in("start").map(b => b.kennung) == ("muehle",))
#let einsatz = gespielt.gleis + gespielt.bahnhoefe + gespielt.lokpreis + gespielt.wagenpreis

= Die erste Strecke

In diesem Kapitel verbindest du #stadt("start") mit #stadt("ziel"). Hier fuhren ab 1838 auch die ersten Dampfzüge der Region, mehr dazu in Kapitel 11. Am Ende fährt ein Zug, der Jahr für Jahr Gewinn bringt. Du kannst dir Zeit lassen: Das Spiel beginnt in Pause, und bauen darfst du auch dann.

== Umsehen

Klicke im Menü auf #knopf("TXT_NEUES_SPIEL"). Ein Fenster zeigt die Aufgaben des Szenarios. Sie haben Zeit, schließe es mit #knopf("TXT_WEITERSPIELEN"). In der Mitte des Bildes liegt #stadt("start").

#bild("start", [Das Spiel beginnt. Oben stehen Datum und Kasse, links die Werkzeuge. Die Leiste am unteren Rand nennt, was unter der Maus liegt.])

+ Klicke auf #stadt("start"). Ein Fenster zeigt, was die Stadt anbietet, was sie braucht und was sie dafür zahlt. Der grüne Pfeil heißt: Hier wird mehr bezahlt als üblich.
+ Schließe das Fenster mit #taste[Esc].
+ Drücke #taste[#sym.minus] oder drehe das Mausrad, um die Karte zu verkleinern. Rechts erscheint #stadt("ziel"), eine große Stadt mit #erlebt("einwohner_ziel") Einwohnern.

#bild("stadt", [#stadt("start") bietet Post und Passagiere an. Fast alles andere fehlt hier, deshalb sind die Preise hoch. Die Mühle liefert erst #ware-name("lebensmittel"), wenn ihr jemand #ware-name("getreide") bringt.], breite: 82%)

#tipp[*Karte verschieben:* mit gedrückter rechter Maustaste ziehen. Das geht auch, während du ein Werkzeug benutzt.]

== Gleis verlegen

+ Drücke #taste[G]. Der Mauszeiger baut jetzt Gleise.
+ Drücke die linke Maustaste auf #stadt("start"), halte sie fest und ziehe bis #stadt("ziel").
+ Neben der Maus steht der Preis: #erlebt("gleis") Taler. Lass die Taste los, und die Strecke liegt.

Teuer sind vor allem der Fluss, die Hügel und die Felder in den Städten. In der Ebene ist Bauen viel billiger, siehe Kapitel 4.

#bild("gleis", [Erst beim Loslassen wird gebaut. Vorher kannst du mit #taste[Esc] abbrechen.])

Vertan? #taste[Z] nimmt den letzten Bauauftrag zurück und gibt dir das ganze Geld wieder, solange die Zeit noch steht.

== Zwei Bahnhöfe

+ Drücke #taste[B] und klicke auf das Gleis in #stadt("start").
+ Klicke genauso auf das Gleis in #stadt("ziel"). Jeder Bahnhof kostet #wert("bahnhof") Taler.
+ Lege das Werkzeug mit #taste[Esc] weg.

#bild("bahnhof", [Der Rahmen zeigt das Einzugsgebiet. Liegt eine Stadt darin, steht ihr Name neben dem Preis.], breite: 82%)

== Was lohnt sich?

Klicke auf den Bahnhof von #stadt("start") und, falls nötig, auf den Reiter #knopf("TXT_REITER_BAHNHOF"). Das Fenster nennt zu jeder Ware das beste Ziel und den geschätzten Erlös für einen vollen Wagen.

#bild("bahnhof-fenster", [#w1.name und #w2.name warten in #stadt("start") und werden in #stadt("ziel") gebraucht.], breite: 82%)

Schließe das Fenster mit #taste[Esc].

== Der erste Zug

+ Drücke #taste[T] und klicke auf #knopf("TXT_ZUG_KAUFEN"), dann neben der Lok auf #knopf("TXT_KAUFEN"). Sie kostet #erlebt("lokpreis") Taler.
+ Hänge mit #knopf("TXT_ZEICHEN_PLUS") Wagen an: #w1.anzahl für #w1.name und #w2.anzahl für #w2.name.
+ Klicke auf #knopf("TXT_WAGEN_UMSTELLEN"). Erst jetzt werden die #erlebt("wagenpreis") Taler für die Wagen fällig.

#bild("wagen", [Voll beladen wiegt der Zug #erlebt("tonnen") Tonnen. Das zieht die Lok noch mit vollem Tempo. Wäre er zu schwer, stünde die Zeile in Rot da.], breite: 82%)

== Der Fahrplan

+ Klicke im Fenster des Zuges auf #knopf("TXT_FAHRPLAN_AENDERN").
+ Klicke auf der Karte erst auf den Bahnhof von #stadt("start"), dann auf den von #stadt("ziel").
+ Klicke auf #knopf("TXT_FERTIG") und schließe das Fenster mit #taste[Esc].

#bild("fahrplan", [Die Nummern zeigen die Reihenfolge. Nach dem letzten Halt fängt der Zug von vorn an, die Rückfahrt gehört also schon dazu.])

== Abfahrt!

Drücke die #taste[Leertaste]. Die Uhr läuft, der Zug lädt und fährt los. Am #datum(gespielt.ankunft_tag, gespielt.ankunft_monat) kommt er in #stadt("ziel") an, die erste Fahrt bringt #erlebt("ankunft_erloes") Taler. Für den Rückweg lädt er wieder, was dort wartet.

#bild("fahrt", [Unterwegs nach #stadt("ziel"). Beladene Wagen zeigen ihre Fracht: gelb ist Post, hell sind Personenwagen. Leere Wagen sind braun.], breite: 82%)

Wenig später meldet ein Hinweis, dass die erste Aufgabe des Szenarios erledigt ist: Du hast #stadt("start") und #stadt("ziel") verbunden. Alle Aufgaben zeigt #taste[E].

Mit #taste[1], #taste[2] und #taste[3] stellst du das Tempo ein. Auf der höchsten Stufe dauert ein Jahr gut eine halbe Minute. Der Amiga mit 32 Farben und der Atari ST haben nur die ersten beiden.

== Die erste Bilanz

Am 1. Januar erscheint die Zeitung mit deinem Jahresabschluss, solange steht die Zeit.

#bild("zeitung", [Unter dem Strich steht im ersten Jahr #erlebt("ergebnis_jahr1") Taler, weil Bau und Kauf mitzählen.], breite: 82%)

Kein Grund zur Sorge: #zahl(einsatz) Taler hast du ausgegeben, um überhaupt anzufangen. Der Zug selbst hat schon #erlebt("gewinn_jahr1") Taler Gewinn gemacht. Im zweiten Jahr fällt der Bau weg, dann bleiben der Firma #erlebt("gewinn_jahr2") Taler. Deine Zahlen können etwas abweichen, wenn du anders gebaut oder später begonnen hast oder ein Konkurrent in denselben Städten lädt.

#tipp[*Speichern:* #taste[S] öffnet die Speicherplätze. Außerdem sichert sich das Spiel alle drei Monate selbst.]

== Wie geht es weiter?

- *Die nächste Aufgabe.* Bis zum #aufgabe-bis(1) sollen eigene Gleise auch Köln und Dortmund verbinden. Köln liegt südlich von #stadt("start"), Dortmund nordöstlich von #stadt("ziel"): Deine erste Strecke ist schon ein Stück des Weges.
- *Weitere Städte anschließen.* Neue Städte bringen neue Waren. Klicke sie an und vergleiche, was sie anbieten und was anderswo fehlt.
- *Zweiter Zug auf derselben Strecke?* Schau vorher mit #taste[K] nach, ob noch genug wartet. Zwei Züge teilen sich dasselbe Angebot. Außerdem brauchen sie eine Ausweichstelle, damit sie nicht aufeinander warten, siehe Kapitel 4.
- *Betriebe versorgen.* Eine Hütte liefert erst Stahl, wenn sie Kohle und Eisenerz bekommt, siehe Kapitel 6.
