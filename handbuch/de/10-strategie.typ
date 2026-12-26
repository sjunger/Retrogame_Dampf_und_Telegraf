#import "/handbuch/vorlage.typ": *

// Die Sätze unten stimmen nur, solange das gilt
#assert(wert-zahl("wert_strecke") == 50 and wert-zahl("zug_verkauf") == 50)
#let mindestens = calc.quo(100 - wert-zahl("wert_strecke"), wert-zahl("wert_ertrag"))
#let zinsen = calc.quo(wert-zahl("anleihe") * wert-zahl("anleihe_zins"), 100)
#let ertrag(ware) = gespielt.ertrag.at(waren.position(w => w.kennung == ware))
#assert(ertrag("post").at(2) < ertrag("post").at(0) and ertrag("passagiere").at(2) < ertrag("passagiere").at(1))
#assert(ertrag("kohle").at(2) >= 2 * ertrag("kohle").at(1))

= Strategie

Am Ende zählt der Firmenwert: im freien Spiel am 1. Januar #jahreszahl("zieljahr"), im Szenario am 1. Januar #jahreszahl("endjahr") und dazu die Punkte aus den Aufgaben. Wie du ihn erreichst, ist deine Sache. Dieses Kapitel zeigt, worauf es dabei ankommt.

== Rechne, bevor du baust

Gleise, Bahnhöfe und Züge zählen im Firmenwert nur zur Hälfte. Wer #zahl(10000) Taler verbaut, ist also zunächst um #zahl(5000) ärmer. Dafür zählt jeder Taler Jahresgewinn #(wert("wert_ertrag"))-fach.

Daraus folgt eine einfache Regel: *Eine neue Strecke sollte im Jahr mindestens #mindestens Prozent dessen verdienen, was sie samt Zug gekostet hat.* Im Gebirge muss es mehr sein, denn dort zählt trotzdem nur, was der Bau in der Ebene gekostet hätte. Ob eine Strecke das schafft, siehst du nach einem Jahr im Fenster der Züge unter #knopf("TXT_REITER_STRECKEN").

== Welche Ware wie weit?

So viele Taler bringt ein voller Wagen zum Grundpreis, links mit einer Lok, die #gespielt.ertrag_tempo.at(0) km/h fährt, rechts mit #gespielt.ertrag_tempo.at(1) km/h:

#let felder = gespielt.ertrag_felder.map(f => [#f Felder])
#liste((1fr, auto, auto, auto, auto, auto, auto), ([Ware], ..felder, ..felder), rechts: (1, 2, 3, 4, 5, 6),
  ..for (i, w) in waren.enumerate() { (w.name, ..gespielt.ertrag.at(i).map(zahl)) })

- *Post und Passagiere* vertragen keine langen Reisen. Mit einer langsamen Lok gehören sie auf kurze und mittlere Strecken. Kommt eine schnellere, rechne neu: Dann lohnen sich weitere Ziele.
- *Fracht* bringt auf dem doppelten Weg etwa das Doppelte, nur #ware-name("getreide") und #ware-name("lebensmittel") leiden unterwegs etwas. Weil in einer Stadt nur eine bestimmte Menge wartet, holst du auf langen Wegen mehr aus ihr heraus. Du brauchst dafür aber mehr Züge, denn jeder ist länger unterwegs.

== Die ersten Jahre

- *Bleib nicht stehen.* Die erste Strecke allein bringt dich nicht weit: Ihre Lok altert, und die Gegner wachsen. Stecke den Gewinn in die nächste.
- *Schließe lieber eine neue Stadt an, als noch einen Zug auf dieselbe Strecke zu setzen.* Zwei Züge teilen sich, was dort wartet, kosten aber doppelt Unterhalt.
- *Fahre nie leer zurück.* Am besten sind zwei Städte, die einander etwas zu bieten haben.
- *Eigene Aktien nicht zu früh, aber auch nicht zu spät.* Sie schützen vor einer Übernahme, bringen aber nichts ein. Baue zuerst ein paar gute Strecken. Danach kaufe sie, solange der Kurs noch niedrig ist: Später kostet der Schutz ein Vermögen.
- *Behalte eine Reserve.* Der Unterhalt läuft weiter, auch wenn ein Zug noch keinen Taler verdient hat. Wer jeden Monat alles ausgibt, geht früher oder später pleite.

== Drei Richtungen

Du kannst sie mischen. Es hilft aber, eine davon zum Schwerpunkt zu machen.

=== Das große Netz

Post und Passagiere gibt es in jeder Stadt. Viele Städte auf kurzen Wegen, versorgt mit allem, was sie brauchen, wachsen und bieten jedes Jahr mehr an. Neue, schnelle Loks nützen hier am meisten. Achte mit #taste[K] auf die Auslastung, und baue rechtzeitig Ausweichstellen oder Telegrafenleitungen.

=== Die Fracht

Suche Betriebe, die einander brauchen. Aus #ware-name("kohle") und #ware-name("eisenerz") wird #ware-name("stahl"), aus #ware-name("stahl") werden #ware-name("maschinen"), und an jeder Fahrt verdienst du. Eine solche Kette ist teurer im Aufbau, denn fehlt einem Betrieb ein Rohstoff ganz, steht er still. Dafür verlieren diese Waren unterwegs kaum an Wert, du kannst sie also weit fahren. Achte auf das Gewicht: Volle Wagen sind schwer.

=== Die Börse

Junge Firmen sind billig. Wer früh Aktien einer Firma kauft, die danach wächst, verdient mit, ohne eine einzige Schiene zu verlegen. Aktien anderer zählen zu deinem Firmenwert, eigene nicht. Eine Firma kann aber auch pleitegehen. Dann sind ihre Aktien wertlos.

Willst du übernehmen, dann eine Firma nach der anderen: erst die Mehrheit, dann auf die Übernahme sparen, dann die nächste. Überall ein paar Aktien bringen dir keine einzige Firma ein.

Eine Übernahme macht dich zuerst ärmer: Du zahlst meist deutlich mehr, als die Firma wert ist. Es dauert Jahre, bis ihre Züge das wieder verdient haben, und bei einer schwachen Firma gelingt es oft gar nicht. Suche dir also eine, die gut verdient. Hat sie selbst #calc.quo(gespielt.aktien, 2) eigene Aktien, kann niemand sie übernehmen.

== Gute und schlechte Jahre

Bauen kostet immer gleich viel, aber geliehenes Geld ist in guten Jahren billiger, und die Städte zahlen mehr. Das ist die Zeit für große Pläne. In der Krise zeigt sich, wer eine Reserve hat. Trenne dich dann von Zügen, die Verlust machen, statt das ganze Netz mit Schulden durchzufüttern.

== Die letzten Jahre vor dem Ziel

- *Das letzte Jahr zählt #(wert("wert_ertrag"))-fach.* Es kommt auf den Gewinn im Jahr vor dem Zieltag an. Loks, die ihre Lebensdauer weit überschritten haben, solltest du vorher ersetzen, damit der Unterhalt sinkt.
- *Baue im letzten Jahr nur noch, was sich sofort lohnt.* Eine Strecke, die erst im Herbst fertig wird, kostet dich meist mehr Firmenwert, als sie bringt.
- *Zahle Anleihen zurück, bevor das letzte Jahr beginnt.* Eine Anleihe zu #wert("anleihe_zins") Prozent kostet #zahl(zinsen) Taler Zinsen im Jahr und drückt den Firmenwert damit um #zahl(zinsen * wert-zahl("wert_ertrag")).
- *Keine Übernahme mehr auf den letzten Metern,* es sei denn, die Firma steht in der Rangliste vor dir. Dann verschwindet sie daraus.

#tipp[Speichere ein paar Jahre vor dem Ziel auf einem eigenen Platz. Dann kannst du verschiedene Schlusspläne ausprobieren.]
