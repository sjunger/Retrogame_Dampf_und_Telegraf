#import "/handbuch/vorlage.typ": *

= Bank and stock market

== Good years and bad years

The economy has five levels: crisis, slump, normal, upswing and boom. It can move by one level at New Year. It usually climbs for a few years and then falls again, but nobody knows exactly when.

- *Prices:* for each level, all towns pay #wert("konjunktur_stufe") percent more or less than usual.
- *Interest:* borrowed money is cheap in good years and expensive in bad ones.

You will find the current level in the newspaper of 1 January and in the #knopf("TXT_BANK") window. Open it with #taste[F] or the coin on the left edge.

#bild("bank", [The left side shows what the company is worth, the right side what it has borrowed.], breite: 82%)

== Bonds

A bond brings in #wert("anleihe") thalers at once. In a normal economy it costs #wert("anleihe_zins") percent interest a year. *The rate on the day of issue stays the same*, even if the economy changes. You can repay at any time, there is no deadline.

The bank lends no more than #wert("anleihe_rahmen") percent of the company value, and never more than #gespielt.anleihen_max bonds. You can borrow even when your cash is below zero.

#tipp[Borrow in good years. If you still have expensive bonds from a crisis, repay them and take out new ones at the lower rate.]

== What the company is worth

The company value includes:

- the money in the till
- #wert("wert_strecke") percent of the building cost of track and stations, with all track counted as if on plains
- the resale value of the trains
- shares in other companies, at their current price
- #wert("wert_ertrag") years' profit: what operations earned last year after interest, not counting building and buying. A loss counts as zero.

Bonds are subtracted. So a line that earns next to nothing makes the company poorer, and a good line makes it richer.

== Shares

Next to the bank you will find #knopf("TXT_BOERSE"), or press #taste[O]. Every company has #gespielt.aktien shares. At the start all of them are on sale: you can buy them, and on #knopf("TXT_STUFE_0") so can your rivals.

#bild("boerse", [All companies at the top, the selected one below: who owns it and what ten more shares cost.], breite: 82%)

- *Share price:* it follows the company value every month, divided by the number of shares. It rises when a company does well.
- *What you pay:* the more shares are already taken, the more the next one costs. Every deal also costs a fee of #wert("spesen") percent.
- *Limit:* you can buy at most #wert("aktien_jahr") shares of each company a year. You can always sell.
- *Dividend:* at New Year every company pays out #wert("dividende") percent of its operating profit to its shareholders, provided there is enough money in the till. You pay it too, but not on shares you hold in your own company.

== Takeovers

// Die Hälfte steht im Satz als Zahl
#assert(gespielt.aktien == 100)
With 51 shares you hold the majority, and the button #knopf("TXT_UEBERNEHMEN") appears. You pay the current price for every share that belongs neither to you nor to the company itself, including those still on sale. In return you get everything: cash, lines, stations and running trains, but also the bonds and debts. Where your tracks crossed, there are now junctions. A company that holds #calc.quo(gespielt.aktien, 2) of its own shares cannot be taken over.

If someone else takes over a company in which you hold shares, you are paid for them.

*On #knopf("TXT_STUFE_0") your rivals can do the same.* If one of them buys your shares, a notice warns you at every tenth share. If you are taken over, the game ends, though older saved games still work. There is only one defence: buy your own shares. With 50 of them you are safe, and you cannot hold more.

#tipp[Act on the first warning. Your rival can only buy #wert("aktien_jahr") shares a year as well, so you still have time to catch up.]

== Debt

Running costs are charged even when the till is empty. If your cash drops below zero, you pay #wert("schuldzins") percent interest a year, more than for any bond. You can only build and buy with money you have.

== Bankruptcy

// Die Zahl steht im Satz als Wort
#assert(gespielt.pleite_jahre == 2)
If your cash is below zero at the annual report, the newspaper warns you. If it still is a year later, the company is bankrupt and the game is over. Only the balance on 1 January counts. You can continue from older saved games.

#tipp[When money is short, selling helps faster than building new lines: start with trains that made a loss last year.]

== The scenario

*Rhine and Ruhr #jahreszahl("startjahr") to #jahreszahl("endjahr"):* the scenario has three stages. Each one sets you goals, and each goal is worth points. Whatever you have not done by the end of the stage is missed. That only costs you the points, the game goes on.

#bild("aufgaben", [The goals at the start. A green box means done, a red one missed.], breite: 82%)

Press #taste[E] to open the #knopf("TXT_AUFGABEN") window. At the end of each stage it appears by itself.

- You may reach the goals of later stages early.
- Done is done, even if you tear up the line afterwards.
- For a line, both towns need a station of your own and your own track has to connect them. Detours are fine.
- Company value counts on 1 January, everything else is checked every month.

The scenario also brings what the region really went through: crises and good years, new mines and ironworks. The newspaper reports them.

Rather play without goals? Click #knopf("TXT_SZENARIO") in the start menu and it changes to #knopf("TXT_FREIES_SPIEL"). The map is the same.

== Ranking and goal

*In the free game your goal is to own the most valuable railway on 1 January #jahreszahl("zieljahr").* In the scenario this is the last goal, and the day that counts is 1 January #jahreszahl("endjahr"). The #knopf("TXT_RANG") shows where you stand. It is the third tab next to bank and shares, or press #taste[R].

#bild("rangliste", [All companies by value, with their history below. Each line has the colour the company has on the map.], breite: 82%)

The comparison always uses the values of the last 1 January. The newspaper of that day also tells you your place. Companies that went bankrupt or were taken over are listed at the end without a place.

On the final day the newspaper is followed by the #knopf("TXT_ZIEL_TITEL") with the winner. After that you can keep playing with the same company for as long as you like. The result stays at the bottom of the ranking.

#tipp[#wert("wert_ertrag") years' profit count towards the company value, but only the result of the last year is used. So make sure your trains earn well in the year before the final day.]
