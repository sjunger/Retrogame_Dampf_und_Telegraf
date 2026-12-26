// Handbuch, Ausgabe je nach --input sprache=de oder en
#import "vorlage.typ": *

#show: handbuch

#for kapitel in (
  "01-willkommen",
  "02-installation",
  "03-erste-strecke",
  "04-strecken",
  "05-zuege",
  "06-waren",
  "07-telegraf",
  "08-bank",
  "09-konkurrenz",
  "10-strategie",
  "11-geschichte",
  "12-anhang",
) {
  include sprache + "/" + kapitel + ".typ"
}
