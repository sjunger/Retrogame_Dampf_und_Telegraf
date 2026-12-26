// Aussehen des Handbuchs und Hilfen für die Kapitel. Angelehnt an gedruckte
// Spielehandbücher um 1990: A5, Rahmen, wenige kräftige Farben aus dem Spiel.
#import "daten.typ": *
#import "quellen.typ": quellen

#let papier = rgb("#eeddbb")
#let leiste = rgb("#ccaa77")
#let tinte = rgb("#332222")
#let rot = rgb("#a82a1c")
#let gruen = rgb("#225533")

// Wörter der Vorlage selbst. Alles andere steht in den Kapiteln.
#let wort = (
  de: (
    handbuch: "Handbuch", inhalt: "Inhalt", kapitel: "Kapitel", stand: "Version",
    monate: ("Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September",
      "Oktober", "November", "Dezember"),
    tag: (t, m) => [#t. #m],
  ),
  en: (
    handbuch: "Manual", inhalt: "Contents", kapitel: "Chapter", stand: "Version",
    monate: ("January", "February", "March", "April", "May", "June", "July", "August", "September",
      "October", "November", "December"),
    tag: (t, m) => [#t #m],
  ),
).at(sprache)

#let datum(tag, monat) = (wort.tag)(tag, wort.monate.at(monat - 1))

// Letzter Tag einer Etappe des Szenarios
#let aufgabe-bis(nummer) = [#datum(1, 1) #etappe-ende(nummer)]

// --- Hilfen für die Kapitel ---

// Beschriftung aus dem Spiel. Platzhalter wie {1} werden der Reihe nach ersetzt.
#let spieltext(name, ..einsetzen) = {
  let t = text-roh(name)
  for (i, w) in einsetzen.pos().enumerate() { t = t.replace("{" + str(i + 1) + "}", w) }
  assert(not t.contains("{"), message: "Platzhalter ohne Wert in " + name)
  t
}
#let knopf(name, ..einsetzen) = box(
  fill: white, stroke: 0.5pt + tinte, inset: (x: 3pt), outset: (y: 2pt), radius: 0pt,
  text(size: 0.88em, spieltext(name, ..einsetzen)),
)
#let taste(t) = box(
  fill: papier, stroke: 0.5pt + tinte, inset: (x: 3.5pt), outset: (y: 2pt), radius: 2pt,
  text(size: 0.85em, weight: "bold", t),
)

#let bild(name, unterschrift, breite: 100%) = figure(
  box(stroke: 0.75pt + tinte, image(
    ordner + "/" + name + "-" + sprache + ".png", width: breite, scaling: "pixelated",
  )),
  caption: unterschrift,
)

// Zwei Bilder nebeneinander: ein Name wie bei #bild oder der ganze Pfad ab dem Projektordner
#let bildpaar(links, rechts, unterschrift) = {
  let einzeln(name) = box(stroke: 0.75pt + tinte, image(
    if name.starts-with("/") { name } else { ordner + "/" + name + "-" + sprache + ".png" },
    width: 100%, scaling: "pixelated",
  ))
  figure(grid(columns: (1fr, 1fr), column-gutter: 3mm, align: top, einzeln(links), einzeln(rechts)),
    caption: unterschrift)
}

// Lok von der Seite, gezeichnet vom Spiel. Alle im selben Maßstab.
#let lokbild(nummer) = image(ordner + "/lok-" + str(nummer) + ".png", height: 9.5mm, scaling: "pixelated")

// Quellen: #q("harkort") setzt die Nummer, #quellenliste() die Liste. Siehe quellen.typ.
#let q(..namen) = {
  let nummern = namen.pos().map(n => {
    let i = quellen.position(e => e.at(0) == n)
    assert(i != none, message: "Quelle fehlt in quellen.typ: " + n)
    i + 1
  }).sorted()
  super("[" + nummern.map(str).join(", ") + "]")
}
#let quellenliste() = {
  set text(size: 8pt)
  set par(justify: false)
  set enum(numbering: "[1]", spacing: 0.6em)
  enum(..quellen.map(e => link(e.at(2), e.at(1))))
}

#let kasten(farbe, inhalt) = block(
  width: 100%, fill: papier.lighten(45%), stroke: (left: 3pt + farbe), inset: 8pt, breakable: false,
  inhalt,
)
#let tipp(inhalt) = kasten(gruen, inhalt)
#let achtung(inhalt) = kasten(rot, inhalt)

// Tabelle mit Kopfzeile. rechts: Nummern der Spalten mit Zahlen
#let liste(spalten, kopf, rechts: (), ..zellen) = block(breakable: true, {
  set text(size: 8.5pt)
  set par(justify: false)
  table(
    columns: spalten,
    align: (x, y) => if x in rechts { right } else { left },
    stroke: none,
    inset: (x: 4pt, y: 3.5pt),
    fill: (x, y) => if y == 0 { leiste } else if calc.even(y) { papier.lighten(45%) },
    table.header(..kopf.map(k => strong(k))),
    ..zellen,
    table.hline(stroke: 0.75pt + tinte),
  )
})

// --- Seiten ---

#let titelseite() = {
  block(width: 100%, height: 62mm, fill: tinte, inset: (x: 14mm, bottom: 9mm), align(bottom, {
    set par(justify: false, leading: 0.3em)
    text(size: 33pt, fill: papier, weight: "bold", spiel)
    v(-1.2em)
    text(size: 20pt, fill: papier, beiname)
    v(-0.8em)
    text(size: 13pt, fill: leiste, jahreszahl("startjahr") + sym.dash.en + jahreszahl("endjahr"))
  }))
  v(-1.2em)
  block(width: 100%, height: 3mm, fill: rot)
  v(1fr)
  align(center, box(stroke: 2pt + tinte, image(
    ordner + "/titel.png", width: 128mm, scaling: "pixelated",
  )))
  v(1fr)
  block(width: 100%, inset: (x: 14mm, bottom: 12mm), {
    text(size: 20pt, wort.handbuch)
    h(1fr)
    text(size: 9pt, wort.stand + " " + version)
  })
}

#let handbuch(inhalt) = {
  set document(title: spiel + ": " + wort.handbuch, date: none)
  set text(lang: sprache, font: "Libertinus Serif", size: 10pt, fill: tinte)
  set par(justify: true, leading: 0.6em, spacing: 0.9em)
  set heading(numbering: "1.1")
  set enum(indent: 0pt, spacing: 0.8em)
  set list(indent: 0pt, spacing: 0.7em, marker: text(fill: rot, sym.square.filled.small))
  show figure.caption: it => text(size: 8.5pt, style: "italic", it.body)
  show figure: set block(above: 1.2em, below: 1.2em)
  show link: set text(fill: gruen)
  show heading.where(level: 1): it => {
    pagebreak(weak: true)
    block(width: 100%, below: 1.4em, {
      if it.numbering != none {
        text(size: 9pt, fill: rot, tracking: 1pt, upper(wort.kapitel + " " + counter(heading).display()))
        v(-0.5em)
      }
      par(justify: false, leading: 0.35em, text(size: 20pt, it.body))
      v(-0.6em)
      line(length: 100%, stroke: 2pt + tinte)
      v(-0.95em)
      line(length: 100%, stroke: 0.5pt + tinte)
    })
  }
  show heading.where(level: 2): set text(size: 12.5pt, fill: rot)
  show heading.where(level: 2): set block(above: 1.5em, below: 0.8em)

  set page(paper: "a5", margin: 0pt, fill: papier)
  titelseite()
  set page(
    margin: (inside: 18mm, outside: 14mm, top: 16mm, bottom: 18mm), fill: white, numbering: "1",
    footer: context {
      let seite = counter(page).get().first()
      set text(size: 8.5pt)
      line(length: 100%, stroke: 0.5pt + tinte)
      v(-0.5em)
      if calc.odd(seite) { [#spiel #h(1fr) #seite] } else { [#seite #h(1fr) #wort.handbuch] }
    },
  )
  heading(level: 1, numbering: none, outlined: false, wort.inhalt)
  outline(title: none, depth: 1, indent: 0pt)
  inhalt
}
