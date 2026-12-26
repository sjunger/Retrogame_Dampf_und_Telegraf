#!/usr/bin/env python3
"""Stilprobe für Phase 4, Aufgabe 5: derselbe Kartenausschnitt in drei Entwürfen.

Aufruf im Projektordner:  python3 werkzeuge/stilprobe/stilprobe.py [Zielordner]

Gelände, Flüsse und Städte kommen aus daten/karte, die Schrift aus daten/schrift.
Gleise, Zug und Stadtgröße sind für das Bild gestellt. Alles ist hier gezeichnet,
es gibt keine fremden Vorlagen. Braucht nur Python.
"""
import math
import struct
import sys
import zlib

BREITE, HOEHE, FELD, LEISTE = 640, 360, 16, 12
X0, Y0, SPALTEN, REIHEN = 74, 58, 40, 21


# --- Daten des Spiels ---

def karte_lesen(datei):
    with open(f"daten/karte/{datei}.txt", encoding="utf-8") as f:
        return [z.rstrip("\n") for z in f if z.strip() and not z.startswith("#")]


def schrift_lesen():
    schrift, namen, zeilen = {}, [], []
    with open("daten/schrift/schrift.txt", encoding="utf-8") as f:
        for z in list(f) + ["zeichen"]:
            t = z.split()
            if t and t[0] == "zeichen" and not z.startswith("#"):
                for i, n in enumerate(namen):
                    schrift[n] = [r[i] for r in zeilen]
                namen = [chr(int(n[2:], 16)) if n.startswith("U+") else n for n in t[1:]]
                zeilen = []
            elif t and namen and len(zeilen) < 9:
                zeilen.append(t)
    return schrift


KARTE = karte_lesen("gelaende")
HOEHEN = karte_lesen("hoehen")
SCHRIFT = schrift_lesen()


def art(x, y):
    if 0 <= y < len(KARTE) and 0 <= x < len(KARTE[0]):
        a = KARTE[y][x]
        return "." if a == "S" else a
    return "."


def wurf(*n):
    """Immer derselbe Zufall, 0 bis 1"""
    return (zlib.crc32(repr(n).encode()) & 0xFFFF) / 65536


# --- Bild ---

class Bild:
    def __init__(self, farbe):
        self.p = [[farbe] * BREITE for _ in range(HOEHE)]

    def punkt(self, x, y, f):
        x, y = int(x), int(y)
        if f is not None and 0 <= x < BREITE and 0 <= y < HOEHE:
            self.p[y][x] = f

    def kasten(self, x, y, b, h, f):
        for j in range(int(h)):
            for i in range(int(b)):
                self.punkt(x + i, y + j, f)

    def rahmen(self, x, y, b, h, f):
        self.kasten(x, y, b, 1, f)
        self.kasten(x, y + h - 1, b, 1, f)
        self.kasten(x, y, 1, h, f)
        self.kasten(x + b - 1, y, 1, h, f)

    def linie(self, x, y, u, v, f):
        n = int(max(abs(u - x), abs(v - y), 1))
        for i in range(n + 1):
            self.punkt(round(x + (u - x) * i / n), round(y + (v - y) * i / n), f)

    def scheibe(self, x, y, r, f):
        for j in range(-int(r) - 1, int(r) + 2):
            for i in range(-int(r) - 1, int(r) + 2):
                if i * i + j * j <= r * r + r * 0.6:
                    self.punkt(x + i, y + j, f)

    def muster(self, x, y, zeilen, farben):
        for j, z in enumerate(zeilen):
            for i, c in enumerate(z):
                self.punkt(x + i, y + j, farben.get(c))

    def text(self, x, y, t, f, hof=None):
        if hof:
            for i in (-1, 0, 1):
                for j in (-1, 0, 1):
                    self.text(x + i, y + j, t, hof)
        for c in t:
            z = SCHRIFT.get(c, SCHRIFT["?"])
            for j, r in enumerate(z):
                for i, q in enumerate(r):
                    if q == "#":
                        self.punkt(x + i, y + j, f)
            x += len(z[0]) + 1

    def schreiben(self, name, mal=2):
        roh = b""
        for z in self.p:
            r = b"\0" + b"".join(bytes(f) * mal for f in z)
            roh += r * mal

        def block(t, d):
            return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))

        with open(name, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n"
                    + block(b"IHDR", struct.pack(">IIBBBBB", len(self.p[0]) * mal, len(self.p) * mal, 8, 2, 0, 0, 0))
                    + block(b"IDAT", zlib.compress(roh, 9)) + block(b"IEND", b""))

    def farben(self):
        return len({f for z in self.p for f in z})


def textbreite(t):
    return sum(len(SCHRIFT.get(c, SCHRIFT["?"])[0]) + 1 for c in t) - 1


def ort(x, y):
    """Mitte eines Felds im Bild"""
    return (x - X0) * FELD + 8, (y - Y0) * FELD + 8 + LEISTE


def felder(rand=1):
    for y in range(Y0 - rand, Y0 + REIHEN + rand):
        for x in range(X0 - rand, X0 + SPALTEN + rand):
            yield x, y


# --- Weiche Linien für Flüsse und Gleise ---

def bogen(a, m, b, schritte=14):
    for i in range(schritte + 1):
        t = i / schritte
        yield tuple(a[k] * (1 - t) ** 2 + 2 * m[k] * t * (1 - t) + b[k] * t * t for k in (0, 1))


def fluss_punkte():
    """Mittellinie: in jedem Feld ein Bogen von Kante zu Kante"""
    punkte = []
    for x, y in felder(2):
        if art(x, y) != "~":
            continue
        nachbarn = [(dx, dy) for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)) if art(x + dx, y + dy) == "~"]
        for dx, dy in ((1, -1), (1, 1), (-1, 1), (-1, -1)):
            if art(x + dx, y + dy) == "~" and art(x + dx, y) != "~" and art(x, y + dy) != "~":
                nachbarn.append((dx, dy))
        m = ort(x, y)
        enden = [(m[0] + 8 * dx, m[1] + 8 * dy) for dx, dy in nachbarn]
        if len(enden) == 2:
            punkte += bogen(enden[0], m, enden[1])
        else:
            for e in enden:
                punkte += bogen(m, ((m[0] + e[0]) / 2, (m[1] + e[1]) / 2), e)
        # Vier Flussfelder im Quadrat: kein Kringel, sondern eine breite Stelle
        if all(art(x + i, y + j) == "~" for i in (0, 1) for j in (0, 1)):
            punkte += [(m[0] + i, m[1] + j) for i in range(0, 17, 2) for j in range(0, 17, 2)]
    return punkte


def fluss_abstand():
    """Abstand zur Mittellinie für alle Punkte in der Nähe"""
    weit = {}
    for px, py in fluss_punkte():
        for j in range(-8, 9):
            for i in range(-8, 9):
                q = (int(px) + i, int(py) + j)
                d = math.hypot(q[0] - px, q[1] - py)
                if d < weit.get(q, 99):
                    weit[q] = d
    return weit


def strecke(*ecken):
    f = [ecken[0]]
    for e in ecken[1:]:
        while f[-1] != e:
            x, y = f[-1]
            f.append((x + (e[0] > x) - (e[0] < x), y + (e[1] > y) - (e[1] < y)))
    return f


def gleisweg(f):
    """Punkte im Abstand von einem halben Bildpunkt, mit Richtung"""
    roh = [ort(*f[0])]
    for i in range(1, len(f) - 1):
        a, m, b = ort(*f[i - 1]), ort(*f[i]), ort(*f[i + 1])
        roh += bogen(((a[0] + m[0]) / 2, (a[1] + m[1]) / 2), m, ((b[0] + m[0]) / 2, (b[1] + m[1]) / 2))
    roh.append(ort(*f[-1]))
    weg, rest = [], 0.0
    for a, b in zip(roh, roh[1:]):
        n = math.hypot(b[0] - a[0], b[1] - a[1])
        if n == 0:
            continue
        r = ((b[0] - a[0]) / n, (b[1] - a[1]) / n)
        while rest < n:
            weg.append((a[0] + r[0] * rest, a[1] + r[1] * rest, r[0], r[1]))
            rest += 0.5
        rest -= n
    return weg


ESSEN, BOCHUM, DORTMUND, HAGEN = (77, 66), (91, 64), (109, 60), (109, 77)
STRECKEN = [strecke(ESSEN, (89, 66), BOCHUM), strecke(BOCHUM, (105, 64), DORTMUND),
            strecke(BOCHUM, (97, 64), (108, 75), (109, 76), HAGEN)]
WEGE = [gleisweg(s) for s in STRECKEN]
ZUG_WEG, ZUG_ORT = 1, 188  # Strecke und Abstand der Lokspitze vom Anfang in Punkten
FLUSS = fluss_abstand()


def fahrzeug(b, weg, vorn, laenge, zeilen, farben):
    """Ein Muster von oben, Spitze rechts, liegt auf dem Gleis"""
    mitte = weg[max(0, min(len(weg) - 1, int((vorn - laenge / 2) * 2)))]
    hoehe = len(zeilen)
    for j in range(-9, 10):
        for i in range(-9, 10):
            px, py = int(mitte[0]) + i, int(mitte[1]) + j
            dx, dy = px - mitte[0] + 0.01, py - mitte[1] + 0.01
            u = dx * mitte[2] + dy * mitte[3] + len(zeilen[0]) / 2
            v = -dx * mitte[3] + dy * mitte[2] + hoehe / 2
            if 0 <= u < len(zeilen[0]) and 0 <= v < hoehe:
                b.punkt(px, py, farben.get(zeilen[int(v)][int(u)]))


def bruecken():
    """Anfang und Ende jeder Brücke als Nummern im Weg"""
    for weg in WEGE:
        an = None
        for i, p in enumerate(weg):
            nass = FLUSS.get((int(p[0]), int(p[1])), 99) < 6
            if nass and an is None:
                an = i
            if not nass and an is not None:
                yield weg, max(0, an - 4), min(len(weg) - 1, i + 4)
                an = None


# --- Lok von der Seite, für das Fenster. Angelehnt an die Bauart der Beuth:
#     eine große Treibachse zwischen zwei kleinen, hoher Schornstein ---

def lok_seite(x, y):
    """Teile als (Art, Name, Maße). Höhe 46, Breite 118, Fahrt nach links"""
    return [
        ("kasten", "rahmen", x + 6, y + 31, 66, 3), ("kasten", "kessel", x + 14, y + 15, 44, 13),
        ("kasten", "rauchkammer", x + 8, y + 14, 8, 15), ("kasten", "feuerbuechse", x + 56, y + 10, 13, 21),
        ("kasten", "schornstein", x + 10, y + 1, 4, 13), ("kasten", "kranz", x + 8, y, 8, 2),
        ("kasten", "dom", x + 33, y + 8, 7, 7), ("kasten", "domkappe", x + 34, y + 6, 5, 2),
        ("kasten", "zylinder", x + 11, y + 30, 12, 6), ("kasten", "puffer", x + 1, y + 30, 5, 3),
        ("kasten", "tender", x + 78, y + 16, 34, 14), ("kasten", "kohle", x + 81, y + 13, 27, 3),
        ("kasten", "rahmen", x + 76, y + 30, 38, 3), ("rad", "rad", x + 17, y + 39, 5),
        ("rad", "rad", x + 63, y + 39, 5), ("rad", "treibrad", x + 40, y + 34, 10),
        ("rad", "rad", x + 85, y + 39, 5), ("rad", "rad", x + 104, y + 39, 5),
        ("stange", "stange", x + 22, y + 33, x + 40, y + 34),
    ]


def rad(b, x, y, r, aussen, innen, speiche):
    b.scheibe(x, y, r, aussen)
    b.scheibe(x, y, r - 2, innen)
    for k in range(4):
        w = math.pi * k / 4
        b.linie(round(x - (r - 2) * math.cos(w)), round(y - (r - 2) * math.sin(w)),
                round(x + (r - 2) * math.cos(w)), round(y + (r - 2) * math.sin(w)), speiche)
    b.scheibe(x, y, 1, aussen)


# --- Entwurf A: Landkarte ---

class Landkarte:
    name, titel = "a-landkarte", "Landkarte"
    PAPIER, PAPIER2, PAPIER3 = (238, 226, 198), (230, 216, 184), (246, 237, 214)
    TINTE, BRAUN, BRAUN2 = (58, 44, 38), (150, 112, 74), (190, 158, 116)
    WALD, WALD2, WALD3 = (198, 208, 158), (120, 142, 92), (84, 108, 70)
    WASSER, WASSER2, UFER = (168, 202, 210), (128, 172, 190), (70, 104, 124)
    ROT, ROT2, ROSA, WEISS = (178, 48, 36), (122, 30, 28), (224, 150, 128), (252, 248, 236)
    BERG = (112, 84, 62)

    def gelaende(self, b):
        for y in range(LEISTE, HOEHE - LEISTE):
            for x in range(BREITE):
                z = wurf("p", x % 32, y % 32)
                b.p[y][x] = self.PAPIER2 if z < 0.03 else self.PAPIER3 if z > 0.97 else self.PAPIER
        # Wald als zarte Farbfläche mit weichem Rand
        for y in range(LEISTE, HOEHE - LEISTE):
            for x in range(BREITE):
                if anteil(x, y, "w") > 0.5:
                    b.p[y][x] = self.WALD
                    if anteil(x, y, "w") < 0.56 and (x + y) % 3 == 0:
                        b.p[y][x] = self.WALD2
                elif anteil(x, y, "hB") > 0.5 and wurf("h", x % 32, y % 32) < 0.10:
                    b.p[y][x] = self.PAPIER2
        # Höhenlinien, alle 50 Meter
        for y in range(LEISTE, HOEHE - LEISTE):
            for x in range(BREITE):
                h = math.floor(hoehe(x, y) + 0.5)
                if h != math.floor(hoehe(x + 1, y) + 0.5) or h != math.floor(hoehe(x, y + 1) + 0.5):
                    b.p[y][x] = self.WALD2 if b.p[y][x] in (self.WALD, self.WALD2) else self.BRAUN2
        for x, y in felder():
            m, a = ort(x, y), art(x, y)
            if a == "h" and (x + 2 * y) % 4 == 0:
                self.schraffen(b, m[0], m[1], 9, 6, self.BRAUN, self.BRAUN2)
            elif a == "B" and (x + y) % 2 == 0:
                self.schraffen(b, m[0], m[1], 10, 9, self.BERG, self.BRAUN)
            elif a == "w":
                for k in range(3):
                    tx = m[0] - 7 + (5 * k + int(9 * wurf("t", x % 8, y % 8, k)) + 7 * (y % 2)) % 16
                    ty = m[1] - 7 + 5 * k + int(3 * wurf("s", x % 8, y % 8, k))
                    if FLUSS.get((tx, ty), 99) > 8:
                        b.muster(tx - 1, ty - 1, [".oo.", "o  x", "o  x", ".xx.", ".xx."],
                                 {"o": self.WALD2, "x": self.WALD3, " ": self.WALD})
                        b.linie(tx, ty + 4, tx + 4, ty + 4, self.WALD2)

    def schraffen(self, b, x, y, halb, lang, f, g):
        """Bergstriche: vom Kamm nach beiden Seiten, im Schatten dichter"""
        for i in range(-halb, halb + 1, 2):
            t = i / halb
            oben = y + round(4 * t * t) - lang // 2
            b.linie(x + i, oben, x + i + round(4 * t), oben + lang - round(abs(t) * 2) - 1, f if i >= 0 else g)
            if i > halb // 3:
                b.punkt(x + i + 1, oben + 1, f)
                b.punkt(x + i + 2, oben + 3, f)

    def fluss(self, b):
        for (x, y), d in FLUSS.items():
            if LEISTE <= y < HOEHE - LEISTE:
                if d < 4.2:
                    b.punkt(x, y, self.WASSER2 if 1.7 < d < 2.4 else self.WASSER)
                elif d < 5.2:
                    b.punkt(x, y, self.UFER)

    def gleise(self, b):
        for weg, an, aus in bruecken():
            for i in range(an, aus):
                x, y, u, v = weg[i]
                for q in (-4, 4):
                    b.punkt(round(x - v * q), round(y + u * q), self.TINTE)
        for weg in WEGE:
            for x, y, u, v in weg:
                for q in (-1.5, -0.5, 0.5, 1.5):
                    b.punkt(round(x - v * q), round(y + u * q), self.TINTE)
            for i, (x, y, u, v) in enumerate(weg):
                if i % 20 < 10:
                    for q in (-0.5, 0.5):
                        b.punkt(round(x - v * q), round(y + u * q), self.WEISS)

    def mast(self, b, x, y):
        b.linie(x, y - 5, x, y, self.BERG)
        b.linie(x - 1, y - 4, x + 1, y - 4, self.BERG)

    draht = BRAUN2

    def haus(self, b, x, y, n):
        breit, hoch = 4 + n % 3, 3 + (n // 2) % 3
        b.kasten(x, y, breit + 2, hoch + 2, self.TINTE)
        b.kasten(x + 1, y + 1, breit, hoch, self.ROT if n % 4 else self.ROSA)

    def kirche(self, b, x, y):
        b.scheibe(x + 3, y + 5, 3, self.TINTE)
        b.scheibe(x + 3, y + 5, 2, self.WEISS)
        b.linie(x + 3, y - 3, x + 3, y + 2, self.TINTE)
        b.linie(x + 1, y - 1, x + 5, y - 1, self.TINTE)

    def werk(self, b, x, y):
        b.kasten(x, y + 4, 13, 7, self.TINTE)
        b.kasten(x + 1, y + 5, 11, 5, self.PAPIER2)
        for i in range(0, 11, 2):
            b.linie(x + 1 + i, y + 5, x + 1 + i, y + 9, self.BRAUN)
        b.linie(x + 10, y - 3, x + 10, y + 4, self.TINTE)

    def zeche(self, b, x, y):
        # Schlägel und Eisen, das Zeichen für Bergbau auf Karten
        b.linie(x, y, x + 8, y + 8, self.TINTE)
        b.linie(x + 8, y, x, y + 8, self.TINTE)
        b.linie(x - 1, y + 2, x + 2, y - 1, self.TINTE)
        b.linie(x + 6, y - 1, x + 9, y + 2, self.TINTE)

    def bahnhof(self, b, x, y):
        b.kasten(x - 6, y - 4, 13, 8, self.TINTE)
        b.kasten(x - 5, y - 3, 11, 6, self.WEISS)
        b.kasten(x - 5, y - 3, 11, 2, self.ROT)

    def zug(self, b):
        f = {"#": self.TINTE, "r": self.ROT, "m": self.BRAUN, "g": self.PAPIER3, "k": self.TINTE}
        zug_malen(b, ["###########.", "#rrrrrrrrrr#", "#rrrrrrr##r#", "#rrrrrrr##r#", "#rrrrrrrrrr#", "###########."],
                  ["############", "#mmmmmmmmmm#", "#mmmmmmmmmm#", "#mmmmmmmmmm#", "#mmmmmmmmmm#", "############"],
                  ["############", "#gggggggggg#", "#gggggggggg#", "#gggggggggg#", "#gggggggggg#", "############"], f)

    def rauch(self, b, x, y, r, i):
        for k in range(0, 360, 30):
            if (k // 30 + i) % 4:
                b.punkt(x + r * math.cos(math.radians(k)), y + r * math.sin(math.radians(k)), self.BRAUN)

    def schild(self, b, x, y, t):
        b.text(x, y, t, self.TINTE, self.PAPIER3)

    def leiste(self, b, y):
        b.kasten(0, y, BREITE, LEISTE, self.PAPIER3)
        b.kasten(0, y + (LEISTE - 1 if y == 0 else 0), BREITE, 1, self.TINTE)
        b.kasten(0, y + (LEISTE - 3 if y == 0 else 2), BREITE, 1, self.BRAUN2)

    def fenster(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.PAPIER3)
        b.rahmen(x, y, br, h, self.TINTE)
        b.rahmen(x + 2, y + 2, br - 4, h - 4, self.BRAUN)
        b.kasten(x + 3, y + 15, br - 6, 1, self.BRAUN)

    titelfarbe, textfarbe, blass, knopftext, leistentext = TINTE, TINTE, BRAUN, TINTE, TINTE

    def knopf(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.WEISS)
        b.rahmen(x, y, br, h, self.TINTE)

    def lokbild(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.WEISS)
        b.rahmen(x, y, br, h, self.BRAUN)
        for i in range(x + 6, x + br - 6):
            b.punkt(i, y + h - 7, self.TINTE)
            if i % 5 == 0:
                b.linie(i, y + h - 6, i - 2, y + h - 4, self.BRAUN)
        # Kupferstich: Umriss und Schraffur
        for t in lok_seite(x + (br - 116) // 2, y + h - 52):
            if t[0] == "kasten":
                _, n, px, py, pb, ph = t
                b.kasten(px, py, pb, ph, self.WEISS)
                for j in range(ph):
                    dicht = j / max(1, ph - 1)
                    for i in range(pb):
                        dunkel = n in ("schornstein", "rauchkammer", "kohle", "rahmen", "puffer")
                        if (dunkel and (i + j) % 3) or (dicht > 0.65 and (i + j) % 2 == 0) \
                                or (dicht > 0.3 and j % 2 == 0 and i % 4):
                            b.punkt(px + i, py + j, self.TINTE if dunkel or dicht > 0.65 else self.BRAUN)
                b.rahmen(px, py, pb, ph, self.TINTE)
            elif t[0] == "rad":
                rad(b, t[2], t[3], t[4], self.TINTE, self.WEISS, self.BRAUN)
            else:
                b.linie(*t[2:], self.TINTE)


# --- Entwurf B: Modellbahn ---

class Modellbahn:
    name, titel = "b-modellbahn", "Modellbahn"
    WIESE, WIESE2, WIESE3 = (124, 158, 78), (108, 142, 66), (146, 176, 94)
    BODEN = (84, 112, 56)
    LAUB = [(30, 62, 40), (48, 88, 48), (74, 116, 56), (112, 150, 74)]
    TANNE = [(22, 48, 42), (34, 72, 54), (56, 98, 66), (84, 126, 82)]
    SAND, WASSER, WASSER2, WASSER3 = (196, 176, 122), (52, 98, 142), (74, 126, 168), (144, 188, 212)
    TIEF = (38, 76, 118)
    HANG = [(92, 100, 54), (118, 120, 62), (142, 140, 76), (170, 164, 96), (196, 188, 124)]
    FELS = [(74, 68, 70), (104, 96, 94), (138, 130, 122), (172, 164, 152), (206, 200, 186)]
    SCHATTEN = (70, 98, 50)
    SCHWARZ, DUNKEL, WEISS = (24, 20, 24), (62, 50, 48), (244, 240, 228)
    ROT, ROT2, ROT3 = (186, 62, 42), (136, 40, 34), (214, 102, 70)
    PUTZ, PUTZ2, ZIEGEL, ZIEGEL2 = (232, 218, 184), (190, 170, 136), (160, 84, 62), (116, 58, 48)
    SCHIEFER, SCHIEFER2 = (108, 112, 126), (74, 78, 94)
    SCHOTTER, SCHOTTER2, SCHWELLE, STAHL = (166, 154, 136), (132, 120, 106), (92, 66, 48), (208, 212, 216)
    MESSING, HOLZ, HOLZ2 = (222, 178, 74), (150, 106, 62), (112, 76, 46)

    BUSCH = [".233.", "23321", "22211", ".110."]
    BAUM = ["..233..", ".23332.", "2333221", "2322211", "1222110", ".11100.", "...h..."]
    NADEL = ["...3...", "..32...", "..321..", ".3221..", ".32211.", ".22110.", "3222110", "2211100", "...h..."]

    def gelaende(self, b):
        for y in range(LEISTE, HOEHE - LEISTE):
            for x in range(BREITE):
                z = wurf("g", x % 64, y % 64)
                f = self.WIESE2 if z < 0.07 else self.WIESE3 if z > 0.95 else self.WIESE
                w = anteil(x, y, "w")
                if w > 0.5 or (w > 0.42 and (x + y) % 2):
                    f = self.BODEN
                elif anteil(x, y, "hB") > 0.5:
                    f = self.HANG[2] if z < 0.5 else self.HANG[1]
                elif anteil(x, y, "hB") > 0.42 and (x + y) % 2:
                    f = self.HANG[2]
                b.p[y][x] = f
        # Halme und Blumen
        for x, y in felder():
            m = ort(x, y)
            if art(x, y) == ".":
                for k in range(2):
                    gx = m[0] - 7 + int(13 * wurf("a", x % 4, y % 4, k))
                    gy = m[1] - 7 + int(13 * wurf("b", x % 4, y % 4, k))
                    b.muster(gx, gy, ["x.x", ".x."], {"x": self.WIESE2})
        dinge = []
        for x, y in felder():
            m, a = ort(x, y), art(x, y)
            if a == "w":
                for k in range(5):
                    tx = m[0] - 8 + (k * 7 + int(5 * wurf("u", x % 4, y % 4, k))) % 16
                    ty = m[1] - 7 + int(15 * wurf("v", x % 4, y % 4, k))
                    dinge.append((ty, tx, "nadel" if wurf("n", x % 4, y % 4, k) < 0.4 else "baum"))
            elif a == "h":
                dinge.append((m[1] + 5, m[0] + int(5 * wurf("h", x % 4, y % 4)) - 2, "huegel"))
                if wurf("hb", x % 8, y % 4) < 0.3:
                    dinge.append((m[1] + 7, m[0] - 6, "busch"))
            elif a == "B":
                dinge.append((m[1] + 7, m[0] + int(4 * wurf("m", x % 4, y % 4)) - 2, "berg"))
        for y, x, was in sorted(dinge):
            if FLUSS.get((x, y), 99) < 7 and was in ("baum", "nadel", "busch"):
                continue
            if was == "huegel":
                self.kuppe(b, x, y, 9, 8, self.HANG)
            elif was == "berg":
                self.gipfel(b, x, y, 9 + (x // 16) % 2, 14)
            else:
                z, f = {"baum": (self.BAUM, self.LAUB), "nadel": (self.NADEL, self.TANNE),
                        "busch": (self.BUSCH, self.LAUB)}[was]
                for i in range(6):
                    b.punkt(x + i, y + 1, self.LAUB[0])
                b.muster(x - 3, y - len(z) + 1, z, {**{str(i): f[i] for i in range(4)}, "h": self.HOLZ2})

    def kuppe(self, b, x, y, halb, hoch, f):
        """Halbkugel im Licht von links oben, gerastert"""
        for j in range(hoch):
            v = (hoch - j) / hoch
            w = halb * math.sqrt(max(0, 1 - v * v))
            for i in range(-int(w), int(w) + 1):
                licht = 2.4 - 2.6 * i / halb + 1.3 * v - 0.5
                stufe = int(licht + (0.5 if (x + i + y - j) % 2 else 0))
                b.punkt(x + i, y - (hoch - j) + 1, f[max(0, min(4, stufe))])
        for i in range(-halb + 2, halb + 2):
            if (x + i) % 2:
                b.punkt(x + i, y + 1, f[0])

    def gipfel(self, b, x, y, halb, hoch):
        for j in range(hoch):
            w = halb * (j + 1) / hoch
            grat = x + round(1.6 * math.sin(j * 0.9))
            for i in range(round(x - w), round(x + w) + 1):
                if i < grat:
                    s = 4 if j < 4 else 3 if (i * 3 + j * 2) % 7 else 2
                else:
                    s = 1 if (i * 2 - j) % 5 else 2
                    s = 0 if i > x + w - 2 else s
                b.punkt(i, y - hoch + 1 + j, self.FELS[s])

    def fluss(self, b):
        for (x, y), d in FLUSS.items():
            if not LEISTE <= y < HOEHE - LEISTE:
                continue
            if d < 5.2:
                f = self.WASSER2 if d < 2.6 else self.WASSER if d < 4.3 else self.TIEF
                if d < 3.6 and wurf("w", x // 3 % 16, y % 32) < 0.09:
                    f = self.WASSER3
                b.punkt(x, y, f)
            elif d < 6.4:
                b.punkt(x, y, self.SAND if wurf("s", x % 16, y % 16) < 0.8 else self.WIESE2)

    def gleise(self, b):
        for weg in WEGE:
            for x, y, u, v in weg:
                for q in range(-4, 5):
                    px, py = round(x - v * q), round(y + u * q)
                    if abs(q) < 4 or (px + py) % 2:
                        b.punkt(px, py, self.SCHOTTER2 if wurf("k", px % 16, py % 16) < 0.3 or q == 4 else self.SCHOTTER)
        for weg, an, aus in bruecken():
            for i in range(an, aus):
                x, y, u, v = weg[i]
                for q in range(-5, 6):
                    b.punkt(round(x - v * q), round(y + u * q), self.ZIEGEL if abs(q) == 5 else self.ZIEGEL2 if abs(q) == 4 else self.PUTZ2)
        for weg in WEGE:
            for i, (x, y, u, v) in enumerate(weg):
                if i % 8 == 0:
                    for q in range(-3, 4):
                        b.punkt(round(x - v * q), round(y + u * q), self.SCHWELLE)
            for x, y, u, v in weg:
                for q in (-2, 2):
                    b.punkt(round(x - v * q), round(y + u * q), self.DUNKEL)

    def mast(self, b, x, y):
        b.linie(x, y - 7, x, y, self.HOLZ2)
        b.linie(x - 2, y - 6, x + 2, y - 6, self.HOLZ)
        b.punkt(x + 1, y, self.SCHATTEN)
        b.punkt(x + 2, y, self.SCHATTEN)

    draht = DUNKEL

    def haus(self, b, x, y, n):
        """Von schräg oben: Dach mit heller und dunkler Seite, darunter die Wand"""
        breit = 7 + n % 3
        dach = [(self.ROT3, self.ROT, self.ROT2), (self.STAHL, self.SCHIEFER, self.SCHIEFER2),
                (self.ROT3, self.ROT, self.ROT2)][n % 3]
        wand = self.PUTZ if n % 4 else self.ZIEGEL
        b.kasten(x + 2, y + 9, breit, 1, self.SCHATTEN)
        b.kasten(x + breit, y + 4, 2, 5, self.SCHATTEN)
        b.kasten(x, y + 5, breit, 4, wand)
        b.kasten(x + breit - 1, y + 5, 1, 4, self.PUTZ2 if n % 4 else self.ZIEGEL2)
        for i in range(x + 1, x + breit - 1, 2):
            b.punkt(i, y + 6, self.DUNKEL)
        b.kasten(x + 1, y, breit - 2, 1, dach[0])
        b.kasten(x, y + 1, breit, 2, dach[1])
        b.kasten(x - 1 + 1, y + 3, breit, 2, dach[2])
        b.punkt(x + breit - 3, y - 1, self.ZIEGEL2)

    def kirche(self, b, x, y):
        b.kasten(x + 4, y + 11, 11, 1, self.SCHATTEN)
        b.kasten(x + 4, y + 6, 9, 5, self.PUTZ)
        b.kasten(x + 4, y + 2, 9, 2, self.SCHIEFER)
        b.kasten(x + 4, y + 4, 9, 2, self.SCHIEFER2)
        b.kasten(x, y, 5, 11, self.PUTZ)
        b.kasten(x + 4, y, 1, 11, self.PUTZ2)
        for j in range(6):
            w = j // 2
            b.kasten(x + 2 - w, y - 6 + j, w, 1, self.STAHL)
            b.kasten(x + 2, y - 6 + j, w + 1, 1, self.SCHIEFER2)
        b.punkt(x + 2, y + 3, self.DUNKEL)
        for i in (6, 8, 10):
            b.punkt(x + i, y + 8, self.DUNKEL)

    def werk(self, b, x, y):
        b.kasten(x + 1, y + 12, 21, 1, self.SCHATTEN)
        for k in range(3):  # Sheddach
            for i in range(6):
                b.kasten(x + 6 * k + i, y + 5 - i // 2, 1, 2 + i // 2, self.SCHIEFER if i < 5 else self.STAHL)
        b.kasten(x, y + 7, 18, 5, self.ZIEGEL)
        b.kasten(x + 17, y + 7, 1, 5, self.ZIEGEL2)
        for i in range(2, 17, 3):
            b.kasten(x + i, y + 8, 1, 2, self.MESSING)
        b.kasten(x + 19, y - 8, 3, 20, self.ZIEGEL)
        b.kasten(x + 21, y - 8, 1, 20, self.ZIEGEL2)
        b.kasten(x + 19, y - 8, 3, 1, self.DUNKEL)

    def zeche(self, b, x, y):
        b.kasten(x + 8, y + 10, 12, 1, self.SCHATTEN)
        b.kasten(x + 8, y + 4, 10, 6, self.ZIEGEL)
        b.kasten(x + 8, y + 2, 10, 2, self.SCHIEFER)
        b.linie(x + 3, y - 6, x, y + 9, self.HOLZ2)
        b.linie(x + 4, y - 6, x + 8, y + 9, self.HOLZ2)
        b.linie(x + 2, y + 1, x + 6, y + 1, self.HOLZ)
        b.scheibe(x + 3, y - 6, 2, self.DUNKEL)
        b.punkt(x + 3, y - 6, self.STAHL)

    def bahnhof(self, b, x, y):
        b.kasten(x - 9, y - 6, 20, 2, self.STAHL)
        b.kasten(x - 9, y - 4, 20, 1, self.SCHOTTER2)
        b.kasten(x - 6, y - 12, 14, 7, self.PUTZ)
        b.kasten(x - 7, y - 17, 16, 2, self.ROT3)
        b.kasten(x - 7, y - 15, 16, 3, self.ROT)
        for i in (-4, 0, 4):
            b.kasten(x + i, y - 10, 2, 3, self.DUNKEL)
        b.punkt(x + 1, y - 14, self.WEISS)

    def zug(self, b):
        f = {"#": self.SCHWARZ, "r": self.ROT, "R": self.ROT2, "s": self.DUNKEL, "m": self.MESSING,
             "h": self.HOLZ, "H": self.HOLZ2, "k": (40, 36, 40), "g": self.STAHL,
             "M": self.SAND, "p": self.PUTZ, "q": self.HOLZ}
        zug_malen(b, ["############", "#rrrrggggr##", "#rrrrsssssr#", "#RRRRsmskkr#", "#RRRRsssssr#", "#RRRRkkkkr##", "############"],
                  ["############", "#hhhhhhhhhh#", "#hkkgkkkkkh#", "#hkkkkkgkkH#", "#hkkkkkkkkH#", "#HHHHHHHHHH#", "############"],
                  ["############", "#MMMMMMMMMM#", "#MMMMMMMMMM#", "#pppppppppp#", "#qqqqqqqqqq#", "#qqqqqqqqqq#", "############"], f)

    def rauch(self, b, x, y, r, i):
        b.scheibe(x + 1, y + 1, r, (188, 184, 180))
        b.scheibe(x, y, r, (222, 218, 212))
        b.scheibe(x - 1, y - 1, max(0, r - 2), self.WEISS)

    def schild(self, b, x, y, t):
        br = textbreite(t)
        b.kasten(x - 3, y - 2, br + 6, 12, self.WEISS)
        b.rahmen(x - 3, y - 2, br + 6, 12, self.DUNKEL)
        b.kasten(x - 2, y + 10, br + 6, 1, self.SCHATTEN)
        b.text(x, y, t, self.SCHWARZ)

    def leiste(self, b, y):
        b.kasten(0, y, BREITE, LEISTE, self.HOLZ2)
        b.kasten(0, y, BREITE, 1, self.HOLZ)
        b.kasten(0, y + LEISTE - 1, BREITE, 1, self.DUNKEL)

    def fenster(self, b, x, y, br, h):
        b.kasten(x + 3, y + 3, br, h, self.SCHATTEN)
        b.kasten(x, y, br, h, self.PUTZ)
        b.rahmen(x, y, br, h, self.SCHWARZ)
        b.kasten(x + 1, y + 1, br - 2, 1, self.WEISS)
        b.kasten(x + 1, y + 1, 1, h - 2, self.WEISS)
        b.kasten(x + 1, y + h - 2, br - 2, 1, self.PUTZ2)
        b.kasten(x + br - 2, y + 1, 1, h - 2, self.PUTZ2)
        b.kasten(x + 2, y + 2, br - 4, 13, self.ROT2)
        b.kasten(x + 2, y + 2, br - 4, 1, self.ROT)

    titelfarbe, textfarbe, blass, knopftext, leistentext = WEISS, SCHWARZ, HOLZ2, SCHWARZ, WEISS

    def knopf(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.SAND)
        b.rahmen(x, y, br, h, self.SCHWARZ)
        b.kasten(x + 1, y + 1, br - 2, 1, self.WEISS)
        b.kasten(x + 1, y + h - 2, br - 2, 1, self.HOLZ)

    def lokbild(self, b, x, y, br, h):
        for j in range(h):
            f = (176, 204, 216) if j < h * 0.4 else (206, 220, 214) if j < h * 0.62 else self.WIESE3 if j < h - 8 else self.SCHOTTER
            b.kasten(x, y + j, br, 1, f)
        for i in range(0, br):
            k = int(4 + 3 * math.sin(i / 9) + 2 * math.sin(i / 4))
            b.kasten(x + i, y + int(h * 0.62) - k, 1, k, self.LAUB[2] if i % 3 else self.LAUB[1])
        for i in range(2, br - 3, 5):
            b.kasten(x + i, y + h - 6, 3, 2, self.SCHWELLE)
        b.kasten(x, y + h - 7, br, 1, self.STAHL)
        b.rahmen(x - 1, y - 1, br + 2, h + 2, self.SCHWARZ)
        gruen = [(24, 56, 44), (36, 84, 62), (58, 116, 84), (108, 162, 122)]
        schwarz = [(20, 18, 22), (44, 42, 48), (74, 72, 80), (122, 120, 128)]
        for t in lok_seite(x + (br - 116) // 2, y + h - 52):
            if t[0] == "kasten":
                _, n, px, py, pb, ph = t
                f = gruen if n in ("kessel", "tender", "feuerbuechse") else \
                    [self.HOLZ2, self.HOLZ, self.MESSING, self.WEISS] if n in ("dom", "domkappe", "kranz") else \
                    [self.ROT2, self.ROT2, self.ROT, self.ROT3] if n in ("rahmen", "puffer") else schwarz
                for j in range(ph):
                    v = j / max(1, ph - 1)
                    b.kasten(px, py + j, pb, 1, f[2 if v < 0.12 else 3 if v < 0.3 else 2 if v < 0.5 else 1 if v < 0.85 else 0])
                if n == "kessel":
                    for i in (9, 31):
                        b.kasten(px + i, py, 1, ph, self.MESSING)
                if n == "tender":
                    b.rahmen(px + 2, py + 2, pb - 4, ph - 4, self.MESSING)
            elif t[0] == "rad":
                rad(b, t[2], t[3], t[4], self.SCHWARZ, (150, 176, 160), self.ROT)
            else:
                for k in (0, 1):
                    b.linie(t[2], t[3] + k, t[4], t[5] + k, self.STAHL)
        for i, (dx, dy, r) in enumerate(((13, 53, 2), (19, 56, 3), (28, 58, 4), (40, 60, 4))):
            if h - dy > r + 1:
                self.rauch(b, x + (br - 116) // 2 + dx, y + h - dy, r, i)


# --- Entwurf C: Plakat ---

class Plakat:
    name, titel = "c-plakat", "Plakat"
    NACHT, CREME, OCKER, OCKER2 = (28, 36, 58), (248, 232, 196), (232, 188, 108), (222, 172, 90)
    GRUEN, GRUEN2, GRUEN3 = (44, 98, 88), (28, 72, 72), (92, 142, 104)
    PETROL, PETROL2 = (52, 136, 156), (132, 192, 190)
    ROST, ROST2, GELB = (206, 84, 48), (150, 52, 44), (250, 206, 96)
    LILA, LILA2, LILA3 = (122, 98, 128), (86, 72, 108), (176, 146, 156)
    BRAUN, WEISS = (178, 122, 72), (255, 250, 234)

    def gelaende(self, b):
        for y in range(LEISTE, HOEHE - LEISTE):
            for x in range(BREITE):
                # Breite Ackerstreifen, sonst nichts: Die Ebene bleibt ruhig
                f = self.OCKER2 if ((x + 2 * y) // 32) % 4 == 0 else self.OCKER
                if anteil(x, y, "hB") > 0.5:
                    f = self.BRAUN
                if anteil(x, y, "w") > 0.5:
                    f = self.GRUEN2
                b.p[y][x] = f
        dinge = []
        for x, y in felder():
            m, a = ort(x, y), art(x, y)
            if a == "w":
                dinge.append((m[1] + 1, m[0] - 4 + 2 * (y % 2), "krone"))
                dinge.append((m[1] + 8, m[0] + 4 + 2 * (y % 2), "krone"))
            elif a == "h":
                dinge.append((m[1] + 7, m[0] + (8 if y % 2 else 0), "huegel"))
            elif a == "B":
                dinge.append((m[1] + 7, m[0] + (4 if y % 2 else -2), "berg"))
        for y, x, was in sorted(dinge):
            if was == "krone":
                if FLUSS.get((x, y), 99) < 8:
                    continue
                b.scheibe(x, y - 4, 5, self.GRUEN2)
                b.scheibe(x, y - 5, 4, self.GRUEN)
                b.kasten(x - 2, y - 9, 3, 1, self.GRUEN3)
                b.kasten(x - 3, y - 8, 2, 2, self.GRUEN3)
            elif was == "huegel":
                for i in range(-9, 10):
                    h = round(10 * math.sqrt(max(0, 1 - (i / 10) ** 2)))
                    b.kasten(x + i, y - h, 1, h + 1, self.OCKER2 if i < 2 else self.BRAUN)
                    b.punkt(x + i, y - h, self.CREME if i < 2 else self.ROST2)
            else:
                for j in range(16):
                    w = round(j * 0.62)
                    b.kasten(x - w, y - 15 + j, w, 1, self.CREME if j < 4 else self.LILA3)
                    b.kasten(x, y - 15 + j, w + 1, 1, self.LILA if j < 4 else self.LILA2)

    def fluss(self, b):
        for (x, y), d in FLUSS.items():
            if LEISTE <= y < HOEHE - LEISTE and d < 6.6:
                b.punkt(x, y, self.PETROL2 if 1 < d < 2 else self.PETROL if d < 5.4 else self.CREME)

    def gleise(self, b):
        for weg, an, aus in bruecken():
            for i in range(an, aus):
                x, y, u, v = weg[i]
                for q in range(-5, 6):
                    b.punkt(round(x - v * q), round(y + u * q), self.ROST)
        for weg in WEGE:
            for i, (x, y, u, v) in enumerate(weg):
                if i % 12 < 3:
                    for q in range(-8, 9):
                        b.punkt(round(x - v * q / 2), round(y + u * q / 2), self.NACHT)
            for x, y, u, v in weg:
                for q in (-1.5, -0.5, 0.5, 1.5):
                    b.punkt(round(x - v * q), round(y + u * q), self.NACHT)

    def mast(self, b, x, y):
        b.kasten(x, y - 8, 1, 9, self.NACHT)
        b.kasten(x - 2, y - 7, 5, 1, self.NACHT)

    draht = NACHT

    def haus(self, b, x, y, n):
        breit = 8 + n % 3
        dach = (self.ROST, self.NACHT, self.ROST2)[n % 3]
        b.kasten(x + 1, y + 4, breit - 2, 5, self.CREME)
        b.kasten(x + breit // 2 + 1, y + 4, breit - breit // 2 - 2, 5, self.LILA3)
        for j in range(4):
            b.kasten(x + 3 - j, y + j, breit - 6 + 2 * j, 1, dach)
        b.kasten(x + 2, y + 6, 1, 2, self.NACHT)
        b.kasten(x + breit - 3, y + 6, 1, 2, self.GELB)

    def kirche(self, b, x, y):
        b.kasten(x + 5, y + 5, 9, 6, self.CREME)
        for j in range(4):
            b.kasten(x + 5, y + 1 + j, 6 + j, 1, self.NACHT)
        b.kasten(x, y, 6, 11, self.CREME)
        b.kasten(x + 3, y, 3, 11, self.LILA3)
        for j in range(10):
            b.kasten(x + 3 - j // 3 - 1 + 0, y - 10 + j, 2 * (j // 3) + 1, 1, self.NACHT)
        b.kasten(x + 2, y + 3, 1, 3, self.NACHT)
        b.kasten(x + 9, y + 7, 1, 2, self.GELB)

    def werk(self, b, x, y):
        for k in range(3):
            for i in range(7):
                b.kasten(x + 7 * k + i, y + 6 - i, 1, 6 + i, self.NACHT)
        b.kasten(x, y + 6, 21, 6, self.ROST2)
        for i in range(2, 20, 4):
            b.kasten(x + i, y + 8, 2, 2, self.GELB)
        for i in range(19):
            b.kasten(x + 23, y - 8 + i, 3, 2, self.ROST)
            b.kasten(x + 25, y - 8 + i, 1, 2, self.ROST2)
        b.kasten(x + 22, y - 9, 5, 2, self.NACHT)

    def zeche(self, b, x, y):
        b.kasten(x + 9, y + 3, 11, 7, self.ROST2)
        b.kasten(x + 8, y + 1, 13, 2, self.NACHT)
        for q in (0, 1):
            b.linie(x + 3 + q, y - 7, x - 1 + q, y + 9, self.NACHT)
            b.linie(x + 4 + q, y - 7, x + 9 + q, y + 9, self.NACHT)
        b.scheibe(x + 4, y - 7, 3, self.NACHT)
        b.scheibe(x + 4, y - 7, 1, self.GELB)

    def bahnhof(self, b, x, y):
        b.kasten(x - 9, y - 6, 20, 2, self.CREME)
        b.kasten(x - 7, y - 12, 16, 6, self.CREME)
        for j in range(5):
            b.kasten(x - 5 - j, y - 17 + j, 12 + 2 * j, 1, self.ROST)
        for i in (-5, -1, 3):
            b.kasten(x + i, y - 10, 2, 4, self.NACHT)

    def zug(self, b):
        f = {"#": self.NACHT, "r": self.ROST, "g": self.GELB, "c": self.CREME, "k": self.LILA2}
        zug_malen(b, ["############", "#rrrr#######", "#rrrrccccc##", "#rrrrrrrgg##", "#rrrrrrrgg##", "#rrrrrrrrr##", "#rrrr#######", "############"],
                  ["############", "#kkkkkkkkkk#", "#kkkkkkkkkk#", "#k########k#", "#k########k#", "#kkkkkkkkkk#", "#kkkkkkkkkk#", "############"],
                  ["############", "#cccccccccc#", "#cccccccccc#", "#gggggggggg#", "#gggggggggg#", "#cccccccccc#", "#cccccccccc#", "############"], f)

    def rauch(self, b, x, y, r, i):
        b.scheibe(x, y, r + 1, self.CREME)
        b.scheibe(x - 1, y - 1, r - 1, self.WEISS)

    def schild(self, b, x, y, t):
        br = textbreite(t)
        b.kasten(x - 4, y - 2, br + 8, 12, self.NACHT)
        b.text(x, y, t, self.CREME)

    def leiste(self, b, y):
        b.kasten(0, y, BREITE, LEISTE, self.NACHT)
        b.kasten(0, y + (LEISTE - 1 if y == 0 else 0), BREITE, 1, self.GELB)

    def fenster(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.NACHT)
        b.kasten(x + 2, y + 2, br - 4, h - 4, self.CREME)
        b.kasten(x + 2, y + 2, br - 4, 14, self.ROST)

    titelfarbe, textfarbe, blass, knopftext, leistentext = WEISS, NACHT, ROST2, CREME, CREME

    def knopf(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.NACHT)

    def lokbild(self, b, x, y, br, h):
        b.kasten(x, y, br, h, self.PETROL2)
        b.scheibe(x + br - 32, y + h - 34, 20, self.GELB)
        for i in range(br):
            k = round(9 + 6 * math.sin(i / 24))
            b.kasten(x + i, y + h - 8 - k, 1, k, self.GRUEN3)
            k = round(5 + 4 * math.sin(i / 15 + 2))
            b.kasten(x + i, y + h - 8 - k, 1, k, self.GRUEN)
        b.kasten(x, y + h - 8, br, 8, self.NACHT)
        for i in range(0, br, 8):
            b.kasten(x + i, y + h - 5, 4, 1, self.OCKER)
        lx = x + (br - 116) // 2
        for i, (dx, dy, r) in enumerate(((13, 54, 3), (22, 57, 4), (34, 58, 5), (50, 57, 5), (68, 58, 4))):
            self.rauch(b, lx + dx, max(y + r + 2, y + h - dy), r, i)
        farbe = {"kessel": self.ROST, "tender": self.ROST, "feuerbuechse": self.ROST2, "dom": self.GELB,
                 "domkappe": self.GELB, "kranz": self.GELB, "rahmen": self.CREME, "puffer": self.CREME}
        for t in lok_seite(lx, y + h - 52):
            if t[0] == "kasten":
                _, n, px, py, pb, ph = t
                f = farbe.get(n, self.NACHT)
                b.rahmen(px - 1, py - 1, pb + 2, ph + 2, self.NACHT)
                b.kasten(px, py, pb, ph, f)
                if n in ("kessel", "tender"):
                    b.kasten(px, py + ph * 2 // 3, pb, ph - ph * 2 // 3, self.ROST2)
                    b.kasten(px + 2, py + 2, pb - 4, 1, self.GELB)
            elif t[0] == "rad":
                rad(b, t[2], t[3], t[4], self.NACHT, self.CREME, self.ROST)
            else:
                for k in (0, 1, 2):
                    b.linie(t[2], t[3] + k, t[4], t[5] + k, self.CREME if k == 1 else self.NACHT)


# --- Gemeinsam: Was wo steht ---

def hoehe(px, py):
    """Höhe zwischen den Feldmitten weich gerechnet"""
    x, y = X0 + (px - 7.5) / FELD, Y0 + (py - LEISTE - 7.5) / FELD
    fx, fy = math.floor(x), math.floor(y)
    u, v = x - fx, y - fy
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)

    def h(i, j):
        # Über die Nachbarn gemittelt, sonst folgen die Linien den Feldkanten
        return sum(int(HOEHEN[j + q][i + p], 16) for p in (-1, 0, 1) for q in (-1, 0, 1)) / 9

    return (h(fx, fy) * (1 - u) + h(fx + 1, fy) * u) * (1 - v) + (h(fx, fy + 1) * (1 - u) + h(fx + 1, fy + 1) * u) * v


ANTEIL = {}


def anteil(px, py, arten):
    """Wie sehr gehört dieser Punkt zu den Geländearten? Zwischen den Feldmitten
    weich, dazu eine feste Unruhe, damit der Rand nicht wie mit dem Zirkel wirkt"""
    q = (px, py, arten)
    if q not in ANTEIL:
        x, y = (px - 7.5) / FELD, (py - LEISTE - 7.5) / FELD
        fx, fy = math.floor(x), math.floor(y)
        u, v = x - fx, y - fy
        s = 0.0
        for i, j, g in ((0, 0, (1 - u) * (1 - v)), (1, 0, u * (1 - v)), (0, 1, (1 - u) * v), (1, 1, u * v)):
            if art(X0 + fx + i, Y0 + fy + j) in arten:
                s += g
        if 0.2 < s < 0.8:
            s += 0.12 * math.sin((px % 32) * math.pi / 8 + 1) * math.cos((py % 32) * math.pi / 8)
        ANTEIL[q] = s
    return ANTEIL[q]


def zug_malen(b, lok, kohle, wagen, farben):
    weg, vorn = WEGE[ZUG_WEG], ZUG_ORT
    muster = [lok, kohle, wagen, wagen, kohle, kohle]
    for i in range(len(muster) - 1, -1, -1):
        fahrzeug(b, weg, vorn - i * 14, 12, muster[i], farben)


# Häuser um die Stadtmitte, der Reihe nach: Eine kleine Stadt hat nur die ersten
PLAETZE = [(-15, 6), (4, 8), (-6, 12), (14, 5), (-24, 9), (22, 11), (8, 19), (-13, 19), (-31, 17),
           (28, 20), (-22, 27), (-2, 26), (17, 28), (-38, 7), (34, 8), (38, 19), (28, 30), (7, 32), (42, 9), (18, 19)]


def frei(x, y):
    """Kein Haus auf dem Gleis"""
    return all(not (x - 4 < p[0] < x + 13 and y - 4 < p[1] < y + 13) for weg in WEGE for p in weg)


def stadt(b, stil, feld, haeuser, kirche=True):
    x, y = ort(*feld)
    # Die Kirche steht rechts vom Bahnhof, dort bleibt Platz
    plaetze = [(i, j) for i, j in PLAETZE if frei(x + i, y + j) and not (kirche and 0 < i < 20 and j < 14)]
    dinge = [(y + dy, x + dx, "haus", k) for k, (dx, dy) in enumerate(plaetze[:haeuser])]
    if kirche:
        dinge.append((y + 1, x + 6, "kirche", 0))
    for dy, dx, was, k in sorted(dinge):
        if was == "kirche":
            stil.kirche(b, dx, dy + 8)
        else:
            stil.haus(b, dx, dy, k * 7 + feld[0])


def zeichnen(stil):
    b = Bild((0, 0, 0))
    stil.gelaende(b)
    stil.fluss(b)
    grund = {(x // 16, (y - LEISTE) // 16) for y in range(LEISTE, HOEHE - LEISTE) for x in range(BREITE)}
    kacheln = {tuple(tuple(b.p[LEISTE + 16 * j + k][16 * i:16 * i + 16]) for k in range(16)) for i, j in grund}
    stil.gleise(b)

    # Telegraf von Essen nach Dortmund, oberhalb der Gleise
    masten = []
    for weg in WEGE[:2]:
        for i in range(30, len(weg) - 20, 56):
            masten.append((round(weg[i][0]) - 2, round(weg[i][1]) - 7))
    for (x, y), (u, v) in zip(masten, masten[1:]):
        for i in range(u - x + 1):
            t = i / max(1, u - x)
            b.punkt(x + i, round(y - 5 + (v - y) * t + 5 * t * (1 - t)), stil.draht)
    for x, y in masten:
        stil.mast(b, x, y)

    stadt(b, stil, DORTMUND, 6)
    stadt(b, stil, BOCHUM, 9)
    stadt(b, stil, ESSEN, 15)
    stadt(b, stil, HAGEN, 3, kirche=False)
    ex, ey = ort(*ESSEN)
    stil.werk(b, ex + 46, ey + 14)
    stil.zeche(b, ex - 38, ey - 26)
    bx, by = ort(*BOCHUM)
    stil.zeche(b, bx - 44, by - 14)
    hx, hy = ort(*HAGEN)
    stil.werk(b, hx + 16, hy - 12)
    for s in (ESSEN, BOCHUM, DORTMUND, HAGEN):
        stil.bahnhof(b, *ort(*s))
    stil.zug(b)
    p = WEGE[ZUG_WEG][(ZUG_ORT - 4) * 2]
    for i, r in enumerate((2, 3, 3, 4)):
        stil.rauch(b, round(p[0] - 5 - 9 * i), round(p[1] - 8 - 5 * i), r, i)

    for feld, name in ((ESSEN, "Essen"), (BOCHUM, "Bochum"), (DORTMUND, "Dortmund"), (HAGEN, "Hagen")):
        x, y = ort(*feld)
        stil.schild(b, x - textbreite(name) // 2, y - 32, name)

    # Leisten und ein Fenster
    stil.leiste(b, 0)
    stil.leiste(b, HOEHE - LEISTE)
    f = stil.leistentext
    b.text(4, 2, "14. Mai 1848", f)
    b.text(140, 2, "38.250 Taler", f)
    t = "L: English"
    b.text(BREITE - 4 - textbreite(t), 2, t, f)
    b.text(4, HOEHE - 9, "Bochum: 5.120 Einwohner   Zeche", f)
    x, y, br, h = 14, 212, 262, 126
    stil.fenster(b, x, y, br, h)
    b.text(x + 7, y + 5, "Zug 3: Borsig Beuth", stil.titelfarbe)
    stil.lokbild(b, x + 8, y + 21, 134, 68)
    for i, (l, w) in enumerate((("Strecke", ""), ("Bochum – Dortmund", None), ("Tempo", "42 km/h"),
                                ("Gewinn 1847", "4.180"), ("Wagen", "5"))):
        zy = y + 23 + 13 * i
        b.text(x + 150, zy, l, stil.textfarbe if w is None else stil.blass)
        if w:
            b.text(x + br - 8 - textbreite(w), zy, w, stil.textfarbe)
    for i, t in enumerate(("Fahrplan", "Wagen", "Verkaufen")):
        kx = x + 8 + i * 84
        stil.knopf(b, kx, y + 98, 78, 17)
        b.text(kx + 39 - textbreite(t) // 2, y + 103, t, stil.knopftext)
    return b, len(kacheln)


def vergleich(bilder, name):
    """Derselbe kleine Ausschnitt aus allen Entwürfen nebeneinander, dreifach vergrößert"""
    b = Bild((255, 255, 255))
    b.p = [sum((x.p[y][292:492] + [(255, 255, 255)] * 6 for x in bilder), [])[:-6] for y in range(66, 206)]
    b.schreiben(name, 3)


def main():
    ziel = sys.argv[1] if len(sys.argv) > 1 else "docs/stilprobe"
    bilder = []
    for stil in (Landkarte(), Modellbahn(), Plakat()):
        b, kacheln = zeichnen(stil)
        bilder.append(b)
        b.schreiben(f"{ziel}/{stil.name}.png")
        print(f"{stil.titel}: {b.farben()} Farben, {kacheln} verschiedene Kacheln von {SPALTEN * REIHEN} Feldern")
    vergleich(bilder, f"{ziel}/vergleich.png")


main()
