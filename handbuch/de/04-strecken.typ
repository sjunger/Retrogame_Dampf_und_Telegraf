#import "/handbuch/vorlage.typ": *

= Strecken und Bahnhöfe

== Was ein Gleis kostet

#liste((1fr, auto), ([Gelände], [Taler je Feld]), rechts: (1,),
  ..for (t, w) in (("EBENE", "ebene"), ("WALD", "wald"), ("HUEGEL", "huegel"), ("BERG", "berg"), ("FLUSS", "fluss"), ("STADT", "stadt")) {
    (spieltext("TXT_" + t), wert("gleis_" + w))
  })

Führt ein Gleisstück von einem Gelände ins andere, zählt der Mittelwert. Ein schräges Stück ist länger und kostet das 1,4-fache. Beim Ziehen wählt das Spiel von zwei Wegen den günstigeren. Willst du einen anderen, ziehe die Strecke in mehreren Stücken.

Jedes Gleisstück kostet außerdem #wert("gleis_unterhalt") Taler Unterhalt im Jahr.

#tipp[Der kürzeste Weg über die Berge ist selten der beste: Er ist teuer, und bergauf werden schwere Züge langsam.]

== Bahnhöfe

Ein Bahnhof kostet #wert("bahnhof") Taler und #wert("bahnhof_unterhalt") Taler im Jahr. Er steht immer auf eigenem Gleis und bedient eine Stadt, die höchstens #wert("einzugsgebiet") Felder entfernt ist.

Ein Gleis ist erst angeschlossen, wenn es bis auf das Feld des Bahnhofs reicht. Endet es beim Ziehen direkt daneben, verlängert das Spiel es von selbst um dieses Feld. Fehlt irgendwo ein Stück, holt der Fahrplan die Lücke in die Bildmitte, sobald du den unerreichbaren Bahnhof anklickst. Gibt es einen Umweg, fährt der Zug diesen. Der Fahrplan weist dann darauf hin, wenn neben einem Halt ein Gleis ohne Anschluss endet.

== Ausweichstellen

Zwischen zwei Halteplätzen, also Bahnhöfen oder Ausweichstellen, fährt ohne Telegraf immer nur ein Zug. Alle anderen warten, bis die Strecke frei ist. Auf einer Ausweichstelle liegt ein zweites Gleis neben der Strecke. Dort kommen zwei Züge aneinander vorbei.

So baust du eine:

+ Ziehe mit #taste[G] ein zweites Gleis: schräg von der Strecke weg, ein Stück daneben her und schräg wieder zurück. Von Weiche zu Weiche müssen beide Gleise mindestens 4 Felder lang sein, das längere höchstens doppelt so lang wie das kürzere.
+ Wähle #taste[A], und klicke auf eine der beiden Weichen. Das Spiel setzt an beide Enden ein Signal. Jedes kostet #wert("ausweichstelle") Taler, dazu kommt das Gleis.

Züge fahren dort immer auf dem rechten Gleis, in ihrer Fahrtrichtung gesehen. Ist es besetzt, warten sie am Signal davor. In die Strecke hinter der Ausweichstelle fährt ein Zug erst, wenn der letzte Wagen des anderen vorbei ist.

Die Ausweichstelle muss so lang sein wie der längste Zug: 4 Felder reichen für 4 Wagen, 5 Felder für 6 und 6 Felder für 8. Passt ein Zug nicht ganz hinein, wartet er länger, weil seine Wagen sonst die Strecke versperren.

#tipp[Baue das zweite Gleis dort, wo sich die Züge treffen, bei zwei Zügen also ungefähr in der Mitte. Auf ebenem Land kostet es am wenigsten.]

Ob sich das lohnt, zeigt die Karte #knopf("TXT_OVERLAY_3"), die du mit #taste[K] erreichst:

- *Grün, #spieltext("TXT_BELEGT_1"):* Die Strecke ist meistens frei.
- *Ocker, #spieltext("TXT_BELEGT_2"):* Züge warten ab und zu.
- *Rot, #spieltext("TXT_BELEGT_3"):* Züge warten oft. Hier hilft eine Ausweichstelle.

== Abreißen

Mit #taste[X] räumt ein Klick ein einzelnes Feld, Ziehen entfernt Gleise. Auch das kostet Geld: #wert("gleis_abriss") Taler je Feld Gleis, #wert("bahnhof_abriss") für einen Bahnhof und #wert("ausweichstelle_abriss") für ein Signal. Bei einer Ausweichstelle müssen zuerst die Signale weg, dann das Gleis. Ein Bahnhof, der in einem Fahrplan steht, lässt sich nicht abreißen.

Ist der Bau erst einen Augenblick her und steht die Zeit, nimm lieber #taste[Z]. Das kostet nichts.
