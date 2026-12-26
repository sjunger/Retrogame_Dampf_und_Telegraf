#import "/handbuch/vorlage.typ": *

= Nachrichten und Telegraf

== Preise sind Nachrichten

Was eine Stadt anbietet und braucht, weißt du immer. Was sie *zahlt*, weißt du nur so genau, wie die letzte Nachricht von dort ist. Zwei Boten bringen sie:

- *Deine Züge:* Jeder Zug nimmt bei der Abfahrt die Preise der Stadt mit und gibt sie am nächsten Halt in einer anderen Stadt ab. Welche Waren er fährt, ist gleich.
- *Die Postkutsche:* Sie fährt aus jeder Stadt zum nächsten deiner Bahnhöfe in einer anderen Stadt und braucht #wert("postkutsche") #if wert("postkutsche") == "1" [Tag] else [Tage] je Feld. Kommt sie an, fährt die nächste los.

Der Bahnhof einer Stadt hilft also nicht, ihre eigenen Preise zu erfahren: Jemand muss die Nachricht erst zu dir bringen. Nur wenn du keinen anderen Bahnhof hast, zählt er auch dafür.

== Alte Preise

Im Fenster der Stadt steht rechts oben, wie alt die Preise sind. Ab 30 Tagen sind sie grau, auch auf der Karte der Nachfrage und beim besten Ziel im Fenster des Bahnhofs.

#bild("alte-preise", [Hierher fährt kein Zug, die Postkutsche war lange unterwegs.], breite: 82%)

Bezahlt wird immer der Preis, der bei der Ankunft gilt, nicht der, den du kennst.

== Telegraf

Ab #jahreszahl("telegraf_ab") kannst du Telegrafenleitungen bauen. Drücke #taste[D] und ziehe mit gedrückter Maustaste, wie beim Gleis. Entlang deiner Gleise kostet ein Feld #wert("leitung_gleis") Taler, querfeldein #wert("leitung_feld").

#bild("leitung", [Von zwei gleich langen Wegen nimmt das Werkzeug den am eigenen Gleis.])

Eine Stadt hängt am Draht, wenn eine Leitung ohne Lücke bis auf #wert("einzugsgebiet") Felder an sie heranreicht und am anderen Ende einen deiner Bahnhöfe in einer anderen Stadt erreicht. Dann kennst du ihre Preise immer sofort. Eine neue Leitung gilt spätestens nach einem Tag.

#taste[K] zeigt als vierte Karte das Netz. Grüne Städte hängen am Draht, bei den anderen steht, wie viele Tage ihre Preise alt sind.

#bild("telegraf", [Beide Städte an der Leitung sind aktuell, für die übrigen fährt noch die Postkutsche.])

Leitungen kosten keinen Unterhalt. Mit #taste[X] reißt du sie kostenlos ab. Liegt auf demselben Weg noch Gleis, verschwindet beim ersten Mal nur das Gleis.

Jede Firma hat ihr eigenes Netz. Was deine Gegner über ihre Drähte erfahren, hörst du nicht, und sie hören nichts von dir.

== Wann lohnt sich eine Leitung?

Eine Leitung von 50 Feldern kostet entlang deiner Gleise #zahl(50 * wert-zahl("leitung_gleis")) Taler, querfeldein #zahl(50 * wert-zahl("leitung_feld")).

- *Zwischen zwei Städten, die ein Zug ständig verbindet,* bringt er die Preise schon mit. Hier hilft der Draht nur, wenn sich mehrere Züge die Strecke teilen und oft aufeinander warten.
- *Zu einer Stadt ohne Zug* zeigt er dir, was sie wirklich zahlt, bevor du viel Geld für Gleise ausgibst.
- *Bei langen Fahrten* siehst du, ob der Preis am Ziel gerade fällt, und kannst den Fahrplan ändern.

== Züge dichter hintereinander

Liegt zwischen zwei Halteplätzen überall eine Leitung, dürfen dort mehrere deiner Züge in derselben Richtung fahren, mit mindestens #wert("telegraf_abstand") Feldern Abstand. Gegenverkehr muss weiterhin warten, bis der letzte durch ist. Das hilft vor allem auf langen Abschnitten.

#tipp[Vor einer teuren Strecke in eine ferne Stadt lohnt ein Blick auf das Alter der Preise. Bau nicht für einen Preis, der ein halbes Jahr alt ist.]
