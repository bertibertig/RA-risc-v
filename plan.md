# Project Plan: Command & Conquer: Red Alert on Bare-Metal RISC-V VP++

Fourth game port after Quake ([quake-riscv-vpp](https://github.com/bertibertig/quake-riscv-vpp)), Unreal
(`unreal-risc-v`) and Ultima Underworld ([ultima-underworld-risc-v](https://github.com/bertibertig/ultima-underworld-risc-v)).
The source is [electronicarts/CnC_Red_Alert](https://github.com/electronicarts/CnC_Red_Alert), the original
1996 source of Red Alert (GPL v3). Game data is never committed (`.gitignore`: `data/`).

Feasibility: [FINDINGS.md](FINDINGS.md).

## Goal

Run Red Alert bare-metal (no OS) on `linux32-sc-vp` of [RISC-V VP++](https://github.com/ics-jku/riscv-vp-plusplus),
on the VNC framebuffer (800×480 RGB565) with VNC keyboard and mouse, **with music and sound effects**, then
measure and speed it up the same way as the earlier ports (simulated vs. wall-clock FPS, profile, software
optimisations, SystemC/TLM accelerators) and compare the four engines.

Success levels (each presentable on its own):

1. **L1:** the game's C++ boots on the VP: MIX files open, rules read, log on the UART.
2. **L2:** title screen and main menu on the VNC framebuffer.
3. **L3:** playable via VNC: first Allied mission and a skirmish map, mouse and keys.
4. **L4:** music and sound effects play (PCM device, live and in videos).
5. **L5:** frame-rate target reached (proposal below), profile, accelerations measured, comparison with the
   other ports.
6. **L6 (optional):** VQA movies (intro, briefings).

Correctness throughout: a **host build** of the same code with the same platform layer is the reference;
recorded input (mouse/keys per game frame, fixed random seed) replays on host and VP and must give the
same **frame hashes** (Quake's method). Every optimisation is checked that way.

## Key facts

| Item | Value |
|---|---|
| Source | EA CnC_Red_Alert `0dc09bb` (submodule `third_party/CnC_Red_Alert`) |
| Game code | `CODE/`: 277 C++ files, ~298k lines (Watcom C++ 10.6); `WIN32LIB/` ~49k lines |
| Assembly to replace | ~12 game + ~60 library asm files (drawing, shapes, LCW, CRC, ADPCM, …) |
| Target | `linux32-sc-vp` (RV32IMAFDC, 1 GiB RAM at `0x80000000`), `riscv64-elf-g++` (newlib + libstdc++, `rv32imafc/ilp32f`) |
| Languages | German (`RA_LANG=de`, default) and English (`RA_LANG=en`): own data folder and own build each (D5) |
| Game data | `data/ra-de/` and `data/ra-en/` (Bottles installs, both checked); `REDALERT.MIX`, `MAIN.MIX`, expansions, loose `.AUD`/`.VQA` |
| Data in the VP | MRAM image at `0x40000000` (`scripts/mkimage.py`, `bsp/mramfs.c`) |
| Display | 640×480 (menus) / 640×400 (game), 8-bit palette → palette blitter SCALE 1 → centred on 800×480 |
| Input | VNC keyboard (`0x12001000`, Linux key codes) and pointer (`0x12000000`, absolute) |
| Reused | `bsp/`, VP++ patches 0001–0005, VNC and profile scripts from the UW1/Unreal ports |

## Architecture

```
            +--------------------- one static RV32 ELF ------------------------+
 Red Alert game C++ (CODE/, WIN32 path, network and DirectX parts left out)    |
   --------------------------------------------------------------------------- |
 WIN32LIB C++ (buffers, shapes, fonts, palette, MIX files, audio mixer)        |
   + our C/C++ versions of every .ASM routine (src/asm/)                       |
   --------------------------------------------------------------------------- |
 platform layer (new, src/plat/): replaces DirectDraw, DirectSound, Windows    |
     flip → palette blitter · VNC keys/pointer → keyboard/mouse classes         |
     60 Hz TickCount from the CLINT · PCM ring for the mixer · files → mramfs   |
   --------------------------------------------------------------------------- |
 newlib + libstdc++ | bsp/ (crt0, trap, timer, mramfs, posix, uart, fb, input)   |
            +------------------------------------------------------------------+
   VP++ (patched): palette blitter 0x13000000, PCM device 0x14000000 → host audio + WAV
```

### Decision D1: the original source, a new platform layer, assembly as C

We build from the 1996 EA source (not from a later community port). The game's C++ stays as unchanged as
possible; changes go into `patches/` (small, reviewable) or behind our own headers. The DirectX/Windows parts
are replaced by a thin platform layer. Each assembly routine gets a C/C++ version (the Remastered source is
the reference for their behaviour), tested against known inputs.

### Decision D2: host build first

The same code with the same platform layer is built for x86-64 Linux first (SDL2 or a headless shim behind
the platform layer). That finds the Watcom→GCC problems, the 32/64-bit issues and the missing asm without
the slow VP turnaround, and becomes the reference for frame hashes and instruction counts. The host build
uses `-m32` if 64-bit pointers cause trouble at first.

### Decision D3: single thread, timer from the CLINT

RA runs its game loop in one thread; Windows only supplied a 60 Hz timer and message pump. On the board
the 60 Hz tick count is derived from `mtime`; keys/pointer and audio are polled at each `Call_Back()` (the
game calls it often, also while waiting). No interrupt-driven code needed at first.

### Decision D4: display and sound

Flip: the hidden 640×480 8-bit page + palette go to the palette blitter (SCALE 1, centred) — the CPU never
writes the RGB565 frame. Sound: Westwood's mixer in `SOUNDIO.CPP` unchanged, its DirectSound buffer replaced
by the PCM device's ring.

### Decision D5: German and English, both always working

The language is decided by the data (text table, speech, movies) and by a compile-time switch in the code
(44 `#ifdef GERMAN` places: dialog layouts, CD names, expansion mission names). So, like the original
makefile, each language is a separate build: `RA_LANG=de|en` selects `-DGERMAN=1` / `-DENGLISH=1`, the
build folder `build/rv32/ra-<lang>/` and the data folder `data/ra-<lang>/`. Every milestone from M2 on is
checked in both languages (screenshots of the menu in each, frame hashes per language). Both data sets are
in place (2026-12-10).

### Decision D6: prepare the source, never edit the submodule

GCC on Linux cannot read the 1996 tree as it is (upper-case file names included in any spelling,
`<sys\stat.h>`, DOS end-of-file bytes, files missing from the release). `tools/ci-mirror.py` builds
`build/ra-src/` from the untouched submodule: a copy of every file without the Ctrl-Z byte, symlinks for
every spelling the code uses, files missing from the EA release restored from `src/ra-missing/` (same
layout), then the numbered patches in `patches/CnC_Red_Alert/` applied in order. `tools/ra-patch.sh`
turns an edit in `build/ra-src` into the next patch. On top come `src/compat/watcom_gcc.h` (force-included:
Watcom keywords and C library extras) and stub system headers in `src/compat/include/` (Windows, DOS,
DirectX, Greenleaf). Include search follows Watcom's rule: `"..."` the source's own folder first
(`-iquote`), `<...>` only the component's include folders.

### Decision D7 (in effect since M2): structure packing as in Watcom (`/zp1`)

The original packs every structure to 1 byte, and the game reads some of them straight from files (shape
and file headers, saves). `-fpack-struct` would also change the C library's own structures, so instead
`watcom_gcc.h` includes every system header the game uses first (their include guards keep them out
later) and ends with `#pragma pack(push, 1)`, so the pragma covers only the game's own code.
`tools/check-packing.py` proves that no system header is first read under the pragma (0 files);
`src/plat/layout_check.cpp` stops the build if a file-format structure has the wrong size (MIX index and
header, PCX, AUD, LCW header), on host and RV32.

Related, from M2: **`bool` stays an `int`** as in 1996 (`#define bool int` at the end of `watcom_gcc.h`).
The game counts "bool" flags down, mixes `bool` and `int` in declarations of the same function, and its
structures (saves) were laid out with a 4-byte bool.

### Decision D8 (in effect since M2): keep the DirectX interfaces, back them with the board

The game talks to the screen and sound through a few DirectDraw/DirectSound calls (inventory: 7 and 3
files). Rather than rewriting those files, the platform layer (`src/plat/`) implements the same small
interfaces: surfaces in RAM, the primary surface is the screen (shown on unlock/palette change), a sound
buffer that will feed the PCM device. The original drawing code (`GraphicBufferClass`) stays as it is.
The Windows calls get the same treatment (`win32.cpp`: message queue, the game's own window procedure in
`WINSTUB.CPP`, several `timeSetEvent` timers). Under it, one small interface (`plat.h`) per machine:
`src/plat/host/` (Linux, headless) and later `src/plat/rv32/`.

D3 corrected (M2): the game runs three periodic Windows timers (game clock, mouse cursor, sound mixer),
on Windows each on its own thread. The host runs them as threads; the board will run them from the timer
interrupt (CLINT), so the callbacks must stay short, as they were on Windows.

## Milestones

| # | Milestone |
|---|---|
| M0 | Repo, submodules, plan, docs, BSP from the UW1 port, `hello` and C++ test build and run |
| M1 | Game data in `data/ra-de` and `data/ra-en`; inventory of every file to build, every asm routine and DirectX/Windows call; compatibility header for Watcom → GCC; compile trial (done: 208/317 files) |
| M2 | Host build (x86-64, SDL2 or headless) of CODE + WIN32LIB with C versions of the asm: title screen and menu |
| M3 | Host build playable: mission 1 and skirmish, sound; input recording + frame hashes; instructions per frame (`perf stat`) |
| M4 | RV32 bare-metal build links (newlib, libstdc++, no exceptions) |
| M5 | Boots on the VP: UART log, MIX files from the MRAM image |
| M6 | Title screen and menu on the VNC framebuffer (palette blitter) |
| M7 | Playable via VNC (keyboard + mouse) |
| A1 | Sound on the VP through the PCM device (live + WAV), music, videos with sound |
| M8 | Recorded inputs give the same frame hashes on host and VP |
| M9 | Profile, software optimisations, accelerator(s) |
| P1/P2/P3 | Frame-rate targets (below) |
| V | Videos and presentation material, comparison Quake / Unreal / UW1 / RA |
| L6 | VQA movies (optional) |

## Frame-rate targets (proposal, to be confirmed by the user)

RA's logic runs at a fixed rate set by the game speed: the main loop waits until `FrameTimer` (60 Hz ticks)
runs out, with `FrameTimer = GameSpeed` ticks (±1 for easy/hard difficulty, `CODE/CONQUER.CPP`). The map is redrawn once per game frame;
only the mouse cursor moves in between. So the frame rate the player sees equals the game speed, as long
as the CPU keeps up.

| Target | Wall-clock FPS (mission 1 / busy skirmish, with sound) | Game speed |
|---|---|---|
| P1 | **20** — default speed (`GameSpeed` 3) never slowed by the CPU | normal |
| P2 | **30** — `GameSpeed` 2 | fast |
| P3 | **60** — `GameSpeed` 1, the fastest paced setting | fastest |

Both rates are measured separately, as in the other ports: simulated (100 MHz model, SystemC time) and
wall-clock (what the VNC player sees).

## Performance principles (from the earlier ports)

1. Measure from the first frame: instructions per frame (host `perf stat`, VP instret), both frame rates,
   logged in [docs/results/perf-history.md](docs/results/perf-history.md).
2. Profile before optimising (region-profiler patch 0001, `scripts/profile.py`).
3. Order: compiler flags / Zba/Zbb/Zbs → hot loops (shape drawing, blits, LCW) → SystemC/TLM accelerators
   (command ring in RAM, asynchronous).
4. Every optimisation must keep the frame hashes identical.
5. Every optimisation is written up for the presentation in [docs/optimization.md](docs/optimization.md).

## Risks

| Risk | Mitigation |
|---|---|
| Source "does not fully compile" (EA README); Watcom C++ dialect | host build first (D2); compatibility header; small patches; Remastered source as a guide to working versions |
| ~70 asm routines, some subtle (shape drawing with shadows/remaps/fading) | write C versions one by one with tests on real game shapes; Remastered `DrawMisc.cpp` as reference |
| 64-bit issues on the host (pointers stored in `long`) | host build with `-m32` first; the VP target is 32-bit anyway |
| MIX data larger than earlier ports | only the needed MIX files in the MRAM image; movies separate or later |
| Game logic tied to Windows timing / message pump | `Call_Back()` polling, 60 Hz tick from `mtime` |
