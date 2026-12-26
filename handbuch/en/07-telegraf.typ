#import "/handbuch/vorlage.typ": *

= News and the telegraph

== Prices are news

You always know what a town supplies and needs. What it *pays* you know only as well as the latest news from there. Two messengers bring it:

- *Your trains:* When a train leaves, it takes the town's prices along and hands them over at its next stop in another town. It does not matter which goods it carries.
- *The mail coach:* It travels from every town to the nearest of your stations in another town and takes #wert("postkutsche") #if wert("postkutsche") == "1" [day] else [days] per tile. When it arrives, the next one sets off.

So a town's own station does not help you learn its prices: someone has to bring you the news first. It only counts if you have no other station.

== Old prices

The town window shows at the top right how old the prices are. From 30 days on they are grey, also on the demand map and for the best destination in the station window.

#bild("alte-preise", [No train comes here, and the mail coach took a long time.], breite: 82%)

You are always paid the price that applies on arrival, not the one you know.

== The telegraph

From #jahreszahl("telegraf_ab") you can build telegraph lines. Press #taste[D] and drag with the mouse button, as you do for track. A tile costs #wert("leitung_gleis") thalers along your own track and #wert("leitung_feld") across country.

#bild("leitung", [Of two equally long routes, the tool picks the one along your own track.])

A town is wired when a line without a gap comes within #wert("einzugsgebiet") tiles of it and reaches one of your stations in another town. You then always know its prices at once. A new line takes effect within a day.

The fourth map on #taste[K] shows the network. Green towns are wired, the others show how many days old their prices are.

#bild("telegraf", [Both towns on the line are up to date. The mail coach still serves the rest.])

Lines have no upkeep. #taste[X] removes them for free. If there is still track on the same route, only the track goes the first time.

Every company has its own network. You do not hear what your rivals learn over their wires, and they hear nothing from you.

== When is a line worth it?

A telegraph line of 50 tiles costs #zahl(50 * wert-zahl("leitung_gleis")) thalers along your own track and #zahl(50 * wert-zahl("leitung_feld")) across country.

- *Between two towns with a regular train,* the train already brings the prices. Here the wire only helps if several trains share the line and often wait for each other.
- *To a town without a train,* it shows you what the town really pays before you spend a lot of money on track.
- *On long journeys,* you can see whether the price at the destination is falling, and change the schedule.

== Trains closer together

If there is a line all the way between two stopping places, several of your trains may run there in the same direction, at least #wert("telegraf_abstand") tiles apart. Oncoming trains still have to wait until the last one is through. This helps most on long sections.

#tipp[Before building an expensive line to a distant town, check how old its prices are. Do not build for a price that is half a year old.]
