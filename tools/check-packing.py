#!/usr/bin/env python3
"""
Check that structure packing (#pragma pack(1) at the end of src/compat/watcom_gcc.h) reaches only the game.

The pragma stays in force for the rest of each source file. That is right for the game's own structures (Watcom
/zp1), but a C/C++ library header first read after it would get packed structures that no longer match the
library. watcom_gcc.h therefore includes every library header the game uses first. This tool compiles every
source of a build (build/<target>-<lang>/build.ninja) with -H and reports library headers that are read only
after watcom_gcc.h for the first time, i.e. whose structures would be packed (a header already read before only
returns through its include guard). Expected output: "0 files read library headers under #pragma pack".
"""
import os
import re
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main(argv):
    build = os.path.join(ROOT, "build", argv[1] if len(argv) > 1 else "host-de")
    cmds = subprocess.run(["ninja", "-C", build, "-t", "commands", "objs"], capture_output=True, text=True,
                          check=True).stdout.splitlines()
    bad = {}
    baseline = None
    for cmd in cmds:
        if "watcom_gcc.h" not in cmd:
            continue
        cmd = cmd.replace("LC_ALL=C ", "")
        cmd = re.sub(r" -MMD -MF \S+", "", cmd)
        cmd = re.sub(r" -c (\S+) -o \S+", r" -fsyntax-only \1", cmd)
        src = cmd.split(" -fsyntax-only ")[1].split()[0]
        if baseline is None:
            # -H does not list what the forced -include reads: include watcom_gcc.h normally once instead
            probe = os.path.join(build, "packing-probe.cpp")
            with open(probe, "w") as f:
                f.write('#include "' + os.path.join(ROOT, "src", "compat", "watcom_gcc.h") + '"\n')
            pcmd = re.sub(r"-include \S+watcom_gcc.h", "", cmd).replace(src, probe)
            pout = subprocess.run(shlex.split(pcmd) + ["-H"], capture_output=True, text=True).stderr.splitlines()
            baseline = {os.path.realpath(m.group(1)) for m in (re.match(r"^\.+ (\S+)$", l) for l in pout) if m}
        out = subprocess.run(shlex.split(cmd) + ["-H"], capture_output=True, text=True).stderr.splitlines()
        after = True
        seen = set(baseline)
        for line in out:
            m = re.match(r"^(\.+) (\S+)$", line)
            if not m:
                continue
            depth, path = len(m.group(1)), m.group(2)
            if os.path.realpath(path) not in seen and \
                    not path.startswith((os.path.join(ROOT, "build"), os.path.join(ROOT, "src"))):
                bad.setdefault(os.path.relpath(src, ROOT), []).append(path)
    for src, hdrs in sorted(bad.items()):
        print(f"{src}: {', '.join(sorted(set(hdrs)))}")
    print(f"{len(bad)} files read library headers under #pragma pack")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
