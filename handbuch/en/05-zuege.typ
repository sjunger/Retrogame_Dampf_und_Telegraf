#import "/handbuch/vorlage.typ": *

= Trains and schedules

== Engine and wagons

An engine pulls its rated load in tons at full speed. If the train is heavier, it slows down: at twice that weight it runs at only half the speed. Uphill, the load counts #wert("steigung") percent more for each level of height.

Engines differ a lot. It pays to choose anew for every line:

- *Express engines* are expensive, but with mail and passengers they soon earn that back.
- *Goods engines* are slow, hardly slow down uphill and cost little. They are often the better choice for coal and iron ore, which lose no value on the way.
- *The Crampton* is very fast and very weak. With two or three mail wagons it is unbeatable on long lines, but in front of a heavy train it crawls.

A train has at most #erlebt("max_wagen") wagons. Each wagon is built for one type of goods and weighs #wert("leergewicht") percent of its full weight when empty. Wagon prices are in chapter 6, engines are in the appendix.

You can only change or sell a train in a station. If it is on its way, the game remembers the order until the next stop. Be careful: the cargo is lost when you change the wagons.

== The schedule

A schedule has two to #erlebt("max_halte") stops, which the train visits in turn. At each stop it stays for #wert("aufenthalt") days, delivers what the town needs and loads what fits its wagons. It does not wait until all wagons are full.

Several trains may have the same schedule. The tab #knopf("TXT_REITER_STRECKEN") adds up their profits.

#bild("zuege", [The list of all trains, key #taste[T].], breite: 82%)

The small box in front of the train shows how it is doing:

- *Green:* it is running or at a scheduled stop.
- *Grey:* it is waiting because the line is occupied.
- *Red:* it has no schedule, or there is no track to its next stop.

== Upkeep and age

Each wagon costs #wert("wagen_unterhalt") thalers a year, plus the upkeep of the engine. Engine upkeep rises by #wert("alterung") percent in total until the end of the engine's service life. After that, another #wert("alterung_danach") percent is added every year. Then it is time for a new one.

When you sell a train you get back #wert("zug_verkauf") percent of its value. Wagons keep their value, an engine loses all of it by the end of its service life.
