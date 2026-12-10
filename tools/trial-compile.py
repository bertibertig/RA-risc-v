#!/usr/bin/env python3
"""
Trial compile (M1): how far is the 1996 source from compiling with GCC?

    tools/trial-compile.py [--lang de|en] [--compiler "g++ -m32"] [--jobs N] [--only REGEX] [--keep-going]
                           [--out docs/results/m1-compile-trial.md]

Compiles every C/C++ file of the original Win95 build (list from tools/inventory.py, build/inventory.csv)
with -fsyntax-only through the case-insensitive mirror (tools/ci-mirror.py, build/ra-src), the compat
header src/compat/watcom_gcc.h and the stub system headers in src/compat/include. Writes per-file results
to build/trial/<file>.log and a summary (pass rate per component, the most common first errors).
Defaults to the host's 32-bit g++ (same pointer size as the RV32 target, fast); use
--compiler riscv64-elf-g++ to check the target compiler.
"""
import argparse
import collections
import concurrent.futures as cf
import os
import re
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MIRROR = os.path.join(ROOT, "build", "ra-src")
COMPAT = os.path.join(ROOT, "src", "compat")

DEFS = ["-DWIN32=1", "-D_WIN32=1"]
LANG_DEFS = {"de": ["-DGERMAN=1"], "en": ["-DENGLISH=1"]}
FLAGS = ["-fsyntax-only", "-std=gnu++14", "-fpermissive", "-fsigned-char", "-funsigned-bitfields", "-w", "-fmax-errors=50"]
RV32 = ["-march=rv32imafdc", "-mabi=ilp32f"]


def include_dirs(src_rel):
    """Watcom's search rules: "..." finds the source's own folder first (-iquote), <...> only the /i= paths
    of that component's makefile (CODE: WIN32LIB/INCLUDE, WINVQ/INCLUDE; libraries: their INCLUDE folder).
    Our stub and replacement headers come first, like Watcom's own h/nt folder did."""
    comp_dir = os.path.join(MIRROR, os.path.dirname(src_rel))
    top = src_rel.split("/")[0]
    paths = [os.path.join(COMPAT, "include")]
    if top == "WINVQ":
        paths += [os.path.join(MIRROR, "WINVQ", "INCLUDE"), os.path.join(MIRROR, "WINVQ", "INCLUDE", "VQA32"),
                  os.path.join(MIRROR, "WINVQ", "INCLUDE", "VQM32")]
    else:
        paths += [os.path.join(MIRROR, "WIN32LIB", "INCLUDE")]
        if top == "CODE":
            paths += [os.path.join(MIRROR, "WINVQ", "INCLUDE")]
    return [f"-iquote{comp_dir}"] + [f"-I{d}" for d in paths]


def classify(msg):
    """Short category for an error message."""
    m = re.search(r"fatal error: ([^:]+): No such file", msg)
    if m:
        return f"missing header {os.path.basename(m.group(1))}"
    rules = [
        (r"was not declared in this scope|has not been declared|does not name a type|is not a member of|not declared", "undeclared identifier/type"),
        (r"expected .* before|expected unqualified-id|expected primary-expression|expected .;.", "syntax (Watcom dialect)"),
        (r"redefinition|conflicting declaration|redeclared", "redefinition / conflicting declaration"),
        (r"invalid conversion|cannot convert|invalid cast|narrowing", "type conversion"),
        (r"(asm|__asm|_asm)", "inline assembly"),
        (r"#pragma", "pragma"),
        (r"ambiguous|no matching function|call of overloaded", "overload resolution"),
        (r"incomplete type", "incomplete type"),
        (r"for-scope|for' scope|name lookup of", "old for-scope"),
    ]
    for pat, cat in rules:
        if re.search(pat, msg):
            return cat
    return "other"


def compile_one(args, src_rel, comp):
    src = os.path.join(MIRROR, src_rel)
    cxx = shlex.split(args.compiler)
    is_c = src_rel.upper().endswith(".C")
    cmd = cxx + (["-x", "c++"] if is_c else []) + FLAGS + DEFS + LANG_DEFS[args.lang] + \
        (RV32 if "riscv" in cxx[0] else []) + ["-include", os.path.join(COMPAT, "watcom_gcc.h")] + \
        include_dirs(src_rel) + [src]
    p = subprocess.run(cmd, cwd=os.path.dirname(src), capture_output=True, text=True, errors="replace",
                       env=dict(os.environ, LC_ALL="C", LANG="C"))
    log = os.path.join(ROOT, "build", "trial", args.lang, src_rel.replace("/", "_") + ".log")
    os.makedirs(os.path.dirname(log), exist_ok=True)
    with open(log, "w") as f:
        f.write(" ".join(shlex.quote(c) for c in cmd) + "\n\n" + p.stderr)
    errors = [l for l in p.stderr.splitlines() if ": error: " in l or ": fatal error: " in l]
    first = errors[0] if errors else ""
    first_msg = first.split("error: ", 1)[-1] if first else ""
    return comp, src_rel, p.returncode == 0, len(errors), first, classify(first) if first else "", first_msg


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lang", default="de", choices=["de", "en"])
    ap.add_argument("--compiler", default="g++ -m32")
    ap.add_argument("--jobs", type=int, default=os.cpu_count())
    ap.add_argument("--only", default=None)
    ap.add_argument("--out", default=os.path.join(ROOT, "docs", "results", "m1-compile-trial.md"))
    args = ap.parse_args()

    csv = os.path.join(ROOT, "build", "inventory.csv")
    if not os.path.exists(csv):
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "inventory.py")], check=True)
    if not os.path.isdir(MIRROR):
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "ci-mirror.py")], check=True)
    units = []
    for line in open(csv).read().splitlines()[1:]:
        comp, obj, src = line.split(",")
        if src and src.upper().endswith((".CPP", ".C")) and (not args.only or re.search(args.only, src)):
            units.append((comp, src))

    with cf.ThreadPoolExecutor(args.jobs) as ex:
        results = list(ex.map(lambda u: compile_one(args, u[1], u[0]), units))

    per = collections.OrderedDict()
    cats = collections.Counter()
    first_msgs = collections.Counter()
    all_undeclared = collections.Counter()
    for comp, src, ok, nerr, first, cat, msg in results:
        st = per.setdefault(comp, [0, 0])
        st[0] += 1
        st[1] += ok
        if not ok:
            cats[cat] += 1
            first_msgs[re.sub(r"\d+", "N", msg)[:110]] += 1
    for comp, src, ok, *_ in results:
        if not ok:
            log = os.path.join(ROOT, "build", "trial", args.lang, src.replace("/", "_") + ".log")
            for m in re.finditer(r"error: .([\w:]+). (?:was not declared|does not name a type|has not been declared)", open(log).read()):
                all_undeclared[m.group(1)] += 1
    n_ok = sum(r[2] for r in results)

    o = [f"# M1 compile trial ({args.lang}, `{args.compiler}`)\n",
         "Generated by `tools/trial-compile.py`: every C/C++ file of the original Win95 build, compiled with "
         "`-fsyntax-only -std=gnu++14 -fpermissive -fsigned-char` through the case-insensitive mirror, "
         "`src/compat/watcom_gcc.h` and the stub headers in `src/compat/include`. Logs: `build/trial/`.\n",
         f"**{n_ok} of {len(results)} files pass** the syntax check.\n",
         "## Per component\n", "| Component | files | pass |", "|---|---|---|"]
    for comp, (n, k) in per.items():
        o.append(f"| {comp} | {n} | {k} |")
    o += ["", "## First error per failing file, by category\n", "| Category | files |", "|---|---|"]
    for cat, n in cats.most_common():
        o.append(f"| {cat} | {n} |")
    o += ["", "## Most common first errors\n", "| Error (numbers as N) | files |", "|---|---|"]
    for msg, n in first_msgs.most_common(25):
        o.append(f"| `{msg.replace('|', '/')}` | {n} |")
    o += ["", "## Most common undeclared names (all errors)\n", "| Name | errors |", "|---|---|"]
    for name, n in all_undeclared.most_common(40):
        o.append(f"| `{name}` | {n} |")
    o.append("")
    with open(args.out, "w") as f:
        f.write("\n".join(o))
    print(f"{n_ok}/{len(results)} pass -> {os.path.relpath(args.out, ROOT)}")
    for cat, n in cats.most_common(10):
        print(f"  {n:4} {cat}")
    for msg, n in first_msgs.most_common(15):
        print(f"  {n:4} {msg}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
