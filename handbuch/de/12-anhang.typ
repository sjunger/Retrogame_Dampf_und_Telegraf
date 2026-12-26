#import "/handbuch/vorlage.typ": *

= Anhang

== Lokomotiven

#liste((1fr, auto, auto, auto, auto, auto, auto), ([Lok], [Bauzeit], [km/h], [Tonnen], [Preis], [im Jahr], [Jahre]), rechts: (2, 3, 4, 5, 6),
  ..for l in loks { (l.name, if l.bis == "-" [ab #l.ab] else [#l.ab#sym.dash.en#l.bis], zahl(l.tempo), zahl(l.zugkraft), zahl(l.preis), zahl(l.unterhalt), zahl(l.lebensdauer)) })

„Im Jahr“ ist der Unterhalt einer neuen Lok in Talern, „Jahre“ ihre Lebensdauer.

#achtung[Bauarten, Baujahre und Höchstgeschwindigkeiten haben echte Vorbilder, einige Angaben sind geschätzt. Zugkraft, Preis, Unterhalt und Lebensdauer sind für das Spiel festgelegt.]

#grid(columns: (1fr,) * 4, column-gutter: 2mm, row-gutter: 4mm, align: center + bottom,
  ..loks.enumerate().map(((i, l)) => [#lokbild(i) #v(-0.6em) #text(size: 8.5pt, l.name)]))

#pagebreak(weak: true)
== Tasten und Maus

#liste((auto, 1fr), ([Eingabe], [Wirkung]),
  taste[Leertaste], [Pause und weiter],
  [#taste[1] #taste[2] #taste[3]], [Tempo einfach, doppelt, vierfach (Desktop und Amiga mit 256 Farben)],
  [#taste[+] #taste[#sym.minus], Mausrad (nur Desktop)], [Karte vergrößern und verkleinern],
  [Pfeiltasten, rechte Maustaste ziehen, am Desktop auch #taste[Umschalt] und Ziehen], [Karte verschieben, auch beim Bauen],
  taste[G], spieltext("TXT_GLEIS_BAUEN"),
  taste[B], spieltext("TXT_BAHNHOF_BAUEN"),
  taste[A], [Signale für eine Ausweichstelle bauen],
  taste[D], [Telegrafenleitung bauen],
  taste[X], [Abreißen],
  [#taste[Z], Atari ST auch #taste[Undo]], [Letzten Bauauftrag zurücknehmen, solange die Zeit steht],
  taste[T], [Liste der Züge],
  taste[F], [Bank: Anleihen, Firmenwert, Konjunktur],
  taste[O], [Börse: Aktien und Übernahmen],
  taste[R], [Rangliste: alle Firmen im Vergleich],
  taste[E], [Aufgaben des Szenarios],
  taste[K], [Karten: Angebot, Nachfrage, Auslastung (Desktop und Amiga mit 256 Farben), Telegraf, wieder aus],
  taste[W], [Nächste Ware auf diesen Karten],
  taste[J], [Letzter Jahresabschluss],
  taste[S], [Speichern],
  taste[L], [Sprache wechseln],
  taste[M], [Ton aus und wieder an, Lautstärke im Menü],
  taste[Esc], [Abbrechen, Fenster schließen, sonst Menü],
)

== Wenn etwas nicht klappt

/ Der Zug steht und ist rot: Er hat keinen Fahrplan, oder in der Strecke ist eine Lücke. Schräge und gerade Gleise verbinden sich nur, wenn sie im selben Feld zusammentreffen.
/ Der Zug steht und ist grau: Vor ihm ist die Strecke belegt. Baue eine Ausweichstelle, siehe Kapitel 4. Gibt es schon eine, ist sie vielleicht zu kurz für deine Züge.
/ Der Zug fährt leer: Seine Wagen passen nicht zu dem, was an den Halten angeboten wird. Das Fenster des Bahnhofs zeigt, was sich lohnt.
/ Ein Spielstand ist grau: Er stammt aus einer anderen Version oder von anderen Spieldaten und lässt sich damit nicht laden.
/ Um das Bild ist ein schwarzer Rand: Es wächst nur in ganzen Stufen, damit die Punkte scharf bleiben.

=== Auf Amiga und Atari ST

/ Das Programm endet sofort wieder: Meist fehlt Speicher. Starte direkt von der Diskette, trenne Zusatzlaufwerke und schließe andere Programme. Die Fassung mit 256 Farben meldet das in einem Fenster. Sie braucht rund 1,3 MB freien Speicher und die Datei `spiel256` neben sich.
/ Das Spiel verlangt einen Amiga mit AGA: Das ist die Fassung mit 256 Farben. Nimm auf diesem Amiga die mit 32 Farben, `spiel-ocs.adf`.
/ Unter den Sprachknöpfen steht ein Dateiname: Diese Datei fehlt neben dem Programm, oder es liegt eine andere Diskette im Laufwerk.
/ #spieltext("TXT_DISKETTE_FEHLER"): Lege die Spieldiskette ein und entferne den Schreibschutz. Ist sie voll, nimm eine zweite Kopie der Spieldiskette.
/ Das Bild ruckelt: Die weite und die mittlere Karte sind am langsamsten, die nahe ist am schnellsten. Auch das einfache Tempo hilft.

== Lizenz und Mitwirkende

Copyright #projekt.rechte. Quellcode: #adresse

Das Programm ist freie Software unter der GNU General Public License, Version 3 oder neuer. Du darfst es benutzen, weitergeben und verändern. Gibst du es weiter, auch verändert, gilt dieselbe Lizenz, und der Quellcode gehört dazu. Es gibt keine Garantie.

Grafik, Ton, Texte und dieses Handbuch stehen unter Creative Commons Namensnennung, Weitergabe unter gleichen Bedingungen 4.0 (CC BY-SA 4.0). Die vollständigen Texte liegen dem Spiel bei.

Im Spiel stecken Teile anderer Projekte: am Desktop SDL3 von Sam Lantinga und anderen, unter Windows dazu MinGW-w64, auf dem Amiga libnix, auf dem Atari ST libcmini (LGPL 2.1), dazu Rechenroutinen des Compilers GCC.

Dieses Handbuch ist mit Typst gesetzt, in den Schriften Libertinus Serif, DejaVu Sans Mono und New Computer Modern Math. Die Karte beruht auf Höhen aus ETOPO 2022 (NOAA, CC0) und Flüssen von Natural Earth (gemeinfrei). Alle Bilder hat das Spiel selbst gezeichnet.
