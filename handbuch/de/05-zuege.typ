#import "/handbuch/vorlage.typ": *

= Züge und Fahrpläne

== Lok und Wagen

Eine Lok zieht ihre Zugkraft in Tonnen mit vollem Tempo. Ist der Zug schwerer, wird er langsamer: Wiegt er doppelt so viel, fährt er nur noch halb so schnell. Bergauf zählt die Last je Höhenstufe um #wert("steigung") Prozent mehr.

Die Loks unterscheiden sich deutlich. Es lohnt sich, für jede Strecke neu zu wählen:

- *Schnellzugloks* sind teuer, aber mit Post und Passagieren holen sie das schnell wieder herein.
- *Güterzugloks* fahren langsam, werden auch bergauf kaum langsamer und kosten wenig. Für Kohle und Erz sind sie oft die bessere Wahl, denn diese Waren verlieren unterwegs nichts.
- *Die Crampton* ist sehr schnell und sehr schwach. Mit zwei oder drei Postwagen ist sie auf weiten Strecken unschlagbar, vor einem schweren Zug schleicht sie.

Ein Zug hat höchstens #erlebt("max_wagen") Wagen. Jeder Wagen ist für eine bestimmte Ware gebaut und wiegt leer #wert("leergewicht") Prozent eines vollen. Was die Wagen kosten, steht in Kapitel 6, die Lokomotiven stehen im Anhang.

Umstellen und verkaufen kannst du einen Zug nur im Bahnhof. Ist er unterwegs, merkt sich das Spiel den Auftrag bis zum nächsten Halt. Achtung: Beim Umstellen geht die Ladung verloren.

== Der Fahrplan

Ein Fahrplan hat zwei bis #erlebt("max_halte") Halte, die der Zug reihum anfährt. An jedem Halt bleibt er #wert("aufenthalt") Tage, liefert ab, was die Stadt braucht, und lädt, was zu seinen Wagen passt. Er wartet nicht, bis alle Wagen voll sind.

Mehrere Züge dürfen denselben Fahrplan haben. Der Reiter #knopf("TXT_REITER_STRECKEN") rechnet ihren Gewinn zusammen.

#bild("zuege", [Die Liste aller Züge, Taste #taste[T].], breite: 82%)

Das Kästchen vor dem Zug zeigt, wie es ihm geht:

- *Grün:* Er fährt oder hält planmäßig.
- *Grau:* Er wartet, weil die Strecke belegt ist.
- *Rot:* Er hat keinen Fahrplan, oder es führt kein Gleis zum nächsten Halt.

== Unterhalt und Alter

Jeder Wagen kostet #wert("wagen_unterhalt") Taler im Jahr, dazu kommt der Unterhalt der Lok. Er steigt, bis sie das Ende ihrer Lebensdauer erreicht, um insgesamt #wert("alterung") Prozent. Danach kommen jedes Jahr weitere #wert("alterung_danach") Prozent dazu. Dann ist es Zeit für eine neue.

Beim Verkauf bekommst du #wert("zug_verkauf") Prozent des Wertes zurück. Wagen behalten ihren Wert, eine Lok verliert ihn bis zum Ende ihrer Lebensdauer ganz.
