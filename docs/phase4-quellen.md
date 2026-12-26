# Quellen und Machbarkeit für Phase 4

Phase 4, Aufgabe 1 bis 4 und 9. Stand: 25.12.2026.

## Ergebnis

- **Karte:** Höhen und Flüsse gibt es gemeinfrei. Rhein und Ruhr passen mit 1 km je Feld auf die Karte.
- **Städte:** 40 Vorschläge, alle mit belegter Einwohnerzahl. Sieben Zahlen stammen allerdings erst von etwa 1860.
- **Loks:** zehn Bauarten. Die meisten Jahre und Tempi sind belegt, die Zugkraft ist ein Spielwert.
- **Atari ST:** höchstens 48 verschiedene Kacheln gleichzeitig im Bild.

## Kartendaten

| Zweck | Daten | Lizenz | Größe |
|---|---|---|---|
| Höhen | [ETOPO 2022, 15 Bogensekunden](https://doi.org/10.25921/fd45-gt74), nur der Ausschnitt | CC0 laut [data.gov](https://catalog.data.gov/dataset/etopo-2022-15-arc-second-global-relief-model). Der [Server der NOAA](https://coastwatch.pfeg.noaa.gov/erddap/griddap/ETOPO_2022_v1_15s.html) erlaubt freie Nutzung und Weitergabe | 15,9 MB als Textdatei |
| Flüsse | [Natural Earth](https://www.naturalearthdata.com/about/terms-of-use/), Flüsse 1:10 Mio., Datei für die Welt und Ergänzung für Europa | gemeinfrei, auch kommerziell und ohne Namensnennung | 2,1 und 0,6 MB |

Eine Zelle der Höhendaten ist etwa 0,3 × 0,5 km groß, also feiner als ein Feld. OpenStreetMap ist nicht nötig.

**So ist die Karte entstanden** (`werkzeuge/karte/rhein_ruhr.py`, Ergebnis in `daten/karte/`):

- **Höhe:** 15 Stufen zu je 50 m. Es zählt ein niedriger Wert je Feld, weil Bahnen im Tal fahren. Danach geglättet, benachbarte Felder unterscheiden sich um höchstens eine Stufe.
- **Hügel und Berge:** nach dem Höhenunterschied im Umkreis von 2 km, ab 150 m Hügel, ab 265 m Berg. Diese Grenzen sind Spielwerte.
- **Flüsse:** Rhein, Ruhr, Lippe, Ems, Mosel, Weser und Fulda aus den Daten. Wupper, Sieg und Lahn fehlen dort. Ihr Lauf folgt den Tälern der Höhendaten zwischen Punkten, die ich gesetzt habe, er ist also nur ungefähr. Die Linie, die in den Daten „Fulda“ heißt, kommt auf der Karte aus dem Westen, aus dem Rothaargebirge. Dort fließt in Wirklichkeit die Eder. Erft und Lenne fehlen ganz.
- **Wälder:** frei verteilt, bevorzugt in bewegtem Gelände. Mit den Wäldern von 1838 hat das nichts zu tun.


**Ausschnitt:** 5,90° bis 9,57° Ost und 50,33° bis 52,06° Nord, von Kleve und Aachen bis Kassel, von Münster bis Koblenz.

## Städte

Zahlen möglichst nah an 1838. „Pierer“ ist Pierer's Universal-Lexikon von 1857 bis 1865 und zählt teils später, für den Start 1838 sind diese Werte eher zu hoch.

| Stadt | Jahr | Einwohner | Quelle |
|---|---|---|---|
| Köln | 1837 | 72.237 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Köln) |
| Aachen | 1840 | 44.289 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Aachen) |
| Elberfeld | 1840 | 31.514 | [Wikipedia](https://de.wikipedia.org/wiki/Elberfeld) |
| Kassel | 1837 | 31.349 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Kassel) |
| Krefeld | 1840 | 25.897 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Krefeld) |
| Düsseldorf | 1840 | 25.063 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Düsseldorf) |
| Münster | um 1860 | 25.400 | [Pierer](http://www.zeno.org/Pierer-1857/A/M%C3%BCnster+[3]) |
| Koblenz | 1836 | 13.307 | [Wikipedia](https://de.wikipedia.org/wiki/Koblenz) |
| Bonn | 1840 | 15.050 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Bonn) |
| Wesel | um 1860 | 16.220 | [Pierer](http://www.zeno.org/Pierer-1857/A/Wesel) |
| Dortmund | 1849 | 10.532 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Dortmund) |
| Iserlohn | 1840 | 10.311 | [Wikipedia](https://de.wikipedia.org/wiki/Geschichte_der_Stadt_Iserlohn) |
| Düren | um 1860 | 10.000 | [Pierer](http://www.zeno.org/Pierer-1857/A/D%C3%BCren) |
| Solingen | um 1860 | 9.400 | [Pierer](http://www.zeno.org/Pierer-1857/A/Solingen) |
| Soest | 1843 | 8.750 | [Wikipedia](https://de.wikipedia.org/wiki/Soest) |
| Kleve | um 1860 | 8.700 | [Pierer](http://www.zeno.org/Pierer-1857/A/Kleve+[2]) |
| Paderborn | 1837 | 7.895 | [Wikipedia](https://de.wikipedia.org/wiki/Paderborn) |
| Marburg | 1830 | 7.719 | [Wikipedia](https://de.wikipedia.org/wiki/Marburg) |
| Duisburg | 1831 | 7.005 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Duisburg) |
| Bielefeld | 1840 | 6.994 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Bielefeld) |
| Essen | 1837 | 5.784 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Essen) |
| Siegen | 1840 | 6.074 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Siegen) |
| Eschweiler | 1825 | 6.014 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Eschweiler) |
| Neuwied | 1835 | 5.653 | [Wikipedia](https://de.wikipedia.org/wiki/Neuwied) |
| Wetzlar | um 1860 | 5.200 | [Pierer](http://www.zeno.org/Pierer-1857/A/Wetzlar) |
| Hamm | 1840 | 5.151 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Hamm) |
| Bocholt | 1840 | 4.713 | [Wikipedia](https://de.wikipedia.org/wiki/Bocholt) |
| Hagen | 1840 | 4.566 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Hagen) |
| Arnsberg | 1835 | 3.711 | [Wikipedia](https://de.wikipedia.org/wiki/Arnsberg) |
| Lippstadt | 1840 | 3.982 | [Wikipedia](https://de.wikipedia.org/wiki/Lippstadt) |
| Bochum | 1840 | 3.859 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Bochum) |
| Brilon | 1844 | 3.584 | [Wikipedia](https://de.wikipedia.org/wiki/Brilon) |
| Lüdenscheid | 1840 | 3.577 | [Wikipedia](https://de.wikipedia.org/wiki/Lüdenscheid) |
| Recklinghausen | 1840 | 3.319 | [Wikipedia](https://de.wikipedia.org/wiki/Recklinghausen) |
| Warburg | 1837 | 3.255 | [Wikipedia](https://de.wikipedia.org/wiki/Warburg) |
| Mönchengladbach | 1840 | 2.775 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Mönchengladbach) |
| Moers | 1840 | 2.731 | [Wikipedia](https://de.wikipedia.org/wiki/Einwohnerentwicklung_von_Moers) |
| Gütersloh | 1837 | 2.729 | [Wikipedia](https://de.wikipedia.org/wiki/Gütersloh) |
| Dillenburg | 1834 | 2.544 | [Wikipedia](https://de.wikipedia.org/wiki/Dillenburg) |
| Olpe | um 1860 | 2.100 | [Pierer](http://www.zeno.org/Pierer-1857/A/Olpe) |

Barmen (1837: 27.611) liegt nur 4 Felder von Elberfeld entfernt. Beide sind im Spiel eine Stadt, „Elberfeld-Barmen“, mit 59.125 Einwohnern. Ebenfalls zu nah an anderen Städten liegen Neuss, Mülheim an der Ruhr, Witten, Remscheid und Siegburg, sie fehlen deshalb. Übrig bleiben mindestens 9 Felder Abstand, auf den Testkarten sind es 12. Kurze Strecken bringen wenig Geld, das Ruhrgebiet ist also für lange Fahrten nach außen interessant.

**Geschätzte Startwerte:** Wo die Zahl deutlich nach 1838 liegt, beginnt das Spiel mit weniger: Münster 20.000, Wesel 12.000, Düren 8.000, Dortmund, Solingen und Kleve je 7.000, Wetzlar 4.500, Olpe 1.800.

Einige Städte wachsen sehr ungleich: Essen hatte 1837 rund 5.800 Einwohner und [1910 rund 294.700](https://de.wikipedia.org/wiki/Liste_der_gr%C3%B6%C3%9Ften_deutschen_St%C3%A4dte). So schnell wächst im Spiel bisher keine Stadt. Das gehört zu Aufgabe 4.

## Betriebe

Jede Stadt hat ein bis zwei Betriebe. Das Spiel kennt nur acht Arten, deshalb steht etwa die Maschinenfabrik auch für Klingen, Draht und Knöpfe. Quelle ist jeweils der Artikel der Stadt oder ihrer Geschichte in der deutschen Wikipedia, sofern nichts anderes dasteht.

| Belegt | Was dort steht |
|---|---|
| Essen, Maschinenfabrik | Gussstahlfabrik Krupp seit 1811 |
| Bochum, Zeche | 1735 schon 25 Kohlenbergwerke im Amt Bochum |
| Eschweiler, Zeche | Eschweiler Bergwerks-Verein, 1838 erste preußische Bergbau-Aktiengesellschaft |
| Dortmund, Hütte | [Hermannshütte in Hörde](https://de.wikipedia.org/wiki/H%C3%B6rder_Bergwerks-_und_H%C3%BCtten-Verein), gegründet 1839 |
| Hagen, Hütte | Eisen- und Stahlverarbeitung, Kohlenbahn dafür seit 1828 |
| Neuwied, Hütte | Rasselstein seit 1738 |
| Siegen, Erzgrube und Hütte | [Siegerländer Erzrevier](https://de.wikipedia.org/wiki/Siegerland) |
| Dillenburg und Wetzlar, Erzgrube | [Lahn-Dill-Gebiet](https://de.wikipedia.org/wiki/Lahn-Dill-Gebiet) |
| Brilon und Olpe, Erzgrube | [Bergbau im Sauerland](https://de.wikipedia.org/wiki/Bergbau_im_Sauerland), Kreis Olpe |
| Kassel, Maschinenfabrik | Henschel seit 1810, Dampfmaschinen seit 1816 |
| Iserlohn, Lüdenscheid und Solingen, Maschinenfabrik | Draht und Nadeln um 1800, Metallknöpfe seit 1791, Klingen seit dem Mittelalter |
| Aachen, Krefeld, Bielefeld, Bocholt und Düren, Weberei | Tuch, Seide, Leinen, Baumwolle, 1812 elf Tuch- und Deckenfabriken |
| Soest und Warburg, Bauernhof | fruchtbare Börden |

**Spielwerte ohne Beleg für 1838:** alle Mühlen, alle Schäfereien und die Bauernhöfe von Münster, Wesel, Kleve, Lippstadt, Moers und Düren. Dazu die Webereien in Elberfeld-Barmen, Mönchengladbach und Gütersloh, für die ich keine passende Jahreszahl gefunden habe, und die Zeche in Dortmund und Essen sowie die Hütte in Eschweiler.

**Bewusst zu früh:** Recklinghausen förderte erst ab 1869 Kohle, Duisburg hatte seine erste Hütte 1851, Köln seine Maschinenfabrik 1847. Im Szenario können Betriebe auch später entstehen (siehe Ereignisse). Diese drei bleiben trotzdem von Anfang an, damit das freie Spiel genug Fracht hat.

## Loks

Zehn Bauarten stehen in `daten/spiel/loks.txt`. Tempo ist die Höchstgeschwindigkeit laut Quelle.

| Lok im Spiel | Im Angebot | km/h | Was die Quelle sagt | Geschätzt |
|---|---|---|---|---|
| Wupper | 1838 bis 1850 | 30 | 1A1 von Cockerill für die [Düsseldorf-Elberfelder Bahn](https://de.wikipedia.org/wiki/D%C3%BCsseldorf-Elberfelder_Eisenbahn-Gesellschaft), 1838 | Tempo, angelehnt an den [Adler](https://de.wikipedia.org/wiki/LEG_%E2%80%93_Adler_und_Pfeil) mit 24 bis 28 km/h im Betrieb |
| Borsig Beuth | 1844 bis 1862 | 42 | [Beuth](https://de.wikipedia.org/wiki/Beuth_%28Lokomotive%29) von 1844, die Bauart wurde 71 Mal gebaut | letztes Jahr |
| Crampton | 1853 bis 1869 | 112 | Die [Cöln-Mindener Bahn](https://de.wikipedia.org/wiki/C%C3%B6ln-Mindener_Eisenbahn-Gesellschaft) beschaffte bis 1869 70 Stück, Spitze 112 km/h | erstes Jahr, nach der [Pfalz](https://de.wikipedia.org/wiki/Pfalz_%28Lokomotive%29) von 1853 |
| Hartmann 1B | 1862 bis 1878 | 45 | 1B-Güterzuglok der [Cöln-Mindener Bahn](https://de.wikipedia.org/wiki/C%C3%B6ln-Mindener_Eisenbahn-Gesellschaft) von 1862 | Tempo und letztes Jahr |
| Borsig 1B | 1870 bis 1886 | 80 | 14 Schnellzugloks für die [Bergisch-Märkische Bahn](https://de.wikipedia.org/wiki/Lokomotiven_der_Bergisch-M%C3%A4rkischen_Eisenbahn-Gesellschaft), 1870, dort ohne Beleg | letztes Jahr |
| Preußische G 3 | 1877 bis 1896 | 45 | [G 3](https://de.wikipedia.org/wiki/Preu%C3%9Fische_G_3): 1877 bis 1896 | – |
| Preußische S 1 | 1885 bis 1898 | 90 | [S 1](https://de.wikipedia.org/wiki/Preu%C3%9Fische_S_1), Normalbauart: 1885 bis 1898 | – |
| Preußische S 3 | 1893 bis 1906 | 100 | [S 3](https://de.wikipedia.org/wiki/Preu%C3%9Fische_S_3): 1893 bis 1904 | letztes Jahr |
| Preußische G 8 | ab 1902 | 55 | [G 8](https://de.wikipedia.org/wiki/Preu%C3%9Fische_G_8): 1902 bis 1913 | – |
| Preußische P 8 | ab 1906 | 100 | [P 8](https://de.wikipedia.org/wiki/Preu%C3%9Fische_P_8): 1906 bis 1923 | – |

**Weggelassen:** „Achill“ (1842), weil weder Tempo noch Zuglast bekannt sind, und die G 7.1, die sich im Spiel kaum von der G 3 unterscheidet.

**Zugkraft, Preis, Unterhalt und Lebensdauer sind Spielwerte.** Ein voller Zug wiegt im Spiel höchstens 80 t, echte Zuglasten von 1.400 t hätten damit keine Wirkung. Zwei Eigenschaften sind aber echt: Die Crampton hatte wegen ihrer einzigen Treibachse [wenig Zugkraft](https://de.wikipedia.org/wiki/Dampflokomotive_%28Bauart%29), und Güterzugloks sind stark und langsam.

## Ereignisse

Sie stehen in `daten/karte/szenario.txt`. Die Zeitung vom 1. Januar berichtet meist über das Jahr davor.

| Zeitung | Ereignis | Quelle | Annahme |
|---|---|---|---|
| 1849 | Revolution | [1848 und 1849](https://de.wikipedia.org/wiki/Deutsche_Revolution_1848/1849) | Wirkung auf die Wirtschaft |
| 1855 | Hütte in Bochum | [Bochumer Verein](https://de.wikipedia.org/wiki/Bochumer_Verein), Aktiengesellschaft um 1854, Gussstahl schon ab 1844 | Jahr der Hütte |
| 1858 | Weltkrise | [Wirtschaftskrise von 1857](https://de.wikipedia.org/wiki/Wirtschaftskrise_von_1857) bis 1859 | – |
| 1861 | Eisenwerk in Düsseldorf | [Oberbilk](https://de.wikipedia.org/wiki/Oberbilk): Poensgen zieht 1860 dorthin | – |
| 1864 | Hütte in Essen | [Alfred Krupp](https://de.wikipedia.org/wiki/Alfred_Krupp), Massenstahl nach Bessemer | Jahr |
| 1868 | Maschinenfabrik in Bielefeld | [Dürkopp](https://de.wikipedia.org/wiki/D%C3%BCrkopp_Adler), gegründet im Oktober 1867 | – |
| 1871 | Deutsches Reich | [1. Januar 1871](https://de.wikipedia.org/wiki/Deutsches_Kaiserreich) | – |
| 1872 | Gründerjahre bis 1873 | [Gründerzeit](https://de.wikipedia.org/wiki/Gr%C3%BCnderzeit) | – |
| 1874 | Börsenkrach | [Gründerkrach](https://de.wikipedia.org/wiki/Gr%C3%BCnderkrach), Mai 1873 | Krise bis 1877 |
| 1880 | Preußen kauft Bahnen | [Preußische Staatseisenbahnen](https://de.wikipedia.org/wiki/Preu%C3%9Fische_Staatseisenbahnen), zum 1. Januar 1880 | Deine Bahn bleibt im Spiel privat |
| 1896 | Aufschwung | [Hochindustrialisierung](https://de.wikipedia.org/wiki/Hochindustrialisierung_in_Deutschland), ab 1895 | Ende 1899 |
| 1901 | Flaute bis 1902 | dieselbe | – |
| 1903 | Ausstellung in Düsseldorf | [1902](https://de.wikipedia.org/wiki/Industrie-_und_Gewerbeausstellung_D%C3%BCsseldorf) | ohne Wirkung |
| 1905 | Zeche in Moers | [Moers](https://de.wikipedia.org/wiki/Moers), Schacht ab 1900, Siedlung ab 1904 | Jahr der ersten Kohle |
| 1906 | Zeche in Hamm | [Zeche Radbod](https://de.wikipedia.org/wiki/Zeche_Radbod), erste Kohle November 1905 | – |
| 1908 | Rückschlag | [Hochindustrialisierung](https://de.wikipedia.org/wiki/Hochindustrialisierung_in_Deutschland), 1907 bis 1908 | – |

Die Stärke der Konjunktur in jedem Jahr ist ein Spielwert. Echte Vorbilder haben auch zwei Aufgaben: Düsseldorf–Elberfeld (1838 bis 1841) und Hagen–Siegen (1861). Punkte und Zielzahlen sind nach Probepartien gewählt.

## Geschichte im Handbuch

Kapitel 11 nennt zu jeder Aussage die Quelle, die Liste mit Adressen steht in `handbuch/quellen.typ`. Neben Wikipedia sind es ein Aufsatz von Juliane Czierpka (Bundeszentrale für politische Bildung), das Stadtarchiv Dortmund und Planet Wissen (WDR). Texte und Bilder wurden nicht übernommen.

Wo Quellen sich widersprechen oder ungenau sind:

- **Beginn Düsseldorf–Erkrath:** Je nach Zählung Oktober oder Dezember 1838, das Handbuch schreibt „Ende 1838“.
- **Bevölkerung des Ruhrgebiets um 1850:** 360.000 bis 375.000, das Handbuch nennt die mittlere Angabe des Stadtarchivs Dortmund, etwa 370.000.
- **Seilbetrieb bei Hochdahl und Übernahme durch Preußen 1880:** Am 26.12.2026 im Wortlaut der Artikel nachgelesen, die Angaben im Handbuch stimmen. Köln-Mindener Bahn: Der Artikel über die Staatseisenbahnen nennt den 1. Januar 1880, der über die Gesellschaft selbst für die Betriebsführung rückwirkend den 1. Januar 1879 (Gesetz vom 20. Dezember 1879). Das Handbuch bleibt bei 1880. Seilbetrieb: Das Gleis für die talwärts fahrende Lok war ein eigens gebautes drittes.
- Die Seiten von KuLaDig (LVR) zur Köln-Mindener und zur Düsseldorf-Elberfelder Bahn waren nicht erreichbar.

## Kacheln auf dem Atari ST

Gemessen in Hatari mit 68000 bei 8 MHz und 1 MB, ohne laufende Simulation. Das Ziel sind mindestens 10 Bilder je Sekunde.

| Verschiedene Kacheln im Bild | waagerecht | senkrecht | schräg, 7 Punkte je Bild |
|---|---|---|---|
| 24 | 12,4 | 14,3 | 12,5 |
| 48 | 11,0 | 14,3 | 10,2 |
| 96 | 9,0 | 14,3 | 8,3 |
| 116 | 8,3 | 14,3 | 7,9 |
| 188 | 6,4 | 14,3 | 6,1 |

- **Grenze:** höchstens 48 verschiedene Kacheln gleichzeitig im Bild. Jede weitere kostet knapp 0,5 ms. Wie viele es insgesamt gibt, ist nur eine Frage des Speichers: 192 Kacheln brauchen 74 KB von 100 KB für Grafik.
- **Ausweg, falls es mehr werden:** waagerecht in ganzen Feldern verschieben. Bei Schritten von 16 Punkten bleiben es auch mit 188 Kacheln 12,7 Bilder je Sekunde. Die Spezifikation sieht das in Abschnitt 14 vor.
- **Folge für die Grafik:** Übergänge zwischen Geländearten sparsam einsetzen. Gleise und Züge sind in der Messung nicht enthalten und brauchen eigene Zeit.
- Die Messung nutzte künstlich verteilte Testkacheln in einer Arbeitskopie. Mit der fertigen Grafik misst `./bauen.sh atari` erneut.

## Grenzen dieser Recherche

- Fast alle Zahlen stammen aus Wikipedia, die dort genannten Bücher habe ich nicht eingesehen. Lizenzpflichtig sind Texte und Bilder, einzelne Jahreszahlen und Messwerte nicht. Übernommen werden nur Zahlen.
- Acht Einwohnerzahlen und ein Teil der Betriebe sind geschätzt, siehe oben.
