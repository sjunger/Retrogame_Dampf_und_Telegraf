#import "/handbuch/vorlage.typ": *

// Die Sätze unten stimmen nur, solange das gilt
#assert(wert-zahl("wert_strecke") == 50 and wert-zahl("zug_verkauf") == 50)
#let mindestens = calc.quo(100 - wert-zahl("wert_strecke"), wert-zahl("wert_ertrag"))
#let zinsen = calc.quo(wert-zahl("anleihe") * wert-zahl("anleihe_zins"), 100)
#let ertrag(ware) = gespielt.ertrag.at(waren.position(w => w.kennung == ware))
#assert(ertrag("post").at(2) < ertrag("post").at(0) and ertrag("passagiere").at(2) < ertrag("passagiere").at(1))
#assert(ertrag("kohle").at(2) >= 2 * ertrag("kohle").at(1))

= Strategy

In the end it is the value of your company that counts: on 1 January #jahreszahl("zieljahr") in the free game, on 1 January #jahreszahl("endjahr") in the scenario, where the points from the goals are added. How you get there is up to you. This chapter shows what matters along the way.

== Do the sums before you build

Track, stations and trains count for only half their price in the company value. If you spend #zahl(10000) thalers on building, you are #zahl(5000) poorer at first. In return, every thaler of yearly profit counts #wert("wert_ertrag") times.

This gives you a simple rule: *a new line should earn at least #mindestens percent a year of what it cost, train included.* In the mountains it has to be more, because only the price of building on plains is counted there. After a year, the tab #knopf("TXT_REITER_STRECKEN") in the train window shows whether a line is doing well enough.

== Which goods, how far?

This is what a full wagon earns in thalers at the base price, on the left with an engine that runs at #gespielt.ertrag_tempo.at(0) km/h, on the right at #gespielt.ertrag_tempo.at(1) km/h:

#let felder = gespielt.ertrag_felder.map(f => [#f tiles])
#liste((1fr, auto, auto, auto, auto, auto, auto), ([Goods], ..felder, ..felder), rechts: (1, 2, 3, 4, 5, 6),
  ..for (i, w) in waren.enumerate() { (w.name, ..gespielt.ertrag.at(i).map(zahl)) })

- *Mail and passengers* do not take long journeys well. With a slow engine, keep them on short and medium lines. When a faster one goes on sale, do the sums again: towns further away may now be worth it.
- *Freight* earns about twice as much over twice the distance, only #lower(ware-name("getreide")) and #lower(ware-name("lebensmittel")) suffer a little on the way. A town has only so much waiting, so long lines get more out of it. You need more trains, though, because each one is away for longer.

== The first years

- *Keep growing.* The first line alone will not get you far: its engine grows old while your rivals expand. Put the profit into the next line.
- *Connect a new town rather than adding another train to the same line.* Two trains share what is waiting there, but cost twice the upkeep.
- *Never come back empty.* The best pairs are towns that each have something the other needs.
- *Buy your own shares neither too early nor too late.* They protect you from a takeover but earn nothing. Build a few good lines first. Then buy while the price is still low: later on, protection costs a fortune.
- *Keep some money in reserve.* Upkeep has to be paid even if a new train has not earned a single thaler yet. If you spend everything you have every month, you will go bankrupt sooner or later.

== Three directions

You can mix them, but it helps to make one of them your focus.

=== The big network

Every town has mail and passengers. Many towns on short lines, supplied with everything they need, will grow and offer more every year. This is where new, fast engines help most. Press #taste[K] to keep an eye on traffic, and build passing loops or telegraph lines in good time.

=== Freight

Look for industries that need each other. #ware-name("kohle") and #lower(ware-name("eisenerz")) become #lower(ware-name("stahl")), #lower(ware-name("stahl")) becomes #lower(ware-name("maschinen")), and you earn money on every trip. A chain like this costs more to set up, because an industry stands still if one of its inputs is missing completely. On the other hand, these goods lose hardly any value on the way, so you can carry them far. Mind the weight: full wagons are heavy.

=== The stock market

Young companies are cheap. If you buy shares early and the company grows, you profit without laying a single rail. Shares in other companies count towards your own value, shares in your own company do not. But a company can also go bankrupt. Its shares are then worth nothing.

If you want to take companies over, do it one at a time: first the majority, then save for the takeover, then the next one. A few shares everywhere will not win you a single company.

A takeover makes you poorer at first: you usually pay a good deal more than the company is worth. It takes years for its trains to earn that back, and with a weak company they often never do. So pick one that earns well. If a company holds #calc.quo(gespielt.aktien, 2) of its own shares, nobody can take it over.

== Good years and bad years

Building always costs the same, but in good years borrowed money is cheaper and towns pay more. That is the time for big plans. A crisis shows who has a reserve. Sell the trains that lose money instead of keeping the whole network going on debt.

== The last years before the goal

- *The last year counts #wert("wert_ertrag") times.* What matters is the profit in the year before the final day. Before that, replace engines that are well past their service life, so that upkeep goes down.
- *In the last year, build only what pays off at once.* A line that is not finished until autumn usually costs you more company value than it adds.
- *Repay bonds before the last year begins.* A bond at #wert("anleihe_zins") percent costs #zahl(zinsen) thalers in interest a year, which lowers your company value by #zahl(zinsen * wert-zahl("wert_ertrag")).
- *No takeovers on the final stretch,* unless the company is ahead of you in the ranking. Then it disappears from it.

#tipp[Save your game in a slot of its own a few years before the goal. You can then try out different ways to finish.]
