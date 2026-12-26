#!/usr/bin/env python3
"""Erzeugt daten/karte/gelaende.txt und hoehen.txt aus Kartendaten und trägt die
Felder der Städte in daten/karte/staedte.txt ein.

Wird nur gebraucht, wenn die Karte neu entstehen soll. Der Build benutzt die
fertigen Textdateien, darin lässt sich die Karte auch von Hand ändern.

Aufruf im Projektordner: python3 werkzeuge/karte/rhein_ruhr.py Rohdaten

Im Ordner Rohdaten liegen, siehe docs/phase4-quellen.md:
  etopo/etopo.csv                      Höhen, Ausschnitt aus ETOPO 2022
  fluss_eu/ne_10m_rivers_europe.*      Flüsse, Natural Earth
  fluss_welt/ne_10m_rivers_lake_centerlines.*
"""
import heapq
import math
import struct
import sys

BREITE, HOEHE = 256, 192
WEST, NORD = 5.90, 52.06
KM_BREITE = 111.2  # Kilometer je Grad geografischer Breite
SUED = NORD - HOEHE / KM_BREITE
KM_LAENGE = 111.32 * math.cos(math.radians((NORD + SUED) / 2))

STUFE = 50         # Meter je Höhenstufe
RELIEF_HUEGEL = 150  # Höhenunterschied in Metern im Umkreis von 2 Feldern
RELIEF_BERG = 265
WALD_ANTEIL = 0.21

# Flüsse mit Namen aus den Daten. Der Rhein ist zwei Felder breit.
FLUESSE = {"Rhine": 2, "Ruhr": 1, "Lippe": 1, "Mosel": 1, "Weser": 1, "Fulda": 1, "Ems": 1}  # Die Fulda enthält die Eder
# Diese fehlen dort. Ihr Lauf folgt dem tiefsten Weg zwischen den Punkten.
TAELER = {
    "Wupper": [(51.10, 7.60), (51.20, 7.35), (51.262, 7.18), (51.245, 7.08), (51.13, 7.12),
               (51.07, 7.00), (51.045, 6.94)],
    "Sieg": [(50.93, 8.22), (50.885, 8.01), (50.79, 7.78), (50.775, 7.45), (50.785, 7.20),
             (50.772, 7.09)],
    "Lahn": [(50.90, 8.45), (50.88, 8.75), (50.81, 8.785), (50.66, 8.70), (50.565, 8.49),
             (50.48, 8.27), (50.39, 8.05), (50.345, 7.80)],
}


def feld(breite, laenge):
    return (laenge - WEST) * KM_LAENGE, (NORD - breite) * KM_BREITE


def hoehen_lesen(name):
    """Je Feld alle Messwerte, die darin liegen"""
    werte = [[] for _ in range(BREITE * HOEHE)]
    with open(name, encoding="ascii") as datei:
        next(datei), next(datei)
        for zeile in datei:
            b, l, z = map(float, zeile.split(","))
            x, y = feld(b, l)
            if 0 <= x < BREITE and 0 <= y < HOEHE:
                werte[int(y) * BREITE + int(x)].append(max(z, 0.0))
    return werte


def umgebung(i, weite):
    x, y = i % BREITE, i // BREITE
    for yy in range(max(0, y - weite), min(HOEHE, y + weite + 1)):
        for xx in range(max(0, x - weite), min(BREITE, x + weite + 1)):
            yield yy * BREITE + xx


def namen_lesen(name):
    daten = open(name, "rb").read()
    anzahl, kopf, laenge = struct.unpack("<IHH", daten[4:12])
    ort, spalte = 32, 1
    while daten[ort] != 13:
        if daten[ort:ort + 11].split(b"\0")[0] == b"name":
            von, bis = spalte, spalte + daten[ort + 16]
        spalte += daten[ort + 16]
        ort += 32
    for i in range(anzahl):
        satz = daten[kopf + i * laenge:kopf + (i + 1) * laenge]
        yield satz[von:bis].decode("utf-8", "replace").strip("\0 ")


def linien_lesen(name):
    daten = open(name, "rb").read()
    ort = 100
    while ort < len(daten):
        laenge = struct.unpack(">i", daten[ort + 4:ort + 8])[0] * 2
        satz = daten[ort + 8:ort + 8 + laenge]
        ort += 8 + laenge
        if struct.unpack("<i", satz[:4])[0] == 0:
            yield []
            continue
        teile, punkte = struct.unpack("<ii", satz[36:44])
        grenzen = list(struct.unpack("<%di" % teile, satz[44:44 + 4 * teile])) + [punkte]
        xy = struct.unpack("<%dd" % (2 * punkte), satz[44 + 4 * teile:44 + 4 * teile + 16 * punkte])
        yield [[(xy[2 * i + 1], xy[2 * i]) for i in range(grenzen[k], grenzen[k + 1])]
               for k in range(teile)]


def linie(felder, a, b):
    """Zusammenhängend ohne schräge Schritte, sonst führen Gleise hindurch"""
    schritte = max(1, int(8 * max(abs(a[0] - b[0]), abs(a[1] - b[1]))))
    vorher = None
    for i in range(schritte + 1):
        x = math.floor(a[0] + (b[0] - a[0]) * i / schritte)
        y = math.floor(a[1] + (b[1] - a[1]) * i / schritte)
        if vorher and vorher[0] != x and vorher[1] != y:
            felder.add((x, vorher[1]))
        felder.add((x, y))
        vorher = (x, y)


def talweg(tief, a, b):
    start, ziel = tuple(map(int, a)), tuple(map(int, b))
    warten, kosten, davor = [(0, start)], {start: 0}, {}
    while warten:
        k, (x, y) = heapq.heappop(warten)
        if (x, y) == ziel:
            break
        for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)):
            n = (x + dx, y + dy)
            if 0 <= n[0] < BREITE and 0 <= n[1] < HOEHE:
                neu = k + 1 + (tief[n[1] * BREITE + n[0]] / 25) ** 2
                if neu < kosten.get(n, 1e18):
                    kosten[n], davor[n] = neu, (x, y)
                    heapq.heappush(warten, (neu, n))
    weg = {ziel}
    while ziel != start:
        ziel = davor[ziel]
        weg.add(ziel)
    return weg


def rauschen(x, y):
    """Fester Zufallswert je Gitterpunkt, 0 bis 1"""
    n = (x * 374761393 + y * 668265263) & 0xFFFFFFFF
    n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFF) / 65535


def flecken(x, y, weite):
    gx, gy, u, v = x // weite, y // weite, x % weite / weite, y % weite / weite
    oben = rauschen(gx, gy) * (1 - u) + rauschen(gx + 1, gy) * u
    unten = rauschen(gx, gy + 1) * (1 - u) + rauschen(gx + 1, gy + 1) * u
    return oben * (1 - v) + unten * v


def main(roh):
    messung = hoehen_lesen(roh + "/etopo/etopo.csv")
    felder = range(BREITE * HOEHE)
    # Züge fahren im Tal: Von den Messwerten eines Feldes zählt ein niedriger
    tief = [sorted(m)[len(m) // 4] for m in messung]
    glatt = tief
    for _ in range(3):
        glatt = [sum(glatt[n] for n in u) / len(u) for u in (list(umgebung(i, 1)) for i in felder)]
    stufe = [min(15, int(h / STUFE)) for h in glatt]
    relief = []
    for i in felder:
        u = list(umgebung(i, 2))
        relief.append(max(max(messung[n]) for n in u) - min(min(messung[n]) for n in u))

    fluss = set()
    for name in ("fluss_eu/ne_10m_rivers_europe", "fluss_welt/ne_10m_rivers_lake_centerlines"):
        pfad = roh + "/" + name
        for fname, teile in zip(namen_lesen(pfad + ".dbf"), linien_lesen(pfad + ".shp")):
            for teil in teile if fname in FLUESSE else []:
                eigene = set()
                punkte = [feld(*p) for p in teil]
                for a, b in zip(punkte, punkte[1:]):
                    if any(-5 <= p[0] < BREITE + 5 and -5 <= p[1] < HOEHE + 5 for p in (a, b)):
                        linie(eigene, a, b)
                if FLUESSE[fname] == 2:
                    eigene |= {(x + 1, y) for x, y in eigene}
                fluss |= eigene
    for punkte in TAELER.values():
        punkte = [feld(*p) for p in punkte]
        for a, b in zip(punkte, punkte[1:]):
            fluss |= talweg(tief, a, b)

    # Wald: vor allem im Bergland, dazu Flecken in der Ebene
    wert = []
    for i in felder:
        x, y = i % BREITE, i // BREITE
        wert.append(0.65 * flecken(x, y, 14) + 0.35 * flecken(x + 7, y + 3, 5)
                    + min(relief[i], 200) / 420)
    frei = sorted((wert[i] for i in felder if relief[i] < RELIEF_HUEGEL), reverse=True)
    grenze = frei[min(len(frei) - 1, int(WALD_ANTEIL * BREITE * HOEHE))]

    art = []
    for i in felder:
        if (i % BREITE, i // BREITE) in fluss:
            art.append("~")
        elif relief[i] >= RELIEF_BERG:
            art.append("B")
        elif relief[i] >= RELIEF_HUEGEL:
            art.append("h")
        else:
            art.append("w" if wert[i] > grenze else ".")

    # Städte auf das nächste Feld ohne Fluss
    zeilen = open("daten/karte/staedte.txt", encoding="utf-8").read().split("\n")
    for nr, zeile in enumerate(zeilen):
        t = zeile.split()
        if not t or t[0].startswith("#"):
            continue
        x, y = feld(float(t[1]), float(t[2]))
        i = min((n for n in umgebung(int(y) * BREITE + int(x), 2) if art[n] not in "~S"),
                key=lambda n: (n % BREITE + 0.5 - x) ** 2 + (n // BREITE + 0.5 - y) ** 2)
        art[i] = "S"
        zeilen[nr] = "%-18s %-7s %-7s %-4d %-4d %-10s %s" % (t[0], t[1], t[2], i % BREITE,
                                                          i // BREITE, t[5], t[6])
    open("daten/karte/staedte.txt", "w", encoding="utf-8").write("\n".join(zeilen))

    kopf = ("# Karte von Rhein und Ruhr, %s. Eine Zeile je Reihe von Norden nach Süden,\n"
            "# ein Zeichen je Feld von Westen nach Osten. 256 x 192 Felder, 1 Feld = 1 km.\n%s\n")
    with open("daten/karte/gelaende.txt", "w", encoding="utf-8") as datei:
        datei.write(kopf % ("Gelände", "# . Ebene, w Wald, h Hügel, B Berg, ~ Fluss, S Stadt"))
        for y in range(HOEHE):
            datei.write("".join(art[y * BREITE:(y + 1) * BREITE]) + "\n")
    with open("daten/karte/hoehen.txt", "w", encoding="utf-8") as datei:
        datei.write(kopf % ("Höhen", "# 0 bis 9, dann a bis f. Jede Stufe sind %d Meter" % STUFE))
        for y in range(HOEHE):
            datei.write("".join("%x" % s for s in stufe[y * BREITE:(y + 1) * BREITE]) + "\n")

    n = BREITE * HOEHE / 100
    print("Gelände in %:", {z: round(art.count(z) / n, 1) for z in ".whB~S"})
    print("Höhen in %:", [round(stufe.count(s) / n) for s in range(16)])
    sprung = [abs(stufe[i] - stufe[i + 1]) for i in felder if i % BREITE < BREITE - 1]
    print("Sprung je Feld in %:", [round(100 * sprung.count(s) / len(sprung), 1) for s in range(5)])


if __name__ == "__main__":
    main(sys.argv[1])
