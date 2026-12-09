#!/usr/bin/env python3
"""
Inventory of the original Win95 build of Red Alert (M1): which files are built, which of them are
assembly, which routines the assembly provides (and whether the Remastered source has a C/C++ version),
and where the code uses Windows, DirectX, network or inline assembly.

    tools/inventory.py [--remastered PATH] [--out docs/results/m1-inventory.md] [--csv build/inventory.csv]

Sources of truth: CODE/MAKEFILE (OBJECTS + the WIN32 additions, LIBFILES, TECHFILES), WIN32LIB/MAKEFILE
(LIBS) and each library's MAKEFILE (OBJECTS), WINVQ/VQA32 and VQM32 makefiles (vqa32wp.lib, vqm32wp.lib).
"""
import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RA = os.path.join(ROOT, "third_party", "CnC_Red_Alert")

# what the platform layer has to replace, grouped (regexes on the C/C++ source, comments not stripped)
API = collections.OrderedDict([
    ("DirectDraw", r"\b(IDirectDraw\w*|LPDIRECTDRAW\w*|DirectDrawCreate|DDSURFACEDESC|DDSCAPS|DDBLT\w*|DD_OK|DDERR_\w+)\b"),
    ("DirectSound", r"\b(IDirectSound\w*|LPDIRECTSOUND\w*|DirectSoundCreate|DSBUFFERDESC|DSBCAPS\w*|DS_OK|DSERR_\w+)\b"),
    ("Win32 window/messages", r"\b(WinMain|CreateWindow\w*|PeekMessage|GetMessage|DispatchMessage|TranslateMessage|DefWindowProc|ShowWindow|SetCursor|ShowCursor|MessageBox|PostMessage|SendMessage|HWND|WM_[A-Z]+)\b"),
    ("Win32 timer/threads", r"\b(timeSetEvent|timeKillEvent|timeGetTime|GetTickCount|QueryPerformance\w+|CreateThread|Sleep|EnterCriticalSection|LeaveCriticalSection|CRITICAL_SECTION|WaitForSingleObject|CreateEvent)\b"),
    ("Win32 files/registry/memory", r"\b(CreateFile|ReadFile|WriteFile|CloseHandle|SetFilePointer|FindFirstFile|FindNextFile|GetDriveType|GetLogicalDrives|RegOpenKey\w*|RegQueryValue\w*|RegSetValue\w*|RegCloseKey|GlobalAlloc|VirtualAlloc|VirtualLock|GetModuleFileName|_dos_\w+|_chdrive|_getdrive)\b"),
    ("Network (IPX/TCP/WOL/DDE/modem)", r"\b(WSA\w+|socket|closesocket|sendto|recvfrom|ipx\w*|IPX\w*|Wol\w*|WOL\w*|DDE\w*|Greenleaf|PortOpen\w*|HMWaitForOK)\b"),
    ("Inline assembly", r"(\b__asm\b|\b_asm\b|#pragma\s+aux)"),
])

ASM_PROC = re.compile(r"^[ \t]*(?:PROC[ \t]+(\w+)|(\w+)[ \t]+PROC\b|GLOBAL[ \t]+(?:C[ \t]+)?(\w+)[ \t]*:[ \t]*(?:NEAR|FAR|PROC)|PUBLIC[ \t]+(?:C[ \t]+)?(\w+))", re.I | re.M)


def objects_from_makefile(path, var="OBJECTS", win32=True):
    """OBJECTS list of a Watcom makefile, honouring !ifdef WIN32 blocks and 'OBJECTS +='."""
    text = open(path, encoding="latin-1").read()
    out, active_stack, cur = [], [], None
    for raw in text.splitlines():
        line = raw.split("#")[0].rstrip()
        s = line.strip()
        if s.lower().startswith("!ifdef"):
            active_stack.append((s.split()[1].upper() == "WIN32") == win32 if s.split()[1].upper() == "WIN32" else True)
            continue
        if s.lower().startswith("!ifndef"):
            active_stack.append((s.split()[1].upper() != "WIN32") == win32 if s.split()[1].upper() == "WIN32" else True)
            continue
        if s.lower().startswith("!else"):
            if active_stack:
                active_stack[-1] = not active_stack[-1]
            continue
        if s.lower().startswith("!endif"):
            if active_stack:
                active_stack.pop()
            continue
        if not all(active_stack):
            cur = None
            continue
        m = re.match(rf"^\s*{var}\s*(\+?=)\s*&?\s*(.*)$", line, re.I)
        if m:
            cur = var
            rest = m.group(2)
        elif cur and s:
            rest = s
        else:
            cur = None
            continue
        for tok in re.findall(r"[\w.]+\.obj", rest, re.I):
            out.append(tok.upper())
        if not line.rstrip().endswith("&"):
            cur = None
    return out


def find_source(directory, obj):
    """source of an object: in the EA release, else restored in src/ra-missing (same layout)"""
    base = obj[:-4]
    overlay = os.path.join(ROOT, "src", "ra-missing", os.path.relpath(directory, RA))
    for d in (directory, overlay):
        if not os.path.isdir(d):
            continue
        names = {f.upper(): f for f in os.listdir(d)}
        for ext in (".CPP", ".C", ".ASM"):
            if base + ext in names:
                return os.path.join(d, names[base + ext])
    return None


def asm_procs(path):
    text = open(path, encoding="latin-1").read()
    procs = []
    for m in ASM_PROC.finditer(text):
        name = next(g for g in m.groups() if g)
        if name.upper() in ("C", "NEAR", "FAR", "PASCAL") or name in procs:
            continue
        procs.append(name)
    return procs


def remastered_index(path):
    """name -> files in the Remastered source that define a function of that name (C/C++)."""
    defs = collections.defaultdict(set)
    if not path or not os.path.isdir(path):
        return defs
    pat = re.compile(r"^[\w\s\*&:<>,]*?\b(\w+)\s*\([^;{]*\)\s*(?:const\s*)?(?:\{|$)", re.M)
    for dirpath, _, files in os.walk(path):
        for f in files:
            if f.lower().endswith((".cpp", ".c")):
                p = os.path.join(dirpath, f)
                text = open(p, encoding="latin-1").read()
                for m in pat.finditer(text):
                    defs[m.group(1)].add(os.path.relpath(p, path))
    return defs


def collect():
    units = []  # (component, obj, source path or None)
    code = os.path.join(RA, "CODE")
    for var in ("OBJECTS", "LIBFILES", "TECHFILES"):
        for obj in objects_from_makefile(os.path.join(code, "MAKEFILE"), var):
            units.append(("CODE", obj, find_source(code, obj)))
    lib_mk = open(os.path.join(RA, "WIN32LIB", "MAKEFILE"), encoding="latin-1").read()
    libs = re.findall(r"(\w+)\.lib", lib_mk[lib_mk.index("LIBS = "):lib_mk.index("LIBS = ") + 800])
    dirs = {d.upper(): d for d in os.listdir(os.path.join(RA, "WIN32LIB"))}
    for lib in libs:
        if lib.lower() == "win32lib":
            continue
        d = os.path.join(RA, "WIN32LIB", dirs.get(lib.upper(), lib))
        mk = os.path.join(d, "MAKEFILE")
        if not os.path.isfile(mk):
            units.append((f"WIN32LIB/{lib.upper()}", "(no makefile)", None))
            continue
        for obj in objects_from_makefile(mk, "OBJECTS"):
            units.append((f"WIN32LIB/{lib.upper()}", obj, find_source(d, obj)))
    for sub in ("VQA32", "VQM32"):
        d = os.path.join(RA, "WINVQ", sub)
        mk = os.path.join(d, "MAKEFILE")
        if os.path.isfile(mk):
            for obj in objects_from_makefile(mk, "OBJECTS"):
                units.append((f"WINVQ/{sub}", obj, find_source(d, obj)))
    # de-duplicate (some objects are listed twice)
    seen, uniq = set(), []
    for u in units:
        if (u[0], u[1]) not in seen:
            seen.add((u[0], u[1]))
            uniq.append(u)
    return uniq


def lines(path):
    with open(path, encoding="latin-1") as f:
        return sum(1 for _ in f)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--remastered", default=os.path.expanduser("~/Coding/RA2-refs/CnC_Remastered_Collection/REDALERT"))
    ap.add_argument("--out", default=os.path.join(ROOT, "docs", "results", "m1-inventory.md"))
    ap.add_argument("--csv", default=os.path.join(ROOT, "build", "inventory.csv"))
    args = ap.parse_args()

    units = collect()
    rem = remastered_index(args.remastered)
    api_re = {k: re.compile(v) for k, v in API.items()}

    comp_stats = collections.OrderedDict()
    asm_rows, api_rows, missing = [], [], []
    api_tot = collections.Counter()
    api_files = collections.defaultdict(list)
    for comp, obj, src in units:
        st = comp_stats.setdefault(comp, collections.Counter())
        if not src:
            missing.append((comp, obj))
            st["missing"] += 1
            continue
        kind = os.path.splitext(src)[1].upper()
        st[kind] += 1
        st["lines"] += lines(src)
        rel = os.path.relpath(src, RA) if src.startswith(RA) else os.path.relpath(src, os.path.join(ROOT, "src", "ra-missing"))
        if kind == ".ASM":
            procs = asm_procs(src)
            have = [p for p in procs if p in rem]
            asm_rows.append((rel, lines(src), procs, have))
        else:
            text = open(src, encoding="latin-1").read()
            hits = {k: len(r.findall(text)) for k, r in api_re.items()}
            hits = {k: v for k, v in hits.items() if v}
            if hits:
                api_rows.append((rel, hits))
                for k, v in hits.items():
                    api_tot[k] += v
                    api_files[k].append(rel)

    os.makedirs(os.path.dirname(args.csv), exist_ok=True)
    with open(args.csv, "w") as f:
        f.write("component,object,source\n")
        for comp, obj, src in units:
            rel = (os.path.relpath(src, RA) if src.startswith(RA) else
                   os.path.relpath(src, os.path.join(ROOT, "src", "ra-missing"))) if src else ""
            f.write(f"{comp},{obj},{rel}\n")

    n_src = sum(1 for u in units if u[2])
    n_asm = len(asm_rows)
    procs_all = [p for r in asm_rows for p in r[2]]
    procs_have = [p for r in asm_rows for p in r[3]]
    o = []
    o.append("# M1 inventory: what the original Win95 build compiles\n")
    o.append("Generated by `tools/inventory.py` from the original Watcom makefiles (`CODE/MAKEFILE` with `WIN32`, "
             "`WIN32LIB/MAKEFILE` and its libraries, `WINVQ` VQA32/VQM32). Do not edit by hand; rerun the tool.\n")
    o.append(f"**{len(units)} objects**, {n_src} with a source file found, {len(missing)} without; "
             f"**{n_asm} assembly files** with {len(procs_all)} routines, of which {len(procs_have)} have a "
             f"function of the same name in the Remastered source (a C/C++ reference, sometimes with MSVC inline asm).\n")
    o.append("## Per component\n")
    o.append("| Component | C++ | C | ASM | lines | source not found |")
    o.append("|---|---|---|---|---|---|")
    for comp, st in comp_stats.items():
        o.append(f"| {comp} | {st['.CPP']} | {st['.C']} | {st['.ASM']} | {st['lines']:,} | {st['missing']} |")
    o.append("")
    o.append("## Assembly to replace\n")
    o.append("Routine names marked **bold** have a C/C++ function of the same name in the Remastered source.\n")
    o.append("| File | lines | routines |")
    o.append("|---|---|---|")
    for rel, n, procs, have in sorted(asm_rows):
        shown = ", ".join(f"**{p}**" if p in have else p for p in procs) or "(data/tables only)"
        o.append(f"| `{rel}` | {n:,} | {shown} |")
    o.append("")
    o.append("## Windows, DirectX, network and inline assembly in the C/C++ files\n")
    o.append("Counts of matching identifiers (rough: comments and `#ifdef`'d-out code are included).\n")
    o.append("| Group | hits | files |")
    o.append("|---|---|---|")
    for k in API:
        fl = api_files.get(k, [])
        short = ", ".join(f"`{os.path.basename(x)}`" for x in sorted(fl)[:14]) + (f" … (+{len(fl) - 14})" if len(fl) > 14 else "")
        o.append(f"| {k} | {api_tot.get(k, 0)} | {len(fl)}: {short} |")
    o.append("")
    # headers: inline assembly / Watcom register pragmas used by many files
    hdr_rows = []
    for d in ("CODE", "WIN32LIB/INCLUDE", "WINVQ/INCLUDE"):
        dd = os.path.join(RA, d)
        if not os.path.isdir(dd):
            continue
        for f in sorted(os.listdir(dd)):
            if f.upper().endswith(".H"):
                text = open(os.path.join(dd, f), encoding="latin-1").read()
                n = len(api_re["Inline assembly"].findall(text))
                if n:
                    funcs = re.findall(r"#pragma\s+aux\s+(\w+)", text)
                    hdr_rows.append((f"{d}/{f}", n, funcs))
    o.append("## Inline assembly in headers\n")
    o.append("Headers with `#pragma aux` (Watcom inline machine code) or `__asm`; every file that includes them "
             "needs a C version.\n")
    o.append("| Header | hits | functions |")
    o.append("|---|---|---|")
    for h, n, funcs in hdr_rows:
        o.append(f"| `{h}` | {n} | {', '.join(funcs) or '-'} |")
    o.append("")
    if missing:
        o.append("## Objects without a source file in the release\n")
        o.append(", ".join(f"`{c}/{ob}`" for c, ob in missing))
        o.append("")
    with open(args.out, "w") as f:
        f.write("\n".join(o) + "\n")
    print(f"{len(units)} objects, {n_src} sources, {len(missing)} missing, {n_asm} asm files, "
          f"{len(procs_all)} asm routines ({len(procs_have)} in Remastered) -> {os.path.relpath(args.out, ROOT)}")
    for comp, st in comp_stats.items():
        print(f"  {comp:22} cpp={st['.CPP']:3} c={st['.C']:3} asm={st['.ASM']:3} lines={st['lines']:7,} missing={st['missing']}")
    print("missing:", " ".join(f"{c}/{o}" for c, o in missing))
    return 0


if __name__ == "__main__":
    sys.exit(main())
