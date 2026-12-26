#import "/handbuch/vorlage.typ": *

#let (w1, w2) = gespielt.wagen.map(w => (name: waren.at(w.at(0)).name, kennung: waren.at(w.at(0)).kennung, anzahl: w.at(1)))
// Diese Sätze stehen unten. Stimmt etwas davon nicht mehr, bitte anpassen.
#assert(w1.kennung == "post" and w2.kennung == "passagiere")
#assert(betriebe-in("start").map(b => b.kennung) == ("muehle",))
#let einsatz = gespielt.gleis + gespielt.bahnhoefe + gespielt.lokpreis + gespielt.wagenpreis

= Your first line

In this chapter you connect #stadt("start") with #stadt("ziel"). This is also where the region's first steam trains ran from 1838, see chapter 11. By the end you will have a train that makes a profit year after year. Take your time: the game starts paused, and you can build while it is.

== Looking around

Click #knopf("TXT_NEUES_SPIEL") in the menu. A window lists the goals of the scenario. There is no hurry, so close it with #knopf("TXT_WEITERSPIELEN"). #stadt("start") is in the middle of the screen.

#bild("start", [The game begins. Date and cash are at the top, tools on the left. The bar at the bottom edge tells you what is under the mouse.])

+ Click #stadt("start"). A window shows what the town supplies, what it needs and what it pays. A green arrow means: the price is higher than usual.
+ Close the window with #taste[Esc].
+ Press #taste[#sym.minus] or turn the mouse wheel to zoom out. #stadt("ziel") appears on the right, a large town with a population of #erlebt("einwohner_ziel").

#bild("stadt", [#stadt("start") supplies mail and passengers. Almost everything else is scarce here, so prices are high. The mill delivers #lower(ware-name("lebensmittel")) only when someone brings it #lower(ware-name("getreide")).], breite: 82%)

#tipp[*Moving the map:* drag with the right mouse button. This also works while you are using a tool.]

== Laying track

+ Press #taste[G]. The mouse pointer now builds track.
+ Press the left mouse button on #stadt("start"), hold it and drag to #stadt("ziel").
+ The price is shown next to the mouse: #erlebt("gleis") thalers. Release the button and the line is built.

The expensive parts are the river, the hills and the tiles inside the towns. Building on the plain is much cheaper, see chapter 4.

#bild("gleis", [Nothing is built until you release the button. Before that you can cancel with #taste[Esc].])

Made a mistake? #taste[Z] undoes the last build and refunds all the money, as long as time is still stopped.

== Two stations

+ Press #taste[B] and click the track in #stadt("start").
+ Click the track in #stadt("ziel") in the same way. Each station costs #wert("bahnhof") thalers.
+ Put the tool away with #taste[Esc].

#bild("bahnhof", [The frame shows the area a station serves. If there is a town inside, its name appears next to the price.], breite: 82%)

== What is worth carrying?

Click the station in #stadt("start") and, if necessary, the tab #knopf("TXT_REITER_BAHNHOF"). For each type of goods the window shows the best destination and the estimated income for a full wagon.

#bild("bahnhof-fenster", [#w1.name and #lower(w2.name) are waiting in #stadt("start") and are needed in #stadt("ziel").], breite: 82%)

Close the window with #taste[Esc].

== Your first train

+ Press #taste[T] and click #knopf("TXT_ZUG_KAUFEN"), then #knopf("TXT_KAUFEN") next to the engine. It costs #erlebt("lokpreis") thalers.
+ Add wagons with #knopf("TXT_ZEICHEN_PLUS"): #w1.anzahl for #lower(w1.name) and #w2.anzahl for #lower(w2.name).
+ Click #knopf("TXT_WAGEN_UMSTELLEN"). Only now do you pay the #erlebt("wagenpreis") thalers for the wagons.

#bild("wagen", [Fully loaded, the train weighs #erlebt("tonnen") tons. The engine can still pull that at full speed. If it were too heavy, the line would be red.], breite: 82%)

== The schedule

+ Click #knopf("TXT_FAHRPLAN_AENDERN") in the train's window.
+ On the map, click the station in #stadt("start") first, then the one in #stadt("ziel").
+ Click #knopf("TXT_FERTIG") and close the window with #taste[Esc].

#bild("fahrplan", [The numbers show the order. After its last stop the train starts again from the beginning, so the return trip is already included.])

== Departure!

Press the #taste[space bar]. The clock starts, the train loads and sets off. It reaches #stadt("ziel") on #datum(gespielt.ankunft_tag, gespielt.ankunft_monat), and the first trip earns #erlebt("ankunft_erloes") thalers. For the way back it loads whatever is waiting there.

#bild("fahrt", [On the way to #stadt("ziel"). Loaded wagons show their cargo: yellow is mail, light ones are passenger coaches. Empty wagons are brown.], breite: 82%)

Soon afterwards a message tells you that the first goal of the scenario has been reached: you have connected #stadt("start") and #stadt("ziel"). Press #taste[E] to see all the goals.

Set the speed with #taste[1], #taste[2] and #taste[3]. At the highest speed a year takes a little over half a minute. The Amiga with 32 colours and the Atari ST only have the first two.

== The first annual report

On 1 January the newspaper brings your annual report. Time is stopped while you read it.

#bild("zeitung", [The first year ends with a result of #erlebt("ergebnis_jahr1") thalers, because construction and purchases are included.], breite: 82%)

No need to worry: you spent #zahl(einsatz) thalers just to get started. The train itself has already made a profit of #erlebt("gewinn_jahr1") thalers. There is no construction in the second year, which leaves the company #erlebt("gewinn_jahr2") thalers. Your figures may differ slightly if you built differently, started later or share the towns with a rival.

#tipp[*Saving:* #taste[S] opens the save slots. The game also saves itself every three months.]

== What next?

- *The next goal.* By #aufgabe-bis(1) your own track should also connect Cologne and Dortmund. Cologne lies south of #stadt("start"), Dortmund north-east of #stadt("ziel"): your first line is already part of the way.
- *Connect more towns.* New towns bring new goods. Click them and compare what they supply with what is missing elsewhere.
- *A second train on the same line?* Press #taste[K] first to see whether enough goods are waiting. Two trains share the same supply. They also need a passing loop so that they do not have to wait for each other, see chapter 4.
- *Supply the industries.* A steelworks only delivers steel when it receives coal and iron ore, see chapter 6.
