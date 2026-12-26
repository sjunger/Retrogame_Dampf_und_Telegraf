#import "/handbuch/vorlage.typ": *

= Goods and prices

== How a price is made

All goods have a base price. A town pays it when its stock lasts exactly one month. If the store is empty, it pays twice as much. If the store is overflowing, the price drops to as little as a quarter. Whatever the town makes itself counts as stock. So if you flood a town with goods, you spoil your own business. All prices are higher in good years and lower in bad ones, see chapter 8.

What you finally earn also depends on:

- *the distance:* you get the full price for #wert("entfernung") tiles between the towns, proportionally less for shorter trips and more for longer ones, up to #wert("entfernung_max") percent.
- *the travel time:* some goods lose value on the way. A fast engine pays off most for mail and passengers.

== All goods

#liste((1fr, auto, auto, auto, auto), ([Goods], [Base price], [Loss in 10 days], [Wagon costs], [Wagon weighs]), rechts: (1, 2, 3, 4),
  ..for w in waren { (w.name, zahl(w.preis), [#w.verlust%], zahl(w.wagenpreis), [#w.gewicht t]) })

Prices in thalers. The weight is for a full wagon.

== Towns

#let nennen(feld) = lower(waren.filter(w => w.at(feld) > 0).map(w => w.name).join(", ", last: " and "))
The population produces #nennen("erzeugt"). It consumes #nennen("verbraucht"). Whatever is not collected piles up for #wert("lager_monate") months, then work stops.

If more than #wert("wachstum_ab") percent of its demand is met, a town grows. The larger its population, the more it supplies and the more it needs. A town that has had no train for a year shrinks slowly. Carts and mail coaches cover part of the demand even without you.

== Industries

#liste((auto, 1fr, auto), ([Industry], [needs per month], [delivers per month]),
  ..for b in betriebe {
    (b.name, if b.braucht.len() == 0 { sym.dash.en } else { b.braucht.map(p => [#p.menge #p.name]).join(", ") }, [#b.liefert.menge #b.liefert.name])
  })

Amounts in wagonloads. An industry that receives only half of what it needs delivers only half as much. If one of two inputs is missing completely, it stands still.

== Supply and demand on the map

#taste[K] shows maps for supply and demand, #taste[W] changes the goods. The larger the circle, the larger the amount.

#bild("nachfrage", [Demand for #lower(ware-name("post")): the number is the price per wagonload, green means high, red means low. Grey numbers are old, see chapter 7.])
