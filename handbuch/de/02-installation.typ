#import "/handbuch/vorlage.typ": *

= Installation

Alle Pakete liegen auf der Projektseite: #adresse. Dort meldest du auch Fehler. Dies ist eine Testversion.

#liste((auto, 1fr), ([Plattform], [Stand]),
  [macOS], [spielbar, ab macOS 12, mit Apple-Chip oder Intel-Prozessor],
  [Windows], [spielbar, Windows 10 oder 11, 64 Bit],
  [Linux AMD64, ARM64], [spielbar, ab Ubuntu 24.04 oder Debian 13],
  [Amiga 1200], [spielbar mit 256 Farben, 2 MB Speicher],
  [Amiga 500], [spielbar mit 32 Farben, 1 MB Speicher],
  [Atari ST], [spielbar, 1 MB Speicher, Farb- oder Schwarzweiß-Monitor],
)

Windows und Linux sind bisher nur automatisch geprüft, noch nicht mit einem echten Fenster. Amiga und Atari ST sind im Emulator geprüft, noch nicht auf echten Geräten.

== Auf dem Mac installieren

+ Öffne die Datei mit der Endung `.dmg` und ziehe das Spiel auf den Ordner `Applications` daneben.
+ Starte es im Ordner „Programme“ mit einem Doppelklick. Beim ersten Mal meldet macOS, dass es das Spiel nicht überprüfen kann. Schließe die Meldung mit „Fertig“.
+ Öffne in den Systemeinstellungen „Datenschutz & Sicherheit“. Weiter unten steht der Name des Spiels. Klicke auf „Dennoch öffnen“ und bestätige.

Das ist nur einmal nötig. macOS fragt, weil das Spiel nicht bei Apple angemeldet ist. Gib es nur frei, wenn du es von der Projektseite hast. In älteren Versionen von macOS geht es auch so: das Spiel mit der rechten Maustaste anklicken und „Öffnen“ wählen.

== Unter Windows installieren

+ Klicke die ZIP-Datei mit der rechten Maustaste an und wähle „Alle extrahieren“.
+ Öffne den Ordner und starte das Spiel mit einem Doppelklick. `SDL3.dll` muss daneben liegen bleiben.
+ Meldet Windows „Der Computer wurde durch Windows geschützt“, klicke auf „Weitere Informationen“ und dann auf „Trotzdem ausführen“. Das Spiel hat keine Signatur. Gib es nur frei, wenn du es von der Projektseite hast.

== Unter Linux installieren

+ Entpacke das Archiv, `amd64` für PCs oder `arm64` für ARM-Rechner mit 64 Bit.
+ Starte in dem Ordner die Datei #raw(projekt.kennung), im Terminal mit #raw("./" + projekt.kennung).
+ Wenn du magst, trägt `./menue-eintrag.sh` das Spiel mit Symbol ins Menü ein, `./menue-eintrag.sh entfernen` nimmt es wieder heraus.

== Wo liegen die Spielstände?

#liste((auto, 1fr), ([System], [Ordner]),
  [macOS], raw("~/Library/Application Support/" + projekt.name_de + "/"),
  [Windows], raw("%APPDATA%\\" + projekt.name_de + "\\"),
  [Linux], raw("~/.local/share/" + projekt.name_de + "/"),
)

Von Hand gespeicherte Spiele heißen `stand1.sav` bis `stand`#erlebt("plaetze_hand")`.sav`, automatisch gesicherte `auto1.sav` bis `auto`#erlebt("plaetze_auto")`.sav`.

== Ton

Das Spiel klingelt, pfeift und hämmert. Wie laut, stellst du im Menü (#taste[Esc]) neben #knopf("TXT_LAUTSTAERKE") mit #knopf("TXT_ZEICHEN_MINUS") und #knopf("TXT_ZEICHEN_PLUS") ein. #taste[M] schaltet den Ton jederzeit aus und wieder an. Die Einstellung steht in `lautstaerke.txt` im selben Ordner. Findet das Spiel keine Tonausgabe, fehlt der Regler.

#pagebreak(weak: true)
== Amiga und Atari ST

Auf beiden läuft dasselbe Spiel mit denselben Regeln. Alles in diesem Handbuch gilt auch dort, bis auf die Unterschiede weiter unten.

Für den Amiga gibt es zwei Fassungen. Die mit 256 Farben braucht die Grafikchips AGA, einen Prozessor ab 68020 und 2 MB Speicher, also mindestens einen Amiga 1200 im Auslieferungszustand. Sie sieht fast so aus wie am Desktop. Die Fassung mit 32 Farben läuft ab dem Amiga 500 mit 1 MB, auch auf dem Amiga 1200.

#bildpaar("aga", "aga-karte", [Der Amiga 1200 mit 256 Farben: Zugfenster und die Karte Auslastung.])

#bildpaar("amiga", "atari", [Links der Amiga mit 32 Farben, rechts der Atari ST mit 16. Zugfenster und Stadtfenster.])

Am Schwarzweiß-Monitor des Atari ST ersetzen Muster die Farben. Das Spiel erkennt den Monitor beim Start selbst, die Diskette ist dieselbe.

#bildpaar("atari-swkarte", "atari-sw", [Der Atari ST am Schwarzweiß-Monitor: Karte und Stadtfenster.])

=== Starten

+ Schreibe das Abbild aus dem Paket auf eine leere Diskette, oder gib es deinem Gotek oder Nachbau: `spiel-aga.adf` für den Amiga 1200, `spiel-ocs.adf` für den Amiga mit 32 Farben, `spiel.st` für den Atari ST. Behalte eine Kopie. Das Spiel speichert auf seine eigene Diskette, sie darf also nicht schreibgeschützt sein.
+ Lege die Diskette in das erste Laufwerk und schalte den Rechner ein. Das Spiel startet von selbst. Bis zum ersten Bild kann eine halbe Minute vergehen.
+ Wähle die Sprache mit der Maus, mit #taste[1] oder #taste[D] für Deutsch, mit #taste[2] oder #taste[E] für Englisch. #taste[Esc] beendet das Programm.
+ Im Menü geht es weiter wie in Kapitel 3. Lass die Diskette im Laufwerk.

Zum Aufhören wählst du im Menü (#taste[Esc]) #knopf("TXT_BEENDEN"). Danach bist du wieder im Betriebssystem.

=== Speichern

Es gibt dieselben #erlebt("plaetze_hand") Plätze wie am Desktop. Von Diskette dauert Speichern oder Laden meist 15 bis 30 Sekunden. So lange steht #knopf("TXT_SCHREIBT") oder #knopf("TXT_LIEST") im Bild. Nimm die Diskette dann nicht heraus.

#achtung[*Von Diskette speichert das Spiel nie automatisch.* Drücke ab und zu #taste[S]. Bevor ungesicherte Änderungen verloren gehen, warnt das Spiel: #knopf("TXT_UNGESICHERT")]

- *Amiga:* Gespeichert wird nur auf die Diskette, von der du gestartet hast. Eine andere lässt das Spiel unberührt und meldet #knopf("TXT_DISKETTE_FEHLER")
- *Volle Diskette:* Nicht immer passen alle Plätze auf die Spieldiskette. Am wenigsten Platz ist auf dem Atari ST, die Diskette mit 256 Farben fasst etwa fünf lange Spiele. Dann erscheint dieselbe Meldung, und der alte Spielstand bleibt erhalten. Nimm eine zweite Kopie der Spieldiskette für neue Spiele.

=== Festplatte

Von der Festplatte gehen Laden und Speichern schneller, und das Spiel sichert automatisch: jeden Januar und beim Beenden.

Im Paket liegt dafür der Ordner `Festplatte`.

- *Amiga:* Kopiere daraus den Ordner #raw(projekt.name_de) und die Datei #raw(projekt.name_de + ".info") an dieselbe Stelle deiner Festplatte. Öffne den Ordner auf der Workbench, und klicke `spiel` doppelt an.
- *Atari ST:* Kopiere daraus den Ordner `SPIEL`, und starte darin `SPIEL.PRG`.

Die Spielstände liegen im selben Ordner wie das Programm.

=== Spielstände tauschen

Spielstände sind auf allen Plattformen gleich aufgebaut. Du kannst am Amiga anfangen und am Desktop weiterspielen, solange beide dieselbe Version des Spiels haben. Auf Diskette und Festplatte heißen sie auf den alten Geräten `STAND1.SAV` bis `STAND`#erlebt("plaetze_hand")`.SAV`. Unter Linux müssen die Namen klein geschrieben sein.

=== Was anders ist

#liste((auto, 1fr, 1fr, 1fr), ([], [Desktop], [Amiga mit 256 Farben], [Amiga mit 32 Farben, Atari ST]),
  [Tempo], [einfach, doppelt, vierfach], [wie am Desktop], [einfach, doppelt],
  [Karten mit #taste[K]], [Angebot, Nachfrage, Auslastung, Telegraf], [wie am Desktop], [ohne Auslastung],
  [Karte vergrößern], [Mausrad oder Tasten], table.cell(colspan: 2)[#taste[+] und #taste[#sym.minus] oder die Knöpfe oben rechts],
  [Lautstärke], [bleibt gespeichert], table.cell(colspan: 2)[beginnt bei jedem Start gleich],
  [Sprache wechseln], [jederzeit], table.cell(colspan: 2)[die Spieldiskette muss im Laufwerk liegen],
)

- *Amiga und Atari ST:* Offene Fenster zeigen neue Zahlen bei laufendem Spiel nur etwa alle zwei Sekunden.
- *Atari ST:* Die Karte rückt waagerecht in kleinen Sprüngen weiter. Zwei Firmen unterscheiden sich nur in wenigen Farben. Das Zugfenster zeigt kein Bild des Zuges.
- *Atari ST mit Schwarzweiß-Monitor:* Wiese ist weiß, Wald dunkel, Wasser quer gestreift. Deine Gleise sind durchgehend schwarz, die der anderen Firmen gemustert. Eine geplante Strecke ist schwarz, wenn du sie bauen kannst, sonst gestreift. Die Karte läuft etwas langsamer als am Farbmonitor.
- *Atari ST:* #taste[Undo] nimmt den letzten Bauauftrag zurück, wie #taste[Z].
