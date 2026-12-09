#!/usr/bin/env python3
"""
Check a Red Alert data folder (data/ra-de, data/ra-en) and tell its language.

    tools/check-data.py data/ra-de [--lang de|en]

Checks that the archives the game opens exist and can be read (REDALERT.MIX, MAIN.MIX and the nested
archives listed below, expansions if present), reads the text table CONQUER.ENG from
REDALERT.MIX/LOCAL.MIX (all language versions use this name) and recognises the language from it.
With --lang, the exit code is 1 if the data has another language. Prints SHA-256 sums for the record.
"""
import hashlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mix import open_path  # noqa: E402

NESTED = {
    "REDALERT.MIX": ["LOCAL.MIX", "HIRES.MIX", "LORES.MIX", "NCHIRES.MIX", "SPEECH.MIX"],
    "MAIN.MIX": ["CONQUER.MIX", "GENERAL.MIX", "SOUNDS.MIX", "SCORES.MIX", "MOVIES1.MIX", "MOVIES2.MIX", "ALLIES.MIX",
                 "RUSSIAN.MIX", "TEMPERAT.MIX", "SNOW.MIX", "INTERIOR.MIX"],
}
OPTIONAL = ["EXPAND.MIX", "EXPAND2.MIX", "HIRES1.MIX", "LORES1.MIX"]
# words from the main menu / mission texts of CONQUER.ENG
MARKERS = {
    "de": [b"Einsatz", b"Optionen", b"Spiel verlassen", b"Neues Spiel"],
    "en": [b"Mission Accomplished", b"Options", b"Start New Game", b"Exit Game"],
    "fr": [b"Mission accomplie", b"Quitter"],
}


def find(folder, name):
    for f in os.listdir(folder):
        if f.upper() == name:
            return os.path.join(folder, f)
    return None


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    folder = argv[1]
    want = argv[argv.index("--lang") + 1] if "--lang" in argv else None
    if not os.path.isdir(folder):
        print(f"no data folder {folder}: run scripts/setup-game.sh --lang {want or '<de|en>'} <source>")
        return 1
    ok = True
    for top, inner in NESTED.items():
        path = find(folder, top)
        if not path:
            print(f"MISSING {top}")
            ok = False
            continue
        for name in inner:
            try:
                m = open_path(f"{path}/{name}")
                print(f"ok      {top}/{name}: {len(m.entries)} entries")
            except (KeyError, ValueError) as e:
                print(f"MISSING {top}/{name} ({e})")
                ok = False
    for name in OPTIONAL:
        path = find(folder, name)
        if path:
            m = open_path(path)
            print(f"ok      {name}: {len(m.entries)} entries")
        else:
            print(f"absent  {name} (optional)")

    # files outside the archives: the game looks there when a name is in no MIX file (CCFILE.CPP)
    loose = {}
    for f in os.listdir(folder):
        ext = os.path.splitext(f)[1].upper()
        if ext in (".AUD", ".VQA", ".VQP"):
            loose[ext] = loose.get(ext, 0) + 1
    if loose:
        print("loose   " + ", ".join(f"{n} {e}" for e, n in sorted(loose.items())) + " files next to the archives")

    lang = None
    path = find(folder, "REDALERT.MIX")
    if path:
        text = open_path(f"{path}/LOCAL.MIX").get("CONQUER.ENG")
        scores = {k: sum(text.count(w) for w in ws) for k, ws in MARKERS.items()}
        lang = max(scores, key=scores.get) if max(scores.values()) else None
        print(f"language: {lang} (CONQUER.ENG {len(text):,} bytes, marker hits {scores})")
    if want and lang != want:
        print(f"WRONG LANGUAGE: expected {want}, found {lang}")
        ok = False

    for name in ["REDALERT.MIX", "MAIN.MIX"] + OPTIONAL:
        path = find(folder, name)
        if path:
            print(f"sha256  {sha256(path)}  {name}")
    print("data OK" if ok else "data INCOMPLETE")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
