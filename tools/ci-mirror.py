#!/usr/bin/env python3
"""
Case-insensitive mirror of the Red Alert source for GCC on Linux.

    tools/ci-mirror.py [SRC] [DEST]     (default: third_party/CnC_Red_Alert -> build/ra-src)

The 1996 source was written on DOS/Windows: file names are upper case (FUNCTION.H) but the code includes
them in any spelling ("function.h", "WolDebug.h", <vqm32\\all.h> with a backslash). This creates DEST with
the same folders: a copy of every file under its original name (source files without the DOS
end-of-file byte Ctrl-Z, 0x1A, which Watcom ignored and GCC rejects), and symlinks to that copy under every
other spelling the source uses for it (only spellings that resolve in that folder). Then the patches in
patches/CnC_Red_Alert/*.patch are applied in order (patch -p1, paths like a/CODE/FUNCTION.H), so the
symlinked spellings see the patched file too. Files missing from the EA release are restored from
src/ra-missing/ (same folder layout, e.g. src/ra-missing/CODE/PALETTE.H) as if they had been there.
Nothing in the submodule is changed.

To change an original file: edit it in build/ra-src, then save the change as a new patch with
    diff -u third_party/CnC_Red_Alert/CODE/X.CPP build/ra-src/CODE/X.CPP  (paths rewritten to a/ b/)
or tools/ra-patch.sh (see there). Rerun after the submodule changes (it rebuilds DEST from scratch; DEST is under build/).
"""
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INC = re.compile(rb'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
EXTS = (".cpp", ".c", ".h", ".hpp", ".inc", ".asm", ".i")


def resolve(directory, spelling, index):
    # (works on the index, so files restored from src/ra-missing resolve too)
    """Real path of spelling (with / or \\) under directory, matched case-insensitively, or None."""
    cur = directory
    for part in re.split(r"[\\/]", spelling):
        if part in ("", "."):
            continue
        if part == "..":
            cur = os.path.dirname(cur)
            continue
        names = index.get(cur)
        if names is None:
            return None
        real = names.get(part.upper())
        if real is None:
            return None
        cur = os.path.join(cur, real)
    return cur if (os.path.isfile(cur) or os.path.basename(cur).upper() in index.get(os.path.dirname(cur), {})) else None


def sync(new, old):
    """Make old identical to new, touching only what differs. Returns the number of changed entries."""
    changed = 0
    os.makedirs(old, exist_ok=True)
    for dirpath, dirnames, filenames in os.walk(new):
        rel = os.path.relpath(dirpath, new)
        odir = os.path.join(old, rel)
        names = set(dirnames) | set(filenames)
        if os.path.isdir(odir) and not os.path.islink(odir):
            for n in set(os.listdir(odir)) - names:
                q = os.path.join(odir, n)
                if os.path.isdir(q) and not os.path.islink(q):
                    shutil.rmtree(q)
                else:
                    os.remove(q)
                changed += 1
        for n in list(dirnames) + filenames:
            a, b = os.path.join(dirpath, n), os.path.join(odir, n)
            if os.path.islink(a):
                if not (os.path.islink(b) and os.readlink(b) == os.readlink(a)):
                    if os.path.lexists(b):
                        shutil.rmtree(b) if (os.path.isdir(b) and not os.path.islink(b)) else os.remove(b)
                    os.symlink(os.readlink(a), b)
                    changed += 1
                if n in dirnames:
                    dirnames.remove(n)  # do not descend into symlinked dirs
            elif os.path.isdir(a):
                if os.path.lexists(b) and (os.path.islink(b) or not os.path.isdir(b)):
                    os.remove(b)
                os.makedirs(b, exist_ok=True)
            else:
                with open(a, "rb") as f:
                    data = f.read()
                same = False
                if os.path.isfile(b) and not os.path.islink(b):
                    with open(b, "rb") as f:
                        same = f.read() == data
                if not same:
                    if os.path.lexists(b):
                        os.remove(b)
                    with open(b, "wb") as f:
                        f.write(data)
                    changed += 1
    return changed


def main(argv):
    src = os.path.abspath(argv[1] if len(argv) > 1 else os.path.join(ROOT, "third_party", "CnC_Red_Alert"))
    final = os.path.abspath(argv[2] if len(argv) > 2 else os.path.join(ROOT, "build", "ra-src"))
    dest = final + ".new"  # built here, then only changed files are synced to final (keeps mtimes for ninja)
    index, spellings, files = {}, set(), 0
    origin = {}  # (folder in src, file name) -> real path, for files restored from src/ra-missing
    overlay = os.path.join(ROOT, "src", "ra-missing")
    for dirpath, dirnames, filenames in os.walk(src):
        dirnames[:] = [d for d in dirnames if d != ".git"]
        index[dirpath] = {n.upper(): n for n in dirnames + filenames}
        for f in filenames:
            if f.lower().endswith(EXTS):
                with open(os.path.join(dirpath, f), "rb") as fh:
                    for m in INC.finditer(fh.read()):
                        spellings.add(m.group(1).decode("latin-1").strip())
    if os.path.isdir(overlay):
        for dirpath, _, filenames in os.walk(overlay):
            target_dir = os.path.join(src, os.path.relpath(dirpath, overlay))
            for f in filenames:
                index.setdefault(target_dir, {})[f.upper()] = f
                origin[(target_dir, f)] = os.path.join(dirpath, f)
                with open(os.path.join(dirpath, f), "rb") as fh:
                    for m in INC.finditer(fh.read()):
                        spellings.add(m.group(1).decode("latin-1").strip())
    if os.path.exists(dest):
        shutil.rmtree(dest)
    links = copies = 0
    for dirpath, names in index.items():
        out = os.path.join(dest, os.path.relpath(dirpath, src))
        os.makedirs(out, exist_ok=True)
        made = set()
        for up, real in names.items():
            path = origin.get((dirpath, real), os.path.join(dirpath, real))
            if os.path.isdir(path):
                continue
            with open(path, "rb") as fh:
                data = fh.read()
            if real.lower().endswith(EXTS):
                cut = data.find(b"\x1a")
                if cut >= 0:
                    data = data[:cut]
                    copies += 1
            with open(os.path.join(out, real), "wb") as fh:
                fh.write(data)
            made.add(real)
            files += 1
            for name in {real.lower(), real.upper()} - made:
                os.symlink(real, os.path.join(out, name))
                made.add(name)
                links += 1
        # directories under other spellings (<vqm32/all.h>)
        for up, real in names.items():
            if os.path.isdir(os.path.join(dirpath, real)):
                for name in {real.lower(), real.upper()} - {real}:
                    if name not in names.values():
                        os.symlink(real, os.path.join(out, name))
        # every include spelling that resolves from this folder (a single file name, also with '\')
        for sp in spellings:
            if "/" in sp:
                continue
            target = resolve(dirpath, sp, index)
            if target and sp not in made:
                os.symlink(os.path.relpath(os.path.join(dest, os.path.relpath(target, src)), out),
                           os.path.join(out, sp))
                made.add(sp)
                links += 1
    patch_dir = os.path.join(ROOT, "patches", "CnC_Red_Alert")
    patches = sorted(f for f in os.listdir(patch_dir) if f.endswith(".patch")) if os.path.isdir(patch_dir) else []
    for pf in patches:
        r = subprocess.run(["patch", "-p1", "-s", "--no-backup-if-mismatch", "-d", dest, "-i", os.path.join(patch_dir, pf)],
                           capture_output=True, text=True)
        if r.returncode:
            print(f"patch FAILED: {pf}\n{r.stdout}{r.stderr}")
            return 1
    changed = sync(dest, final)
    shutil.rmtree(dest)
    print(f"{files} files ({copies} without DOS EOF byte), {links} other spellings, {len(patches)} patches "
          f"-> {os.path.relpath(final, ROOT)} ({changed} changed)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
