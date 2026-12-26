#import "/handbuch/vorlage.typ": *

= Waren und Preise

== Wie ein Preis entsteht

Jede Ware hat einen Grundpreis. Den zahlt eine Stadt, wenn ihr Vorrat genau für einen Monat reicht. Ist das Lager leer, zahlt sie das Doppelte. Ist es übervoll, fällt der Preis bis auf ein Viertel. Was die Stadt selbst herstellt, zählt wie Vorrat. Wer eine Stadt überschwemmt, verdirbt sich also selbst das Geschäft. In guten Jahren sind alle Preise höher, in schlechten niedriger, siehe Kapitel 8.

Was am Ende in der Kasse landet, hängt außerdem ab von:

- *der Entfernung:* Den vollen Preis gibt es bei #wert("entfernung") Feldern zwischen den Städten, auf kürzeren Wegen entsprechend weniger, auf längeren mehr, höchstens #wert("entfernung_max") Prozent.
- *der Fahrzeit:* Manche Waren verlieren unterwegs an Wert. Bei Post und Passagieren lohnt sich eine schnelle Lok am meisten.

== Alle Waren

#liste((1fr, auto, auto, auto, auto), ([Ware], [Grundpreis], [Verlust in 10 Tagen], [Wagen kostet], [Wagen wiegt]), rechts: (1, 2, 3, 4),
  ..for w in waren { (w.name, zahl(w.preis), [#w.verlust %], zahl(w.wagenpreis), [#w.gewicht t]) })

Preise in Talern. Das Gewicht gilt für einen vollen Wagen.

== Städte

#let nennen(feld) = waren.filter(w => w.at(feld) > 0).map(w => w.name).join(", ", last: " und ")
Einwohner erzeugen #nennen("erzeugt"). Sie verbrauchen #nennen("verbraucht"). Was niemand abholt, sammelt sich #wert("lager_monate") Monate lang an, dann ruht die Arbeit.

Sind mehr als #wert("wachstum_ab") Prozent des Bedarfs gedeckt, wächst die Stadt. Je mehr Einwohner sie hat, desto mehr bietet sie an und desto mehr braucht sie. Eine Stadt, zu der ein Jahr lang kein Zug mehr kommt, schrumpft langsam. Einen Teil des Bedarfs decken auch ohne dich Fuhrwerke und Postkutschen.

== Betriebe

#liste((auto, 1fr, auto), ([Betrieb], [braucht im Monat], [liefert im Monat]),
  ..for b in betriebe {
    (b.name, if b.braucht.len() == 0 { sym.dash.en } else { b.braucht.map(p => [#p.menge #p.name]).join(", ") }, [#b.liefert.menge #b.liefert.name])
  })

Mengen in Wagenladungen. Bekommt ein Betrieb nur die Hälfte, liefert er auch nur die Hälfte. Fehlt eine von zwei Waren ganz, steht er still.

== Angebot und Nachfrage auf der Karte

#taste[K] blendet Karten für Angebot und Nachfrage ein, #taste[W] wechselt die Ware. Je größer der Kreis, desto größer die Menge.

#bild("nachfrage", [Nachfrage nach #ware-name("post"): Die Zahl ist der Preis je Wagenladung, Grün heißt hoch, Rot niedrig. Graue Zahlen sind alt, siehe Kapitel 7.])
