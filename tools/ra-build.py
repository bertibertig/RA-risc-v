#!/usr/bin/env python3
"""
Generate the Ninja build of Red Alert for one target and language.

    tools/ra-build.py --target host|rv32 --lang de|en      -> build/<target>-<lang>/build.ninja

Sources:
  - every C/C++ object of the original Win95 build (build/inventory.csv from tools/inventory.py), compiled
    from the prepared source build/ra-src (tools/ci-mirror.py), minus src/build/omit.txt;
  - the port's own code: src/asm (C versions of the assembly), src/plat (platform layer), src/compat.
Compiler settings follow the original makefile (/j signed char, WIN32, language define) plus the GCC
compatibility layer (src/compat/watcom_gcc.h, src/compat/include). Include search like Watcom: "..." finds
the source's own folder first, <...> only the component's include folders.

host: 32-bit x86 Linux executable (g++ -m32), the reference build and the place to debug.
rv32: bare-metal RV32 ELF for the VP (riscv64-elf-g++, bsp/) - from M4 on.
"""
import argparse
import fnmatch
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MIRROR = os.path.join(ROOT, "build", "ra-src")
COMPAT = os.path.join(ROOT, "src", "compat")

LANG_DEFS = {"de": "-DGERMAN=1", "en": "-DENGLISH=1"}
TARGETS = {
    "host": {"cxx": "g++", "ar": "ar", "arch": "-m32", "opt": "-O1 -g", "ldflags": "-m32 -g", "libs": "-lm -lpthread"},
    "rv32": {"cxx": "riscv64-elf-g++", "ar": "riscv64-elf-ar", "arch": "-march=rv32imafdc -mabi=ilp32f -mcmodel=medany", "opt": "-O2 -g",
             "ldflags": "", "libs": ""},
}
# original code: old C++ dialect, warnings off (the 1996 code triggers thousands)
RA_FLAGS = "-std=gnu++14 -fpermissive -fsigned-char -funsigned-bitfields -w -fno-strict-aliasing -DWIN32=1 -D_WIN32=1"
# backends (src/plat/host, src/plat/rv32): no game headers, no compatibility header, modern C++
PLAIN_FLAGS = "-std=gnu++17 -Wall -Wextra -Wno-unused-parameter"
# WIN32LIB/TIMER/TIMERINI.CPP defines TickCount/CountDown as library timers; the game (CODE/GLOBALS.CPP) defines
# its own TickCount of another type. Watcom's linker kept the game's and only warned, so library code (palette
# fades) used an object of the wrong type. Here the library keeps its own, under another name.
LIB_DEFS = "-DTickCount=WWLib_TickCount -DCountDown=WWLib_CountDown"
# single files that need a define of their own
FILE_DEFS = {
    # the Westwood Online strings are all inside "#ifdef WOLAPI_INTEGRATION", but a few (draw offers,
    # Aftermath/Counterstrike mission lists) are used by the normal game too: build the strings only
    "CODE/WOLSTRNG.CPP": "-DWOLAPI_INTEGRATION",
}
# our code: normal warnings
OWN_FLAGS = "-std=gnu++17 -DRA_OWN_CODE=1 -fpermissive -fsigned-char -funsigned-bitfields -Wall -Wno-unused-function -Wno-unknown-pragmas -fno-strict-aliasing -DWIN32=1 -D_WIN32=1"


def read_omit():
    pats = []
    for line in open(os.path.join(ROOT, "src", "build", "omit.txt")):
        line = line.split("#")[0].strip()
        if line:
            pats.append(line.upper())
    return pats


def include_flags(src_rel):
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
    return " ".join([f"-iquote {comp_dir}"] + [f"-I{d}" for d in paths])


def own_include_flags(rel):
    """Our own code sees the game's headers like the original component it belongs to:
    src/asm/win32lib/... (C versions of WIN32LIB assembly) like WIN32LIB, everything else like CODE.
    Watcom rule: a header of the component itself comes first (CODE/MOUSE.H shadows WIN32LIB's mouse.h)."""
    if rel.startswith("asm/win32lib/"):
        paths = [os.path.join(COMPAT, "include"), os.path.join(MIRROR, "WIN32LIB", "INCLUDE")]
    else:
        paths = [os.path.join(COMPAT, "include"), os.path.join(MIRROR, "WIN32LIB", "INCLUDE"),
                 os.path.join(MIRROR, "WINVQ", "INCLUDE")]
        # CODE only for "..." (Watcom: <mouse.h> is WIN32LIB's, "mouse.h" the game's)
        return f"-iquote {os.path.join(MIRROR, 'CODE')} " + " ".join(f"-isystem {d}" for d in paths)
    # -isystem: the 1996 headers would drown our own warnings
    return " ".join(f"-isystem {d}" for d in paths)


def ninja_escape(p):
    return p.replace("$", "$$").replace(" ", "$ ").replace(":", "$:")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--target", default="host", choices=TARGETS)
    ap.add_argument("--lang", default="de", choices=LANG_DEFS)
    args = ap.parse_args()
    t = TARGETS[args.target]
    out = os.path.join(ROOT, "build", f"{args.target}-{args.lang}")
    os.makedirs(out, exist_ok=True)

    csv = os.path.join(ROOT, "build", "inventory.csv")
    if not os.path.exists(csv):
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "inventory.py")], check=True)
    omit = read_omit()
    units, omitted, asm = [], [], []
    for line in open(csv).read().splitlines()[1:]:
        comp, obj, src = line.split(",")
        key = f"{comp}/{obj}".upper()
        if any(fnmatch.fnmatch(key, p) for p in omit):
            omitted.append(key)
            continue
        if not src:
            continue
        if src.upper().endswith(".ASM"):
            asm.append(src)
            continue
        units.append(src)

    own = []
    for sub in ("compat", "asm", "plat"):
        d = os.path.join(ROOT, "src", sub)
        if os.path.isdir(d):
            for dirpath, _, files in os.walk(d):
                for f in sorted(files):
                    if f.endswith((".cpp", ".c")) and not (args.target == "host" and "/rv32/" in dirpath + "/") \
                            and not (args.target == "rv32" and "/host/" in dirpath + "/"):
                        own.append(os.path.join(dirpath, f))

    cxx = f"{t['cxx']} {t['arch']}"
    lines = [
        "# generated by tools/ra-build.py - do not edit",
        f"cxx = {cxx}",
        f"opt = {t['opt']}",
        f"raflags = {RA_FLAGS} {LANG_DEFS[args.lang]} -include {COMPAT}/watcom_gcc.h",
        f"ownflags = {OWN_FLAGS} {LANG_DEFS[args.lang]} -I{ROOT}/src -include {COMPAT}/watcom_gcc.h",
        f"plainflags = {PLAIN_FLAGS}",
        f"ldflags = {t['ldflags']}",
        f"libs = {t['libs']}",
        "rule cxx_ra",
        "  command = LC_ALL=C $cxx $opt $raflags $defs $inc -MMD -MF $out.d -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CXX $in",
        "rule cxx_own",
        "  command = LC_ALL=C $cxx $opt $ownflags $inc -MMD -MF $out.d -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CXX $in",
        "rule ar",
        "  command = rm -f $out && " + t["ar"] + " crs $out @$out.rsp",
        "  rspfile = $out.rsp",
        "  rspfile_content = $in",
        "  description = AR $out",
        "rule cxx_plain",
        "  command = LC_ALL=C $cxx $opt $plainflags -MMD -MF $out.d -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CXX $in",
        "rule link",
        "  command = LC_ALL=C $cxx $ldflags -o $out @$out.rsp $libs",
        "  rspfile = $out.rsp",
        "  rspfile_content = $in",
        "  description = LINK $out",
        "",
    ]
    # Like the original: the game's own objects (CODE, our code) are linked directly; the Westwood library
    # (WIN32LIB, incl. our C versions of its assembly) is a static library, so a library file is only used
    # when the game does not define the symbol itself (CODE/KEY.CPP replaces WIN32LIB's keyboard, ...).
    objs, libobjs = [], []
    for src in units:
        o = os.path.join(out, "obj", src.replace("/", "_") + ".o")
        (objs if src.startswith("CODE/") else libobjs).append(o)
        lines.append(f"build {ninja_escape(o)}: cxx_ra {ninja_escape(os.path.join(MIRROR, src))}")
        lines.append(f"  inc = {include_flags(src)}")
        if src.startswith("WIN32LIB/"):
            lines.append(f"  defs = {LIB_DEFS}")
        elif src in FILE_DEFS:
            lines.append(f"  defs = {FILE_DEFS[src]}")
    for src in own:
        rel = os.path.relpath(src, os.path.join(ROOT, "src"))
        o = os.path.join(out, "obj", "own_" + rel.replace("/", "_") + ".o")
        (libobjs if rel.startswith("asm/win32lib/") else objs).append(o)
        if rel.startswith(("plat/host/", "plat/rv32/")):
            lines.append(f"build {ninja_escape(o)}: cxx_plain {ninja_escape(src)}")
        else:
            lines.append(f"build {ninja_escape(o)}: cxx_own {ninja_escape(src)}")
            inc = own_include_flags(rel)
            if '"function.h"' in open(src, errors="replace").read():
                inc += " -w"   # includes the whole game: its 1996 headers would flood the warnings
            lines.append(f"  inc = {inc}")
    exe = os.path.join(out, "ra" if args.target == "host" else "ra.elf")
    lib = os.path.join(out, "win32lib.a")
    lines.append(f"build {ninja_escape(lib)}: ar {' '.join(ninja_escape(o) for o in libobjs)}")
    lines.append(f"build {ninja_escape(exe)}: link {' '.join(ninja_escape(o) for o in objs)} {ninja_escape(lib)}")
    lines.append(f"build objs: phony {' '.join(ninja_escape(o) for o in objs + libobjs)}")
    lines.append(f"default {ninja_escape(exe)}")
    with open(os.path.join(out, "build.ninja"), "w") as f:
        f.write("\n".join(lines) + "\n")
    with open(os.path.join(out, "sources.txt"), "w") as f:
        f.write("# original objects left out (src/build/omit.txt)\n" + "\n".join(omitted) +
                "\n# original assembly (replaced by src/asm)\n" + "\n".join(asm) + "\n")
    print(f"{args.target}-{args.lang}: {len(units)} original C/C++ files, {len(own)} own files, "
          f"{len(omitted)} objects left out, {len(asm)} assembly files to replace -> {os.path.relpath(out, ROOT)}/build.ninja")
    return 0


if __name__ == "__main__":
    sys.exit(main())
