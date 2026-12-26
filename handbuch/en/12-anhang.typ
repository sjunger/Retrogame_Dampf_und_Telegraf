#import "/handbuch/vorlage.typ": *

= Appendix

== Engines

#liste((1fr, auto, auto, auto, auto, auto, auto), ([Engine], [On sale], [km/h], [Tons], [Price], [Per year], [Years]), rechts: (2, 3, 4, 5, 6),
  ..for l in loks { (l.name, if l.bis == "-" [from #l.ab] else [#l.ab#sym.dash.en#l.bis], zahl(l.tempo), zahl(l.zugkraft), zahl(l.preis), zahl(l.unterhalt), zahl(l.lebensdauer)) })

“Per year” is the upkeep of a new engine in thalers, “Years” its service life.

#achtung[Types, years and top speeds follow real engines, some of the figures are estimates. Load, price, upkeep and service life were chosen for the game.]

#grid(columns: (1fr,) * 4, column-gutter: 2mm, row-gutter: 4mm, align: center + bottom,
  ..loks.enumerate().map(((i, l)) => [#lokbild(i) #v(-0.6em) #text(size: 8.5pt, l.name)]))

#pagebreak(weak: true)
== Keys and mouse

#liste((auto, 1fr), ([Input], [Effect]),
  taste[Space bar], [Pause and continue],
  [#taste[1] #taste[2] #taste[3]], [Normal, double and quadruple speed (desktop and Amiga with 256 colours)],
  [#taste[+] #taste[#sym.minus], mouse wheel (desktop only)], [Zoom in and out],
  [Arrow keys, drag with right button, on the desktop also #taste[Shift] and drag], [Move the map, even while building],
  taste[G], spieltext("TXT_GLEIS_BAUEN"),
  taste[B], spieltext("TXT_BAHNHOF_BAUEN"),
  taste[A], [Build signals for a passing loop],
  taste[D], [Build telegraph line],
  taste[X], [Demolish],
  [#taste[Z], Atari ST also #taste[Undo]], [Undo the last build while time is stopped],
  taste[T], [List of trains],
  taste[F], [Bank: bonds, company value, economy],
  taste[O], [Shares and takeovers],
  taste[R], [Ranking: all companies compared],
  taste[E], [Goals of the scenario],
  taste[K], [Maps: supply, demand, traffic (desktop and Amiga with 256 colours), telegraph, off],
  taste[W], [Next goods on these maps],
  taste[J], [Last annual report],
  taste[S], [Save],
  taste[L], [Change language],
  taste[M], [Sound off and on again, volume in the menu],
  taste[Esc], [Cancel, close window, otherwise menu],
)

== If something does not work

/ The train is standing still and red: It has no schedule, or there is a gap in the line. Diagonal and straight track only connect when they meet on the same tile.
/ The train is standing still and grey: The line ahead is occupied. Build a passing loop, see chapter 4. If there is one already, it may be too short for your trains.
/ The train runs empty: Its wagons do not match what is supplied at its stops. The station window shows what is worth carrying.
/ A saved game is grey: It comes from another version or from different game data and cannot be loaded with this one.
/ There is a black border around the picture: The picture only grows in whole steps so that the pixels stay sharp.

=== On Amiga and Atari ST

/ The program ends again at once: Usually there is not enough memory. Start directly from the disk, unplug extra drives and close other programs. The version with 256 colours reports this in a window. It needs about 1.3 MB of free memory and the file `spiel256` next to it.
/ The game asks for an Amiga with AGA: This is the version with 256 colours. On this Amiga, use the one with 32 colours, `spiel-ocs.adf`.
/ A file name appears below the language buttons: This file is missing next to the program, or a different disk is in the drive.
/ #spieltext("TXT_DISKETTE_FEHLER"): Insert the game disk and remove the write protection. If it is full, use a second copy of the game disk.
/ The picture is jerky: The far and middle maps are slowest, the near one is fastest. Normal speed helps too.

== Licence and credits

Copyright #projekt.rechte. Source code: #adresse

The program is free software under the GNU General Public License, version 3 or later. You may use it, pass it on and change it. If you pass it on, changed or not, the same licence applies and the source code goes with it. There is no warranty.

Graphics, sound, texts and this manual are licensed under Creative Commons Attribution-ShareAlike 4.0 (CC BY-SA 4.0). The full texts come with the game.

The game contains parts of other projects: on the desktop SDL3 by Sam Lantinga and others, on Windows also MinGW-w64, on the Amiga libnix, on the Atari ST libcmini (LGPL 2.1), and arithmetic routines from the GCC compiler.

This manual is set with Typst, in the typefaces Libertinus Serif, DejaVu Sans Mono and New Computer Modern Math. The map is based on heights from ETOPO 2022 (NOAA, CC0) and rivers from Natural Earth (public domain). All pictures were drawn by the game itself.
