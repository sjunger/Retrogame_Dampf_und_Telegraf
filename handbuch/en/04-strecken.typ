#import "/handbuch/vorlage.typ": *

= Lines and stations

== What track costs

#liste((1fr, auto), ([Terrain], [Thalers per tile]), rechts: (1,),
  ..for (t, w) in (("EBENE", "ebene"), ("WALD", "wald"), ("HUEGEL", "huegel"), ("BERG", "berg"), ("FLUSS", "fluss"), ("STADT", "stadt")) {
    (spieltext("TXT_" + t), wert("gleis_" + w))
  })

If a piece of track leads from one type of terrain to another, the average counts. A diagonal piece is longer and costs 1.4 times as much. When you drag, the game picks the cheaper of two routes. If you want a different one, drag the line in several parts.

Each piece of track also costs #wert("gleis_unterhalt") thalers a year in upkeep.

#tipp[The shortest way across the mountains is rarely the best: it is expensive, and heavy trains slow down uphill.]

== Stations

A station costs #wert("bahnhof") thalers, plus #wert("bahnhof_unterhalt") thalers a year. It always stands on your own track and serves one town at most #wert("einzugsgebiet") tiles away.

Track is only connected once it reaches the station's own tile. If you stop dragging right next to it, the game adds that tile by itself. If a piece is missing somewhere, the schedule moves the gap to the middle of the screen when you click the station that cannot be reached. If there is a way round, the train takes it. The schedule then points out when track ends next to a stop without joining it.

== Passing loops

Without a telegraph, only one train at a time can run between two stopping places, that is, stations or passing loops. All others wait until the line is clear. At a passing loop, a second track lies beside the line, and two trains can get past each other there.

To build one:

+ Use #taste[G] to drag a second track: diagonally away from the line, along beside it, and diagonally back again. From junction to junction, both tracks must be at least 4 tiles long, and the longer one at most twice as long as the shorter one.
+ Choose #taste[A] and click one of the two junctions. The game places a signal at both ends. Each costs #wert("ausweichstelle") thalers, on top of the track.

Trains always take the right-hand track there, as seen in their direction of travel. If it is occupied, they wait at the signal before it. A train only enters the line beyond the loop once the last wagon of the other train has passed.

The passing loop must be as long as the longest train: 4 tiles are enough for 4 wagons, 5 tiles for 6 and 6 tiles for 8. A train that does not fit completely waits longer, because its wagons would otherwise block the line.

#tipp[Build the second track where the trains meet, which with two trains is roughly halfway. Level ground is the cheapest place for it.]

The map #knopf("TXT_OVERLAY_3"), which you reach with #taste[K], shows whether this is worthwhile:

- *Green, #spieltext("TXT_BELEGT_1"):* the line is mostly clear.
- *Ochre, #spieltext("TXT_BELEGT_2"):* trains wait now and then.
- *Red, #spieltext("TXT_BELEGT_3"):* trains often wait. A passing loop helps here.

== Demolishing

With #taste[X], a click clears a single tile and dragging removes track. This costs money too: #wert("gleis_abriss") thalers per tile of track, #wert("bahnhof_abriss") for a station and #wert("ausweichstelle_abriss") for a signal. At a passing loop, remove the signals first and then the track. A station that is part of a schedule cannot be demolished.

If you have only just built something and time is stopped, use #taste[Z] instead. It is free.
