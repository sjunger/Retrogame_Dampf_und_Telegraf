#import "/handbuch/vorlage.typ": *

= Installation

All packages are on the project page: #adresse. You can report bugs there, too. This is a test version.

#liste((auto, 1fr), ([Platform], [Status]),
  [macOS], [playable, macOS 12 or later, Apple silicon or Intel processor],
  [Windows], [playable, Windows 10 or 11, 64-bit],
  [Linux AMD64, ARM64], [playable, Ubuntu 24.04 or Debian 13 or later],
  [Amiga 1200], [playable with 256 colours, 2 MB of memory],
  [Amiga 500], [playable with 32 colours, 1 MB of memory],
  [Atari ST], [playable, 1 MB of memory, colour or monochrome monitor],
)

Windows and Linux have only been tested automatically so far, not yet with a real window. Amiga and Atari ST have been tested in an emulator, not yet on real machines.

== Installing on the Mac

+ Open the file ending in `.dmg` and drag the game onto the `Applications` folder next to it.
+ Double-click it in the “Applications” folder. The first time, macOS says that it cannot verify the game. Close the message with “Done”.
+ In System Settings, open “Privacy & Security”. Further down you will find the name of the game. Click “Open Anyway” and confirm.

You only need to do this once. macOS asks because the game is not registered with Apple. Only allow it if you got it from the project page. In older versions of macOS you can also right-click the game and choose “Open”.

== Installing on Windows

+ Right-click the ZIP file and choose “Extract All”.
+ Open the folder and double-click the game, which has its German name there. `SDL3.dll` must stay next to it.
+ If Windows says “Windows protected your PC”, click “More info” and then “Run anyway”. The game is not signed. Only allow it if you got it from the project page.

== Installing on Linux

+ Unpack the archive, `amd64` for PCs or `arm64` for 64-bit ARM computers.
+ Start the file #raw(projekt.kennung) in that folder, in a terminal with #raw("./" + projekt.kennung).
+ If you like, `./menue-eintrag.sh` adds the game with its icon to the menu, `./menue-eintrag.sh entfernen` removes it again.

== Where are saved games kept?

#liste((auto, 1fr), ([System], [Folder]),
  [macOS], raw("~/Library/Application Support/" + projekt.name_de + "/"),
  [Windows], raw("%APPDATA%\\" + projekt.name_de + "\\"),
  [Linux], raw("~/.local/share/" + projekt.name_de + "/"),
)

The folder has the German name of the game in every language. Games you save yourself are called `stand1.sav` to `stand`#erlebt("plaetze_hand")`.sav`, automatic saves `auto1.sav` to `auto`#erlebt("plaetze_auto")`.sav`.

== Sound

The game rings, whistles and hammers. Set how loud in the menu (#taste[Esc]) next to #knopf("TXT_LAUTSTAERKE") with #knopf("TXT_ZEICHEN_MINUS") and #knopf("TXT_ZEICHEN_PLUS"). #taste[M] turns the sound off and on again at any time. The setting is stored in `lautstaerke.txt` in the same folder. If the game finds no sound output, the control is missing.

#pagebreak(weak: true)
== Amiga and Atari ST

Both run the same game with the same rules. Everything in this manual applies to them too, except for the differences listed below.

There are two versions for the Amiga. The one with 256 colours needs the AGA graphics chips, a 68020 processor or better and 2 MB of memory, so at least an unexpanded Amiga 1200. It looks almost the same as on the desktop. The version with 32 colours runs on an Amiga 500 with 1 MB or better, including the Amiga 1200.

#bildpaar("aga", "aga-karte", [The Amiga 1200 with 256 colours: train window and the traffic map.])

#bildpaar("amiga", "atari", [The Amiga with 32 colours on the left, the Atari ST with 16 on the right. Train window and town window.])

On the monochrome monitor of the Atari ST, patterns replace the colours. The game recognises the monitor by itself when it starts, the disk is the same.

#bildpaar("atari-swkarte", "atari-sw", [The Atari ST on the monochrome monitor: map and town window.])

=== Starting

+ Write the disk image from the package to an empty disk, or give it to your Gotek or FPGA machine: `spiel-aga.adf` for the Amiga 1200, `spiel-ocs.adf` for the Amiga with 32 colours, `spiel.st` for the Atari ST. Keep a copy. The game saves to its own disk, so it must not be write-protected.
+ Put the disk into the first drive and switch the computer on. The game starts by itself. It can take half a minute until the first picture appears.
+ Choose the language with the mouse, with #taste[1] or #taste[D] for German, with #taste[2] or #taste[E] for English. #taste[Esc] quits the program.
+ In the menu, carry on as in chapter 3. Leave the disk in the drive.

To stop playing, choose #knopf("TXT_BEENDEN") in the menu (#taste[Esc]). This takes you back to the operating system.

=== Saving

There are the same #erlebt("plaetze_hand") slots as on the desktop. From disk, saving or loading usually takes 15 to 30 seconds. Meanwhile the screen shows #knopf("TXT_SCHREIBT") or #knopf("TXT_LIEST"). Do not remove the disk then.

#achtung[*When run from disk, the game never saves automatically.* Press #taste[S] now and then. Before unsaved changes are lost, the game warns you: #knopf("TXT_UNGESICHERT")]

- *Amiga:* The game only saves to the disk you started from. It leaves any other disk alone and reports #knopf("TXT_DISKETTE_FEHLER")
- *Full disk:* Not all slots always fit on the game disk. Space is tightest on the Atari ST, and the disk with 256 colours holds about five long games. The same message appears then, and the old saved game is kept. Use a second copy of the game disk for new games.

=== Hard disk

Loading and saving are faster from the hard disk, and the game saves automatically: every January and when you quit.

The package has a folder `Festplatte` (hard disk) for this.

- *Amiga:* Copy the folder #raw(projekt.name_de) and the file #raw(projekt.name_de + ".info") to the same place on your hard disk. Open the folder on the Workbench and double-click `spiel`.
- *Atari ST:* Copy the folder `SPIEL` and start `SPIEL.PRG` in it.

Saved games are in the same folder as the program.

=== Exchanging saved games

Saved games have the same format on every platform. You can start on the Amiga and continue on the desktop as long as both have the same version of the game. On floppy disk and hard disk of the old machines they are called `STAND1.SAV` to `STAND`#erlebt("plaetze_hand")`.SAV`. On Linux the names must be in lower case.

=== What is different

#liste((auto, 1fr, 1fr, 1fr), ([], [Desktop], [Amiga with 256 colours], [Amiga with 32 colours, Atari ST]),
  [Speed], [normal, double, quadruple], [as on the desktop], [normal, double],
  [Maps with #taste[K]], [supply, demand, traffic, telegraph], [as on the desktop], [no traffic map],
  [Zooming], [mouse wheel or keys], table.cell(colspan: 2)[#taste[+] and #taste[#sym.minus] or the buttons at the top right],
  [Volume], [is remembered], table.cell(colspan: 2)[starts the same every time],
  [Changing language], [at any time], table.cell(colspan: 2)[the game disk must be in the drive],
)

- *Amiga and Atari ST:* While time is running, open windows show new figures only about every two seconds.
- *Atari ST:* The map moves sideways in small steps. Companies differ in only a few colours. The train window has no picture of the train.
- *Atari ST with monochrome monitor:* Meadows are white, forests dark, water has horizontal stripes. Your own tracks are solid black, those of other companies are patterned. A planned line is black if you can build it, otherwise striped. The map scrolls a little more slowly than on the colour monitor.
- *Atari ST:* #taste[Undo] takes back the last build, like #taste[Z].
