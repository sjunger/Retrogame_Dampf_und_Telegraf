#!/usr/bin/env python3
"""Legt die Fassung des Quellcodes an, die veröffentlicht wird.

Aufruf: quellcode.py ZIELORDNER [Beschreibung der Änderung]

Kopiert alle Dateien des letzten Commits außer den internen Notizen, macht aus Verweisen
auf diese Notizen einfachen Text und sucht nach privaten Angaben. Im Zielordner entsteht
ein eigenes Repository mit einem einzigen Commit: Der bisherige Verlauf wird nicht veröffentlicht.
"""
import os
import re
import shutil
import subprocess
import sys

INTERN = re.compile(r"CLAUDE\.md|docs/checkliste.*|docs/vorschlag-.*|docs/intern/.*")
ERLAUBT = re.compile(r"github\.com/sjunger/|sjunger\.github\.io|Copyright 2026 Stefan Junger"
                     r"|rechte = 2026 Stefan Junger|^- Stefan Junger: Idee|Credits:\*\* Stefan Junger")
PRIVAT = re.compile(r"[\w.+-]+@junger|/Users/|sjunger|Stefan|Junger|CLAUDE\.md|checkliste", re.I)
# Daran erkennt GitHub Mitwirkende
MITWIRKEND = "Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>"
# Dieses Programm nennt die Suchwörter selbst
AUSGENOMMEN = {"werkzeuge/quellcode.py", "lizenzen/"}
TEXT = (".md", ".c", ".h", ".txt", ".typ", ".in", ".py", ".sh", ".cmake", ".json", ".html",
        ".css", ".s", ".S", "Makefile", ".Dockerfile", ".gitignore", ".gitattributes", "LICENSE")


def git(*worte, ordner="."):
    return subprocess.run(["git", "-C", ordner, *worte], check=True, capture_output=True).stdout


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit("Aufruf: quellcode.py ZIELORDNER [Beschreibung der Änderung]")
    ziel = sys.argv[1]
    if git("status", "--porcelain"):
        sys.exit("Es gibt Änderungen ohne Commit. Bitte zuerst committen.")
    dateien = [d for d in git("ls-files", "-z").decode().split("\0") if d]
    oeffentlich = [d for d in dateien if not INTERN.fullmatch(d)]
    if os.path.isdir(ziel):  # alles außer dem Verlauf der Veröffentlichung
        for name in os.listdir(ziel):
            if name != ".git":
                pfad = os.path.join(ziel, name)
                shutil.rmtree(pfad) if os.path.isdir(pfad) else os.remove(pfad)
    fehler = []
    vorhanden = set(oeffentlich)
    for datei in oeffentlich:
        neu = os.path.join(ziel, datei)
        os.makedirs(os.path.dirname(neu) or ziel, exist_ok=True)
        shutil.copy(datei, neu)
        if not datei.endswith(TEXT):
            continue
        with open(datei, encoding="utf-8") as f:
            text = f.read()
        if datei.endswith(".md"):
            def verweis(m, ort=os.path.dirname(datei)):
                pfad = m.group(2).split("#")[0]
                if not pfad or "://" in pfad:
                    return m.group(0)
                pfad = os.path.normpath(os.path.join(ort, pfad))
                if INTERN.fullmatch(pfad):
                    return "Checkliste" if m.group(1).endswith(".md") else m.group(1)
                if pfad not in vorhanden and not os.path.isdir(pfad):
                    fehler.append(f"{datei}: Verweis auf {pfad} führt ins Leere")
                return m.group(0)

            # Ganze Listenpunkte über interne Dateien fallen weg
            text = re.sub(r"^- \[[^\]]*\]\(checkliste[^)]*\).*\n", "", text, flags=re.M)
            text = re.sub(r"\[([^\]]*)\]\(([^)\s]+)\)", verweis, text)
            with open(neu, "w", encoding="utf-8") as f:
                f.write(text)
        if any(datei.startswith(a) for a in AUSGENOMMEN):
            continue
        for nummer, zeile in enumerate(text.splitlines(), 1):
            fund = PRIVAT.search(ERLAUBT.sub("", zeile))
            if fund and fund.group(0) != "Checkliste":
                fehler.append(f"{datei}:{nummer}: {fund.group(0)}")
    if fehler:
        sys.exit("Nicht zum Veröffentlichen geeignet:\n" + "\n".join(fehler))
    if not os.path.isdir(os.path.join(ziel, ".git")):
        git("init", "-q", "-b", "main", ordner=ziel)
    # Anonyme Adresse von GitHub, damit die private nicht in die Veröffentlichung gelangt
    with open("daten/projekt.txt", encoding="utf-8") as f:
        angaben = dict(z.strip().split(" = ", 1) for z in f if " = " in z)
    konto = angaben["adresse"].split("/")[3]
    git("config", "user.name", angaben["rechte"].split(" ", 1)[1], ordner=ziel)
    git("config", "user.email", f"{konto}@users.noreply.github.com", ordner=ziel)
    git("add", "-A", ordner=ziel)
    if git("status", "--porcelain", ordner=ziel):
        # Bis zum ersten Hochladen bleibt es bei einem einzigen Commit
        begonnen = subprocess.run(["git", "-C", ziel, "rev-parse", "-q", "--verify", "HEAD"],
                                  capture_output=True).returncode == 0
        hochgeladen = git("branch", "-r", ordner=ziel)
        neu = ["--amend", "--reset-author"] if begonnen and not hochgeladen else []
        text = sys.argv[2] if len(sys.argv) == 3 else f"{angaben['name_de']} {angaben['version']}"
        git("commit", "-q", *neu, "-m", text, "-m", MITWIRKEND, ordner=ziel)
    print(f"{len(oeffentlich)} Dateien in {ziel}, {len(dateien) - len(oeffentlich)} interne weggelassen")


main()
