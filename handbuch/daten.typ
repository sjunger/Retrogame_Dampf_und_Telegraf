// Liest die Textdateien aus daten/. Fehlt ein Wert, bricht der Build ab.

#let sprache = sys.inputs.at("sprache", default: "de")
#let ordner = sys.inputs.at("bilder", default: "/bau/desktop/handbuch")

#let zeilen(datei) = {
  read(datei).split("\n").map(z => z.trim()).filter(z => z != "" and not z.starts-with("#"))
}

// Dateien mit Zeilen der Form: name = wert
#let paare(datei) = {
  let ergebnis = (:)
  for zeile in zeilen(datei) {
    let teile = zeile.split("=")
    ergebnis.insert(teile.first().trim(), teile.slice(1).join("=").trim())
  }
  ergebnis
}

// Tabellen mit Leerzeichen zwischen den Spalten
#let tabelle(datei) = zeilen(datei).map(z => z.split(regex("\s+")))

#let projekt = paare("/daten/projekt.txt")
#let spiel = projekt.at("name_" + sprache)
#let beiname = projekt.at("beiname_" + sprache)
#let version = projekt.version
#let adresse = link(projekt.adresse)

#let texte = paare("/daten/texte/" + sprache + ".txt")
#let text-roh(name) = texte.at(name).replace("{spielname}", spiel).replace("{beiname}", beiname)

#let zahl(n) = {
  let ziffern = str(calc.abs(n))
  let teile = ()
  while ziffern.len() > 3 {
    teile.insert(0, ziffern.slice(-3))
    ziffern = ziffern.slice(0, -3)
  }
  teile.insert(0, ziffern)
  (if n < 0 { sym.minus } else { "" }) + teile.join(texte.TXT_TAUSENDERZEICHEN)
}

#let werte = paare("/daten/spiel/werte.txt")
#let wert-zahl(name) = int(werte.at(name))
#let wert(name) = zahl(wert-zahl(name))
#let jahreszahl(name) = werte.at(name)
// In werte.txt stehen Tage, das Jahr hat 360
#let monate(name) = calc.round(wert-zahl(name) / 30)

#let loks = tabelle("/daten/spiel/loks.txt").map(z => (
  name: text-roh("TXT_LOK_" + upper(z.at(0))),
  ab: z.at(1), bis: z.at(2), tempo: int(z.at(3)), zugkraft: int(z.at(4)),
  preis: int(z.at(5)), unterhalt: int(z.at(6)), lebensdauer: int(z.at(7)),
))

#let ware-name(name) = text-roh("TXT_WARE_" + upper(name))
#let waren = tabelle("/daten/spiel/waren.txt").map(z => (
  kennung: z.at(0), name: ware-name(z.at(0)),
  preis: int(z.at(1)), verlust: int(z.at(2)), wagenpreis: int(z.at(3)), gewicht: int(z.at(4)),
  erzeugt: int(z.at(5)), verbraucht: int(z.at(6)),
))

#let betriebe = zeilen("/daten/spiel/betriebe.txt").map(zeile => {
  let (links, rechts) = zeile.split(">")
  let felder = links.trim().split(regex("\s+"))
  let posten(p) = {
    let (ware, menge) = p.trim().split("*")
    (name: ware-name(ware), kennung: ware, menge: int(menge))
  }
  (
    kennung: felder.at(0),
    name: text-roh("TXT_BETRIEB_" + upper(felder.at(0))),
    braucht: felder.slice(1).filter(p => p != "-").map(posten),
    liefert: posten(rechts),
  )
})

// Szenario: Jahr, in dem eine Etappe endet, und Jahr, in dem die Zeitung ein Ereignis meldet
#let szenario = tabelle("/daten/karte/szenario.txt")
#let etappe-ende(nummer) = szenario.filter(z => z.at(0) == "etappe").at(nummer - 1).at(1)
#let ereignis-jahr(name) = szenario.find(z => z.at(0) == "ereignis" and z.at(2) == name).at(1)

// Was beim Durchspielen von Kapitel 3 herauskam, siehe werkzeuge/handbuchbilder.c
#let gespielt = json(ordner + "/werte.json")
#let erlebt(name) = zahl(gespielt.at(name))
#let staedte = tabelle("/daten/karte/staedte.txt").map(z => z.at(0))
#let stadt(name) = text-roh("TXT_STADTNAME_" + upper(staedte.at(gespielt.at(name))))
// Betriebe einer Stadt, "start" oder "ziel"
#let betriebe-in(name) = {
  let bits = gespielt.at("betriebe_" + name)
  betriebe.enumerate().filter(((i, b)) => calc.odd(calc.quo(bits, calc.pow(2, i)))).map(((i, b)) => b)
}
