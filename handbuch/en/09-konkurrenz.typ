#import "/handbuch/vorlage.typ": *

= The competition

Up to three fictional railway owners compete with you. They start on the same day as you, with the same money and under the same rules. Set their number in the start menu, next to #knopf("TXT_NEUES_SPIEL"). Each click on #knopf("TXT_GEGNER_1") adds one, and after three comes #knopf("TXT_GEGNER_0").

== Who you are up against

- *#spieltext("TXT_FIRMA_HAGEDORN")* (purple) relies on mail and passengers, plans carefully and seldom borrows. If you choose a single rival, this is the one.
- *#spieltext("TXT_FIRMA_OSTERLOH")* (orange) prefers freight for the industries. This company grows slowly, but takes coal, ore and steel from under your nose. It joins as the second rival.
- *#spieltext("TXT_FIRMA_BRINKMANN")* (turquoise) builds whatever the till and the bank allow, even if it takes many years to pay off. This is the third rival.

== How strong they are

Below the number of rivals you set their strength: #knopf("TXT_STUFE_2"), #knopf("TXT_STUFE_1") or #knopf("TXT_STUFE_0"). #knopf("TXT_STUFE_2") is meant for your first games, so it is the default. Rivals never get more money or better prices at any level, they just play differently:

#liste(
  (auto, auto, auto, auto, 1fr),
  ([Level], [Start], [Plan], [Trains per rival], [Buy shares]),
  rechts: (3,),
  ..(("2", "leicht"), ("1", "mittel"), ("0", "schwer")).map(((nr, stufe)) => (
    spieltext("TXT_STUFE_" + nr),
    if wert-zahl("beginn_" + stufe) == 0 [at once] else [after #monate("beginn_" + stufe) months],
    if wert-zahl("pause_" + stufe) < 60 [every #wert("pause_" + stufe) days] else [every #monate("pause_" + stufe) months],
    wert("zuege_" + stufe),
    ([only their own], [also in other rivals], [also in you]).at(wert-zahl("aktien_" + stufe)),
  )).flatten(),
)

Several rivals take turns to plan, so each of them builds less often. The level applies to the whole game and cannot be changed later.

== What a rival does

A rival looks for two towns where a train would pay, builds the line and runs it, then plans the next one. If nothing more pays on the existing network, the rival starts again somewhere else. Old engines are replaced and loss-making trains sold. Rivals, too, only know the prices that a train or the mail coach has brought them.

When your rival opens a station, a note appears at the top left. Click it to see the place on the map. Rivals like to build where a lot is waiting, and that includes your towns.

#tipp[Good lines are soon taken. Whoever runs first loads first, and every delivery lowers the price for the next one.]

#bild("netz", [The Rhine and Ruhr after 25 years with three rivals: each colour is a company, your own track is black.])

A rival who has earned enough turns to the stock market. Hagedorn first buys back its own shares, Brinkmann buys up other companies, on #knopf("TXT_STUFE_0") including yours. A note tells you when one rival takes over another. Chapter 8 has the details.

== Crossing other companies' track

Track owned by other companies has its own colour on the map. You may cross it, but not run trains on it. Drag your track across at the usual price. The rules:

- Straight across only: your track cannot start, end or turn on that tile.
- Plain track only: not at junctions, track ends, stations or passing loops.
- The tiles directly before and after must be free or your own. Two foreign tracks side by side cannot be crossed.

Neither company can build a junction or a station on the crossing itself. While another company's train is passing over it, yours waits at the last stop before it. A passing loop close to the crossing shortens the stretch your train needs to have clear.

Telegraph lines work the same way. #taste[X] removes only your own side, and always both halves of a crossing.

== Shared towns

Several companies may have stations in the same town. They share what is waiting there: whoever loads first gets it. And what one of them delivers lowers the price for the other as well.

== How many trains?

There can be no more than 64 trains in the whole country. How many of them a rival may buy depends on the level, the rest are for you: against three rivals, #(64 - 3 * wert-zahl("zuege_leicht")) on #knopf("TXT_STUFE_2") and #(64 - 3 * wert-zahl("zuege_schwer")) on #knopf("TXT_STUFE_0"). When a rival disappears, that share becomes yours.

Whoever takes over a company also gets its trains, even if that is more than the limit. They can only buy new ones once they are back below it.

== When a rival goes bankrupt

The rule applies to rivals as well: below zero on two New Year's Days in a row, and the company is finished. Its trains disappear, its track and stations stay. You can take them over in the #knopf("TXT_BOERSE") window (#taste[O]) with #knopf("TXT_UEBERNEHMEN"), always the whole network at once. It costs #wert("uebernahme") percent of what building it on plains would have cost. Crossings become junctions.

#tipp[Track and stations you take over have running costs too. Use #taste[X] to remove what you do not need.]
