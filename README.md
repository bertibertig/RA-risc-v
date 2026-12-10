# Command & Conquer: Red Alert on Bare-Metal RISC-V VP++

Port of *Command & Conquer: Red Alert* (Westwood, 1996) to run bare-metal on the `linux32-sc-vp` platform of
[RISC-V VP++](https://github.com/ics-jku/riscv-vp-plusplus), with VNC display/input and the PCM audio device
from the Unreal port. Fourth port after Quake ([quake-riscv-vpp](https://github.com/bertibertig/quake-riscv-vpp)),
Unreal and Ultima Underworld ([ultima-underworld-risc-v](https://github.com/bertibertig/ultima-underworld-risc-v)).

The game code is the original 1996 source released by EA:
[electronicarts/CnC_Red_Alert](https://github.com/electronicarts/CnC_Red_Alert). This project replaces its
DirectX/Windows layer with a bare-metal one and its x86 assembly with C/C++.

- Plan: [plan.md](plan.md) · feasibility: [FINDINGS.md](FINDINGS.md)
- Progress: [docs/milestones.md](docs/milestones.md) · todo: [docs/todo.md](docs/todo.md) · process log: [docs/process.md](docs/process.md)
- How it works: [docs/implementation.md](docs/implementation.md) · optimisations: [docs/optimization.md](docs/optimization.md)
- Performance history: [docs/results/perf-history.md](docs/results/perf-history.md) · playtest checklist: [docs/playtest.md](docs/playtest.md)

## Status

M2 done: the 32-bit Linux reference build reaches the main menu in German and English
(`make run-host RA_LANG=de|en`), with keyboard and mouse; sound and movies are still off. All 254 kept
game and library files compile for the host and for RV32; the 47 assembly files are C++. Next: a playable
host build with sound (M3), then the RV32 build on the VP (M4–M7).

![German main menu on the host build](docs/screenshots/m2-host-title-de.png)

## Dependencies

Same as the earlier ports (see the [Quake README](https://github.com/bertibertig/quake-riscv-vpp#dependencies)
for the full package lists): a C++ compiler, CMake, Boost, libvncserver, nlohmann-json (to build VP++),
the bare-metal RISC-V toolchain with newlib and libstdc++ (`riscv64-elf-gcc`, `riscv64-elf-newlib`), Python 3
with Pillow, a VNC viewer, and `7z` to read CD images.

```bash
sudo pacman -S --needed base-devel git cmake python python-pillow boost boost-libs libvncserver nlohmann-json \
    riscv64-elf-gcc riscv64-elf-newlib riscv64-elf-binutils tigervnc p7zip \
    ninja lib32-glibc lib32-gcc-libs   # host build (32-bit, -m32)
```

## Getting started

```bash
git clone --recursive https://github.com/bertibertig/RA-risc-v.git
cd RA-risc-v
make vp                                   # build RISC-V VP++ with the project patches (several minutes)
make run-hello                            # bring-up test on the VP (VNC on localhost:5900)
make run-cxxtest                          # C++ runtime test on the VP (prints PASS)
scripts/setup-game.sh --lang de          # German game (default source: the Bottles install) → data/ra-de
scripts/setup-game.sh --lang en          # English game (default source: the second Bottles install) → data/ra-en
make check-data RA_LANG=de                # check the data: archives readable, language as expected
make trial RA_LANG=de                     # prepare the source (build/ra-src) and syntax-check every file
make host RA_LANG=de                      # 32-bit Linux reference build → build/host-de/ra (needs ninja and the 32-bit libraries)
make run-host RA_LANG=de                  # run it headless: screenshots (PPM) in build/shots-de/
```

Exit the VP with `Ctrl-a` followed by `Ctrl-x`.

## Game data and languages (not in the repository)

The port supports the **German** ("Alarmstufe Rot") and the **English** version. Each has its own data folder
and its own build, chosen with `RA_LANG=de` (default) or `RA_LANG=en`:

| Language | Data folder | Source |
|---|---|---|
| German | `data/ra-de/` | installed game, by default the Bottles install `~/.local/share/bottles/bottles/Command-and-Conquer---Alarmstufe-Rot/drive_c/Games/Command and Conquer Red Alert` |
| English | `data/ra-en/` | installed game, by default the Bottles install `~/.local/share/bottles/bottles/Command-and-Conquer---Alarmstufe-Rot/drive_c/Games/Command and Conquer Red Alert-english` |

`scripts/setup-game.sh --lang de|en [source]` copies the game into the data folder (game folders whole,
from a CD only the MIX files; another folder or CD image can be given as `source`) and runs `tools/check-data.py`, which opens every archive the game needs and
recognises the language from the text table. `data/` is ignored by git: the copyrighted game data is never
committed. For the VP the data is packed into an image under `build/`.

## Layout

```
RA-risc-v/
├── README.md, plan.md, FINDINGS.md   overview, plan with decisions, feasibility study
├── LICENSE                           GPL v3 (as the Red Alert source)
├── Makefile                          host build (host, run-host), RV32 builds (hello, cxxtest, later ra), VP build, game data, ra-src/inventory/trial, RA_LANG=de|en
├── src/
│   ├── compat/watcom_gcc.h           Watcom C++ → GCC (keywords, C library extras, bool, min/max, BIG_ENDIAN)
│   ├── compat/include/               stub system headers: windows.h, ddraw.h, dsound.h, dos.h, winsock.h, Greenleaf …
│   ├── ra-missing/CODE/              files missing from the EA release: PALETTE.H/.CPP, PHONE.H, PCX.H
│   ├── build/omit.txt                original objects the port leaves out (network, Westwood Online, modem …), with reasons
│   ├── asm/                          C++ versions of the x86 assembly routines
│   │   ├── win32lib/                 Westwood library: blits, lines, shapes, fonts, LCW/audio decompression, palette …
│   │   └── code/                     game: JSHELL.H helpers, LCW compression, CPU id, coordinates …
│   └── plat/                         platform layer (Windows/DirectX imitation)
│       ├── plat.h                    interface to the machine: screen, palette, input, clock, timer
│       ├── win32.cpp                 window + message queue, keyboard/mouse state, timeSetEvent, locks
│       ├── ddraw.cpp                 DirectDraw over RAM surfaces; the primary surface is the screen
│       ├── dsound.cpp                DirectSound (no driver yet: silent)
│       ├── files.cpp                 Win32/DOS file calls, case-insensitive paths without drive letters
│       ├── crt.cpp                   Watcom C library extras: itoa, _splitpath, _makepath …
│       ├── stubs.cpp                 left-out parts (modem, Internet, IPX, DDE, VQA until L6): "not available"
│       ├── layout_check.cpp          D7: sizes of file-format structures (MIX, PCX, AUD …)
│       ├── main.cpp                  main(): platform start, data folder, the game's WinMain
│       └── host/host.cpp             32-bit Linux backend: headless, PPM screenshots, scripted input, timer thread
├── patches/CnC_Red_Alert/            numbered fixes to the 1996 source (applied in build/ra-src, never in the submodule)
├── tools/
│   ├── mix.py                        read MIX archives (encrypted and nested): list, extract, tree
│   ├── mix-names.txt                 known file names (archives store only CRC ids)
│   ├── check-data.py                 check a data folder: archives readable, language (de/en), SHA-256
│   ├── inventory.py                  original build: files, assembly routines, Windows/DirectX use
│   ├── ci-mirror.py                  prepare the source for GCC in build/ra-src (names, EOF bytes, restored files, patches)
│   ├── ra-patch.sh                   save an edit in build/ra-src as the next patch
│   ├── trial-compile.py              syntax-check every file of the original build, summary of errors
│   ├── ra-build.py                   Ninja build for --target host|rv32 --lang de|en (build/<target>-<lang>/)
│   ├── fix-for-scope.py              hoist old-style for-loop variables from compiler errors (made patch 0005)
│   ├── check-packing.py              D7: no system header may be read under the game's #pragma pack(1)
│   ├── cc1.sh                        trial-compile one original file with all errors
│   └── cc-own.sh                     compile one file of src/ exactly as the build does
├── apps/
│   ├── hello/main.c                  bring-up test: UART, framebuffer test pattern, keys/pointer echo
│   └── cxxtest/main.cpp              C++ runtime test: global constructors, new/delete, virtual calls
├── bsp/                              bare-metal board support (no OS), from the UW1/Unreal ports
│   ├── crt0.S                        start: stack, .bss, constructors, main
│   ├── bsp.c / bsp.h / platform.h    UART, timers, VNC framebuffer and input, power-off
│   ├── syscalls.c / posix.c          newlib system calls, POSIX bits (dirs, chdir, rename …)
│   ├── mramfs.c / mramfs.h           read-only file system over the data image in MRAM, RAM copy-on-write
│   ├── trap.c                        trap handler (prints the cause)
│   ├── link.ld                       memory layout
│   └── include/                      dirent.h, utime.h for newlib
├── patches/riscv-vp-plusplus/        VP++: 0001 region profiler, 0002 palette blitter, 0003 PCM audio device,
│                                     0004 blitter 16-bit mode, 0005 blitter response status
├── scripts/
│   ├── setup-game.sh                 copy the game into data/ra-de or data/ra-en and check it
│   ├── build-vp.sh / run-vp.sh       apply the VP++ patches and build the VP / run an ELF on it
│   ├── mkimage.py                    data image for the VP's MRAM (read by bsp/mramfs.c)
│   ├── profile.py                    region profile → functions (VP_PROFILE)
│   └── vnc-screenshot.py / vnc-record.py   screenshot / WebM recording over VNC
├── third_party/                      submodules: riscv-vp-plusplus, CnC_Red_Alert (EA source)
└── docs/
    ├── implementation.md             how the port works (for the presentation)
    ├── optimization.md               every optimisation with before/after numbers
    ├── milestones.md, process.md     progress with screenshots/videos, process log
    ├── todo.md, playtest.md          open items, playtest checklist
    ├── ai-usage.md                   how AI was used
    ├── results/                      perf-history.md, m1-inventory.md, m1-compile-trial.md (generated)
    └── screenshots/, videos/         PNG and WebM
```

Not in the repository: `data/` (game data: `ra-de/`, `ra-en/`), `build/` (builds: `host-de/`, `host-en/`,
screenshots `shots-*/`, data images, the prepared source `build/ra-src/`).

## Licence

Red Alert's source is GPL v3 with additional terms (see `third_party/CnC_Red_Alert/LICENSE.md`); this
project's own code is GPL v3 as well. No game data is included; you must own the game (or use EA's
freeware release).
