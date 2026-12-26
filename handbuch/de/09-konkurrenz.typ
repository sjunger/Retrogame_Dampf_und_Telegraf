#import "/handbuch/vorlage.typ": *

= Die Konkurrenz

Bis zu drei frei erfundene Unternehmer treten gegen dich an. Sie beginnen am selben Tag wie du, mit demselben Geld und nach denselben Regeln. Wie viele es sind, stellst du im Startmenü neben #knopf("TXT_NEUES_SPIEL") ein. Jeder Klick auf #knopf("TXT_GEGNER_1") zählt eins weiter, nach drei kommt #knopf("TXT_GEGNER_0").

== Wer gegen dich spielt

- *#spieltext("TXT_FIRMA_HAGEDORN")* (violett) setzt auf Post und Passagiere. Er rechnet vorsichtig und leiht sich selten Geld. Bei einem einzigen Gegner ist er es.
- *#spieltext("TXT_FIRMA_OSTERLOH")* (orange) fährt am liebsten Fracht für die Betriebe. Er wächst langsam, holt dir aber Kohle, Erz und Stahl weg. Er kommt als Zweiter dazu.
- *#spieltext("TXT_FIRMA_BRINKMANN")* (türkis) baut, was die Kasse und die Bank hergeben, auch wenn es sich erst nach vielen Jahren auszahlt. Er kommt als Dritter dazu.

== Wie stark sie sind

Unter der Zahl der Gegner stellst du ihre Stärke ein: #knopf("TXT_STUFE_2"), #knopf("TXT_STUFE_1") oder #knopf("TXT_STUFE_0"). Für die ersten Partien ist #knopf("TXT_STUFE_2") gedacht und deshalb voreingestellt. Mehr Geld oder bessere Preise bekommen sie auf keiner Stufe, sie spielen nur anders:

#liste(
  (auto, auto, auto, auto, 1fr),
  ([Stufe], [Fangen an], [Planen], [Züge je Gegner], [Kaufen Aktien]),
  rechts: (3,),
  ..(("2", "leicht"), ("1", "mittel"), ("0", "schwer")).map(((nr, stufe)) => (
    spieltext("TXT_STUFE_" + nr),
    if wert-zahl("beginn_" + stufe) == 0 [sofort] else [nach #monate("beginn_" + stufe) Monaten],
    if wert-zahl("pause_" + stufe) < 60 [alle #wert("pause_" + stufe) Tage] else [alle #monate("pause_" + stufe) Monate],
    wert("zuege_" + stufe),
    ([nur eigene], [auch von anderen Gegnern], [auch deine]).at(wert-zahl("aktien_" + stufe)),
  )).flatten(),
)

Mehrere Gegner planen reihum, jeder einzelne baut dann entsprechend seltener. Die Stufe gilt für das ganze Spiel und lässt sich später nicht ändern.

== Was ein Gegner tut

Er sucht sich zwei Städte, zwischen denen sich ein Zug lohnt, baut die Strecke und lässt fahren. Danach plant er die nächste. Lohnt sich an seinem Netz nichts mehr, fängt er woanders neu an. Alte Loks ersetzt er, Züge mit Verlust verkauft er. Auch er kennt nur die Preise, die ihm ein Zug oder die Postkutsche gebracht hat.

Eröffnet er einen Bahnhof, meldet das ein Hinweis links oben. Ein Klick darauf zeigt dir die Stelle auf der Karte. Er baut gern dort, wo viel wartet, also auch in deinen Städten.

#tipp[Lohnende Strecken sind schnell vergeben. Wer zuerst fährt, lädt zuerst, und mit der Lieferung sinkt der Preis für den Nächsten.]

#bild("netz", [Rhein und Ruhr nach 25 Jahren mit drei Gegnern: Jede Farbe ist eine Firma, die eigenen Gleise sind schwarz.])

Hat er genug verdient, geht er an die Börse. Hagedorn sichert sich zuerst eigene Aktien, Brinkmann kauft andere Firmen auf, auf #knopf("TXT_STUFE_0") auch deine. Übernimmt ein Gegner einen anderen, meldet das ein Hinweis. Mehr dazu steht in Kapitel 8.

== Fremde Gleise kreuzen

Gleise anderer Firmen haben auf der Karte eine eigene Farbe. Du darfst sie überqueren, aber nicht befahren. Ziehe dein Gleis einfach darüber hinweg, es kostet dasselbe wie sonst. Dabei gilt:

- Nur geradeaus: Dein Gleis beginnt und endet nicht auf dem fremden Feld und biegt dort nicht ab.
- Nur auf freier Strecke: nicht an Weichen, Gleisenden, Bahnhöfen und Ausweichstellen.
- Direkt vor und hinter dem fremden Gleis brauchst du ein eigenes oder freies Feld. Zwei fremde Gleise dicht nebeneinander lassen sich nicht überqueren.

Auf der Kreuzung selbst kann keine der beiden Firmen eine Weiche oder einen Bahnhof bauen. Fährt gerade ein fremder Zug darüber, wartet deiner davor am letzten Halteplatz. Eine Ausweichstelle kurz vor der Kreuzung verkürzt den Weg, den er dafür frei haben muss.

Mit Telegrafenleitungen geht es genauso. Jede Firma hört nur, was auf ihrem eigenen Draht gemeldet wird.

Mit #taste[X] reißt du nur deine eigene Seite ab. Auf einer Kreuzung verschwinden immer beide Hälften deines Gleises zusammen.

== Gemeinsame Städte

Mehrere Firmen dürfen in derselben Stadt Bahnhöfe haben. Sie teilen sich, was dort wartet: Wer zuerst lädt, bekommt es. Und was der eine liefert, drückt auch dem anderen den Preis.

== Wie viele Züge?

Im ganzen Land fahren höchstens 64 Züge. Wie viele davon ein Gegner kaufen darf, hängt von der Stufe ab, der Rest ist für dich: gegen drei Gegner #(64 - 3 * wert-zahl("zuege_leicht")) auf #knopf("TXT_STUFE_2") und #(64 - 3 * wert-zahl("zuege_schwer")) auf #knopf("TXT_STUFE_0"). Verschwindet ein Gegner, wird sein Anteil für dich frei.

Wer eine Firma übernimmt, bekommt ihre Züge dazu, auch wenn es dann mehr sind als erlaubt. Neue kaufen darf er erst wieder, wenn er unter der Grenze liegt.

== Wenn ein Gegner pleitegeht

Auch für Gegner gilt: zweimal hintereinander zu Neujahr im Minus, und die Firma ist am Ende. Ihre Züge verschwinden, Gleise und Bahnhöfe bleiben liegen. Du kannst sie in der #knopf("TXT_BOERSE") (#taste[O]) mit #knopf("TXT_UEBERNEHMEN") übernehmen, immer das ganze Netz auf einmal. Es kostet #wert("uebernahme") Prozent dessen, was der Bau in der Ebene gekostet hätte. Wo sich eure Gleise gekreuzt haben, liegt danach eine Weiche.

#tipp[Auch übernommene Gleise und Bahnhöfe kosten Unterhalt. Reiße mit #taste[X] ab, was du nicht brauchst.]
