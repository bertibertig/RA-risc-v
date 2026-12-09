# How the port works

Plain-language explanation for the presentation. Status: **planned design (M0)** — this page is updated
as each part is built.

## The idea in one picture

In 1996 Red Alert ran on Windows 95 (or DOS). It talked to the PC through DirectX: DirectDraw for the
screen, DirectSound for sound, Windows for the keyboard, mouse and clock. The board has none of that. We
keep the game and swap the bottom layer.

```
   1996 (Windows 95)                         this port (bare metal)
 +---------------------------+            +---------------------------+
 | Red Alert game (C++)      |   same     | Red Alert game (C++)      |
 | Westwood library (C++)    |  ------->  | Westwood library (C++)    |
 |  + x86 assembly           |  rewrite   |  + the same routines in C |
 |---------------------------|            |---------------------------|
 | DirectDraw, DirectSound,  |   swap     | our platform layer: VNC   |
 | Windows timer + messages  |  ------->  | screen, PCM device, timer |
 +---------------------------+            +---------------------------+
   Pentium PC                                RISC-V board (simulated)
```

## Layers

| Layer | What it does | Where |
|---|---|---|
| Game | units, buildings, AI, missions, the map — unchanged C++ | `third_party/CnC_Red_Alert/CODE` |
| Westwood library | drawing buffers, sprites ("shapes"), fonts, palette, files, sound mixing | `third_party/CnC_Red_Alert/WIN32LIB` |
| Assembly → C | the fast inner loops (sprite drawing, blits, decompression), originally x86 assembly — **we rewrite them** | `src/asm/` (from M2) |
| Platform layer | screen, keys, mouse, clock, sound — **this is what we write** | `src/plat/` (from M2) |
| Board support | start without an OS, memory layout, files from the data image, UART | `bsp/` |

## Getting a 1996 compiler's code through a 2026 compiler

The source was written for Watcom C++ on DOS/Windows. We never edit the original files; a script builds a
prepared copy for GCC, step by step:

```
 third_party/CnC_Red_Alert   (untouched, as EA released it)
        │  1. file names: FUNCTION.H is also reachable as function.h, <vqm32\all.h> works
        │  2. remove the DOS end-of-file byte (Ctrl-Z) at the end of many files
        │  3. add files EA's release is missing (src/ra-missing: PALETTE.H/.CPP, PHONE.H, PCX.H)
        │  4. apply our numbered fixes (patches/CnC_Red_Alert/0001 … )
        ▼
 build/ra-src                (what GCC compiles)
        +  watcom_gcc.h      (words Watcom knew: far, near, cdecl, stricmp, _rotl, min/max …)
        +  stub headers      (windows.h, ddraw.h, dsound.h … just names, no Windows)
```

Every fix is a small, readable patch, so the difference to the original stays visible. A trial compile
of all 317 files shows how far we are: 52 compiled at the start, 208 after the steps above.

## Starting without an operating system

There is no OS on the board: the CPU starts at our `crt0.S`, which sets up the stack, clears memory, runs
the C++ constructors of the game's global objects (Red Alert has hundreds) and calls `main`. Files come
from a data image in memory (`mramfs`), printing goes to the UART. `apps/cxxtest` proves the C++ parts work.

## Picture

The game draws 640×480 pixels with 256 colours into a buffer in RAM. At each frame the platform layer hands
this buffer and the palette to the **palette blitter** (a small device we added to the simulator for Quake),
which converts it to the VNC screen's 16-bit colours — the CPU does not copy pixels.

```
  game buffer 640×480, 1 byte per pixel  ──palette blitter──▶  VNC screen 800×480, centred
```

## Input and clock

VNC sends keys and mouse positions to the simulator's keyboard and pointer devices. The platform layer turns
them into the game's keyboard queue and mouse position. The game's clock ticks 60 times a second; we take it
from the board's timer.

## Sound

The game mixes its sounds itself (Westwood's mixer). Where it used to hand the mixed samples to DirectSound,
they go into a ring buffer in RAM; the **PCM audio device** (added to the simulator for Unreal) plays them on
the host and writes a WAV file.

## Two languages

The German ("Alarmstufe Rot") and the English version are both supported. The language is in two places:
in the game data (texts, EVA's voice, movies) and in the code (German words are longer, so some dialogs
are laid out differently). So there are two builds and two data folders, chosen with one switch:

```
  RA_LANG=de  →  build with -DGERMAN   +  data/ra-de  (Alarmstufe Rot)
  RA_LANG=en  →  build with -DENGLISH  +  data/ra-en  (Red Alert)
```

## Measuring

Two frame rates, measured separately: **simulated** (what a real 100 MHz chip would do, SystemC time) and
**wall-clock** (what the VNC player sees). See [optimization.md](optimization.md).
