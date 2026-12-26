#import "/handbuch/vorlage.typ": *

= Bank und Börse

== Gute und schlechte Jahre

Die Konjunktur hat fünf Stufen: Krise, Flaute, normal, Aufschwung und Hochkonjunktur. Zu Neujahr kann sie sich um eine Stufe ändern. Meist geht es einige Jahre bergauf und dann wieder bergab, wann genau, weiß niemand.

- *Preise:* Je Stufe zahlen alle Städte #wert("konjunktur_stufe") Prozent mehr oder weniger als sonst.
- *Zinsen:* In guten Jahren ist geliehenes Geld billig, in schlechten teuer.

Die Lage steht in der Zeitung vom 1. Januar und im Fenster #knopf("TXT_BANK"), das du mit #taste[F] oder dem Taler am linken Rand öffnest.

#bild("bank", [Links steht, was die Firma wert ist, rechts, was sie sich geliehen hat.], breite: 82%)

== Anleihen

Eine Anleihe bringt sofort #wert("anleihe") Taler. Bei normaler Konjunktur kostet sie #wert("anleihe_zins") Prozent Zinsen im Jahr. *Der Zins vom Tag der Ausgabe bleibt*, auch wenn sich die Lage ändert. Zurückzahlen kannst du jederzeit, eine Frist gibt es nicht.

Die Bank leiht höchstens #wert("anleihe_rahmen") Prozent des Firmenwerts und nie mehr als #gespielt.anleihen_max Anleihen. Leihen kannst du auch, wenn die Kasse im Minus ist.

#tipp[Leihe in guten Jahren. Hast du noch teure Anleihen aus einer Krise, tilge sie und nimm neue zum niedrigeren Zins auf.]

== Was die Firma wert ist

Zum Firmenwert zählen:

- das Geld in der Kasse
- #wert("wert_strecke") Prozent der Baukosten von Gleisen und Bahnhöfen, jedes Gleis wie in der Ebene gerechnet
- der Verkaufswert der Züge
- Aktien anderer Firmen, zum Kurs gerechnet
- #wert("wert_ertrag") Jahresgewinne: was der Betrieb im Vorjahr nach Zinsen übrig hatte, ohne Bau und Kauf. Ein Verlust zählt als null.

Die Anleihen werden abgezogen. Eine Strecke, die kaum etwas verdient, macht die Firma also ärmer, eine gute Strecke macht sie reicher.

== Aktien

Neben der Bank liegt die #knopf("TXT_BOERSE"), direkt erreichst du sie mit #taste[O]. Jede Firma hat #gespielt.aktien Aktien. Zu Beginn sind alle frei: Du kannst sie kaufen, und auf der Stufe #knopf("TXT_STUFE_0") können deine Gegner es auch.

#bild("boerse", [Oben alle Firmen, unten die angeklickte: wem sie gehört und was zehn weitere Aktien kosten.], breite: 82%)

- *Kurs:* Er folgt jeden Monat dem Firmenwert, geteilt durch die Zahl der Aktien. Geht es einer Firma gut, steigt er.
- *Preis:* Je mehr Aktien schon vergeben sind, desto teurer wird die nächste. Dazu kommen bei jedem Geschäft #wert("spesen") Prozent Spesen.
- *Grenze:* Von jeder Firma darfst du im Jahr höchstens #wert("aktien_jahr") Aktien kaufen. Verkaufen kannst du immer.
- *Dividende:* Zu Neujahr verteilt jede Firma #wert("dividende") Prozent ihres Betriebsgewinns auf ihre Aktien, wenn genug Geld in der Kasse ist. Auch du zahlst sie, nur nicht auf eigene Aktien.

== Übernahme

// Die Hälfte steht im Satz als Zahl
#assert(gespielt.aktien == 100)
Ab 51 Aktien gehört dir die Mehrheit, und der Knopf #knopf("TXT_UEBERNEHMEN") erscheint. Für jede Aktie, die weder dir noch der Firma selbst gehört, zahlst du den aktuellen Preis, auch für die freien. Dafür bekommst du alles: Kasse, Strecken, Bahnhöfe und fahrende Züge, aber auch die Anleihen und Schulden. Kreuzungen eurer Gleise werden Weichen. Hat eine Firma #calc.quo(gespielt.aktien, 2) eigene Aktien, ist sie nicht zu übernehmen.

Übernimmt ein anderer eine Firma, von der du Aktien hast, bekommst du sie ausgezahlt.

*Auf der Stufe #knopf("TXT_STUFE_0") dürfen deine Gegner das auch.* Kauft einer deine Aktien, warnt dich ein Hinweis bei jeder zehnten. Übernimmt er dich, ist das Spiel zu Ende, ältere Spielstände gehen weiter. Dagegen hilft nur eines: selbst eigene Aktien kaufen. Mit 50 davon bist du sicher, mehr sind nicht erlaubt.

#tipp[Reagiere gleich auf die erste Warnung. Weil auch der Gegner nur #wert("aktien_jahr") Aktien im Jahr kaufen darf, kannst du ihn dann noch einholen.]

== Schulden

Der laufende Unterhalt wird auch dann abgebucht, wenn die Kasse leer ist. // Stimmt der Vergleich mit den Anleihen noch?
#assert(wert-zahl("schuldzins") > wert-zahl("anleihe_zins") + 2 * wert-zahl("anleihe_zinsstufe"))
Rutscht sie ins Minus, zahlst du #wert("schuldzins") Prozent Zinsen im Jahr, mehr als für jede Anleihe. Bauen und kaufen kannst du nur mit Geld, das da ist.

== Pleite

// Die Zahl steht im Satz als Wort
#assert(gespielt.pleite_jahre == 2)
Ist die Kasse beim Jahresabschluss im Minus, warnt dich die Zeitung. Ist sie es ein Jahr später immer noch, ist die Firma zahlungsunfähig und das Spiel zu Ende. Es zählt nur der Stand am 1. Januar. Ältere Spielstände kannst du weiterspielen.

#tipp[In Geldnot helfen Verkäufe schneller als neue Strecken: Trenne dich zuerst von Zügen, die im Vorjahr Verlust gemacht haben.]

== Das Szenario

*Rhein und Ruhr #jahreszahl("startjahr") bis #jahreszahl("endjahr"):* Das Szenario hat drei Etappen. Jede stellt dir Aufgaben, und jede Aufgabe bringt Punkte. Was du bis zum Ende der Etappe nicht schaffst, ist verpasst. Das kostet nur die Punkte, das Spiel geht weiter.

#bild("aufgaben", [Die Aufgaben zu Beginn. Ein grünes Kästchen heißt erledigt, ein rotes verpasst.], breite: 82%)

Das Fenster #knopf("TXT_AUFGABEN") öffnest du mit #taste[E]. Am Ende jeder Etappe erscheint es von selbst.

- Aufgaben späterer Etappen darfst du früher erledigen.
- Erledigt bleibt erledigt, auch wenn du die Strecke danach abreißt.
- Für eine Strecke müssen beide Städte einen eigenen Bahnhof haben und eigene Gleise sie verbinden. Ein Umweg ist erlaubt.
- Der Firmenwert zählt zu Neujahr, alles andere wird jeden Monat geprüft.

Im Szenario geschieht außerdem, was die Region wirklich erlebt hat: Krisen und gute Jahre, neue Zechen und Hütten. Davon berichtet die Zeitung.

Lieber ohne Aufgaben? Klicke im Startmenü auf #knopf("TXT_SZENARIO"), dann steht dort #knopf("TXT_FREIES_SPIEL"). Gespielt wird auf derselben Karte.

== Rangliste und Ziel

*Im freien Spiel ist das Ziel: Am 1. Januar #jahreszahl("zieljahr") gehört dir die wertvollste Eisenbahn.* Im Szenario ist das die letzte Aufgabe, dort zählt der 1. Januar #jahreszahl("endjahr"). Wie du stehst, zeigt die #knopf("TXT_RANG"), der dritte Reiter neben Bank und Börse. Direkt öffnest du sie mit #taste[R].

#bild("rangliste", [Alle Firmen nach ihrem Wert, darunter der Verlauf. Jede Linie hat die Farbe der Firma auf der Karte.], breite: 82%)

Verglichen wird immer der Stand vom letzten 1. Januar. Auch die Zeitung nennt dann deinen Platz. Firmen, die pleite sind oder übernommen wurden, stehen ohne Platz am Ende.

Am Zieltag kommt nach der Zeitung die #knopf("TXT_ZIEL_TITEL") mit dem Sieger. Danach kannst du mit derselben Firma weiterspielen, solange du willst. Das Ergebnis bleibt unten in der Rangliste stehen.

#tipp[Gleich #wert("wert_ertrag") Jahresgewinne zählen zum Firmenwert, aber nur nach dem Ergebnis des letzten Jahres. Sorge also dafür, dass deine Züge gerade im Jahr vor dem Ziel gut verdienen.]
