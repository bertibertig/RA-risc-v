# Feasibility: Command & Conquer: Red Alert on bare-metal RISC-V VP++

Study for the fourth game port after [Quake](https://github.com/bertibertig/quake-riscv-vpp), Unreal and
[Ultima Underworld](https://github.com/bertibertig/ultima-underworld-risc-v).
Source checked: [electronicarts/CnC_Red_Alert](https://github.com/electronicarts/CnC_Red_Alert) at `0dc09bb`
(the 1996 Win95/DOS source of Red Alert 1, released by EA under GPL v3 with additional terms).
Date: 2026-12-09.

## Result

**Feasible, but the most porting work of the four.** Red Alert is a 1996 game for a Pentium 75–90: 2D
sprites in 256 colours at 640×400 (game) / 640×480 (menus), fixed game-logic rate, no 3D. The CPU cost per
frame is moderate and a 100 MHz RV32 core is in the right class. Unlike UW1 (a ready portable port) the
EA release is the **original, unbuildable Watcom/TASM source**: no portable platform layer, x86 assembly for
all low-level drawing, and four missing third-party libraries. We have to write the platform layer and
replace each assembly routine with C/C++ ourselves.

## What the source repository is

| Item | Finding |
|---|---|
| Game code | `CODE/`: 277 `.CPP` + headers, ~298k lines of Watcom C++ (1996). One code base for DOS and Win95, switched by `#ifdef WIN32` (~490 places) |
| Library | `WIN32LIB/`: Westwood's library (drawing buffers, shapes, fonts, palette, keyboard/mouse, timer, audio, files), ~49k lines C++ plus assembly |
| Assembly in the game | `CODE/*.ASM`: 12 files, 11.6k lines (`KEYFBUFF` sprite drawing, `SUPPORT`, `TXTPRNT`, `LCWCOMP`, `COORDA`, `CPUID`, IPX network, `WINASM`) |
| Assembly in the library | ~60 used files: `DRAWBUFF` (18: blits, lines, fills, remap, scale, stamp), `SHAPE` (16: shape drawing variants), `MISC` (11: CRC, facing, fading, random), `IFF` (LCW un/compress), `AUDIO` (ADPCM decoders), `WSA` (XOR delta), `FONT`, `PALETTE`, `MEM`, `KEYBOARD/WWMOUSE` |
| Movies | `WINVQ/`: VQA player, ~30k lines C plus ~20 asm files (codebook/vector decode) |
| Missing libraries | DirectX 5 (DirectDraw, DirectSound, DirectInput), DirectX Media 5.1, Greenleaf comms (modem), HMI SOS (DOS sound) — none needed on the board, all replaced by our platform layer |
| Build | Watcom C/C++ 10.6 + TASM 4.0 makefiles; EA notes the source "does not fully compile" as released |
| 32-bit | yes: Win95/DOS4GW flat 32-bit; but Watcom-isms (`#pragma aux`, `__cdecl` conventions, packed structs, `long` = 32 bit) need care on GCC |
| Licence | GPL v3 with additional terms (EA `LICENSE.md`); game data not included, must be owned |

### Reference: the Remastered Collection source

[CnC_Remastered_Collection](https://github.com/electronicarts/CnC_Remastered_Collection) (GPL v3, local copy at
`~/Coding/RA2-refs/`) contains the same code base as a 64-bit Windows DLL. Its `REDALERT/WIN32LIB/DrawMisc.cpp`
and `REDALERT/MiscAsm.cpp` hold C++ versions of many of the assembly routines above (some still as MSVC
inline x86). It is a reference for what each routine does and for 64-bit/portability fixes; the port itself
is built from the 1996 EA source as requested.

## Game data

Two language versions are supported, each in its own folder under `data/` (ignored by git, never committed):

| Language | Folder | Source | Status |
|---|---|---|---|
| German ("Alarmstufe Rot", 3.03 with Gegenangriff/Vergeltungsschlag) | `data/ra-de/` | the user's Bottles install (EA re-release, 1.2 GB, also holds the fan add-on "The Lost Files", not used) | copied and checked 2026-12-09 |
| English ("Red Alert", 3.03 with Counterstrike/Aftermath) | `data/ra-en/` | the user's second Bottles install (`…/Command and Conquer Red Alert-english`, 2.4 GB) | copied and checked 2026-12-10 |

What the game opens (`CODE/INIT.CPP`): `REDALERT.MIX` (inside: `LOCAL.MIX` with the text table, `HIRES.MIX`,
`LORES.MIX`, `NCHIRES.MIX`, `SPEECH.MIX`), `MAIN.MIX` (inside: `CONQUER.MIX`, `GENERAL.MIX`, `SOUNDS.MIX`,
`SCORES.MIX` music, `MOVIES1/2.MIX`, the theatres `TEMPERAT/SNOW/INTERIOR.MIX`, `ALLIES/RUSSIAN.MIX`), and the
expansions `EXPAND.MIX`, `EXPAND2.MIX`, `HIRES1.MIX`, `LORES1.MIX`. In the German install `MAIN.MIX`
(879 MB) holds the movies of **both** CDs, so no CD change is needed; the English `MAIN.MIX` (1.33 GB)
too. The two versions do not pack the same way:

| | German | English |
|---|---|---|
| `MOVIES1.MIX` / `MOVIES2.MIX` entries | 68 / 55 | 62 / 57 |
| music in `SCORES.MIX` | 39 tracks | 22 tracks, the expansion music as 17 loose `.AUD` files |
| loose movies (`.VQA`) next to the archives | 12 | 96 |

The game looks for a file in all MIX archives first and then on disk (`CCFileClass::Is_Available`), so
the loose files are part of the data and must go into the VP's data image as well.

MIX archives store only CRC ids, and their headers are encrypted (RSA key in `CODE/CONST.CPP` + Blowfish).
`tools/mix.py` reads them (also nested ones); `tools/check-data.py` checks a data folder.

Where the language lives:

- **Data**: the text table is always called `CONQUER.ENG` (in the German data it is German), EVA speech is
  in `SPEECH.MIX`, movies in `MOVIES*.MIX`, plus pictures with text. So the data folder decides most of it.
- **Code**: the original makefile built one EXE per language (`WMAKE WIN32=1 GERMAN=1`). `GERMAN` appears in
  44 places, `ENGLISH` in 23: dialog positions and widths for longer German words, the CD names, the
  expansion mission names (`EXPAND.CPP`), score screen layout, registry key. So each language is also its
  own build (`RA_LANG=de|en` → `-DGERMAN=1` / `-DENGLISH=1`).

Both data sets checked with `tools/check-data.py` (all archives readable, language recognised from
`CONQUER.ENG`: German 10,906 bytes, English 9,578 bytes):

| File | SHA-256 German | SHA-256 English |
|---|---|---|
| `REDALERT.MIX` | `1880619a1ccfeace…` | `ad5ad68a08d1d6bb…` |
| `MAIN.MIX` | `a760f405a93d6346…` | `7c73ec63f0dbeea3…` |
| `EXPAND.MIX` | `fee5052a0e970c5b…` | `e144753593161f86…` |
| `EXPAND2.MIX` | `7092142b6ee8bc4c…` | `e379b23ce6c7af9d…` |

The data is far larger than in the earlier ports (UW1 12 MB, Quake 18 MB, Unreal intro 84 MiB), almost all
of it movies and music. The MRAM image gets only what is needed; movies come later (L6).

## What does not work on bare metal as is

| Original uses | Problem without an OS | Way out |
|---|---|---|
| DirectDraw (primary/back surfaces, palette) | no Windows | `GraphicBufferClass` on plain RAM buffers; flip = palette blitter (patch 0002, SCALE 1) to the 800×480 VNC frame, 640×480 centred |
| Windows messages, DirectInput, `WWMOUSE.ASM` | no Windows | VNC keyboard (Linux key codes) → `WWKeyboardClass` queue; VNC pointer (absolute) → mouse position and buttons; software cursor as in the DOS build |
| DirectSound + `SOUNDIO.CPP` mixing | no Windows | keep Westwood's mixer, feed its output to the PCM audio device (patch 0003, from Unreal) |
| Windows multimedia timer (60 Hz `TickCount`) | no Windows | CLINT timer: `TickCount` from `mtime` (or a 60 Hz timer interrupt) |
| Files on CD / HD, `CCFileClass`, MIX files | newlib only | `bsp/mramfs.c` (image in MRAM) under `RawFileClass`; MIX lookup unchanged |
| ~70 TASM/inline asm routines | x86 only | C/C++ versions (helped by the Remastered source), checked against reference output |
| IPX, modem, Westwood Online | no network | left out (single player and skirmish only) |
| Watcom compiler specifics | GCC | compatibility header, warnings off for the old code, fixes as small patches |

## Cost estimate

A Pentium 90 ran RA at the default speed (about 20 game frames per second) with headroom; most of the
time goes into drawing the map (tiles, shapes with shadows/remaps) and the sidebar. The asm routines become
C, so they are slower than hand-written x86 at first; the VP's interpreter adds its own factor (Quake:
~3× between simulated and wall-clock). Expected first build: playable but below 20 wall-clock FPS on busy
screens. Levers, in the order the earlier ports used them: profile (region profiler) → compiler flags and
Zb* → hot loops (shape drawing, buffer-to-page, LCW decode) → SystemC/TLM accelerators (e.g. a shape/sprite
blitter with remap tables, in the spirit of the Quake span unit).

## Sound

Sound effects and speech are Westwood `.AUD` files (IMA ADPCM or Westwood ADPCM, 22 kHz); the music is
streamed `.AUD` from `MAIN.MIX`, mixed by the game's own code in `SOUNDIO.CPP`. Decoding is cheap compared
with FM synthesis (UW1). Plan: decoders in C (from `SOSCODEC.ASM` / `AUDUNCMP.ASM`), Westwood's mixer
unchanged, output through the PCM audio device from the Unreal port.

## M1: inventory and compile trial (2026-12-10)

Measured, not estimated: [docs/results/m1-inventory.md](docs/results/m1-inventory.md) and
[docs/results/m1-compile-trial.md](docs/results/m1-compile-trial.md) (both generated by tools).

- **The build** (original makefiles, Win95 target): 383 objects — 243 game C++ files (245k lines), 60 library
  files, 26 movie-player files, 65 assembly files.
- **Assembly**: 65 files with 212 routines. 48 have a C/C++ function of the same name in the Remastered
  source. Plus Watcom inline machine code (`#pragma aux`) in 5 headers (`JSHELL.H`: bit and fixed-point
  helpers, `MPU.H`, `RGB.H`).
- **Missing from the EA release**: `CODE/PALETTE.H` + `PALETTE.CPP` (the game's `PaletteClass`),
  `CODE/PHONE.H`, `CODE/PCX.H`; restored in `src/ra-missing/` from the Remastered source (GPL v3) or from
  their use. `PASSEDIT.H` / `CBN_.H` only belong to Westwood Online and the copy-protection dongle (left out).
- **Windows/DirectX use**: DirectDraw in 7 files, DirectSound in 3, window/messages in 22, timers/threads
  in 22, files/registry in 20; network (IPX, TCP/IP, Westwood Online, DDE, modem) runs through 63 files.
- **Compile trial** with GCC (32-bit host and `riscv64-elf-g++` RV32): **208 of 317 C/C++ files pass**
  the syntax check after the source preparation (D6) and 4 small patches; both languages give the same
  result. Of the 109 failures, about 30 are in code the port leaves out (network, Westwood Online, MCI
  movies, DOS video modes); the rest are recurring Watcom habits:

| Watcom habit (accepted in 1996, rejected by GCC 16) | Example | Fix |
|---|---|---|
| old `for` scope: loop variable used after the loop | `MAP.CPP`, `VORTEX.CPP`, `ICONCACH.CPP` | declare before the loop (patch) |
| `bool` was an `int`: `--` on a bool | `BULLET.CPP`, `FACTORY.CPP`, `VESSEL.CPP` | `= false` / int counter (patch) |
| temporary bound to non-const reference | `INI.CPP`, `CCINI.CPP`, `READLINE.CPP` (`Straw&`) | named local (patch) |
| signatures that differ between header and source | `Take_Damage`, `Fancy_Text_Print`, `WWKeyboardClass::Down` | align (patch) |
| `virtual` repeated outside the class; `const` on static member functions | `SLIDER.CPP`, `TXTLABEL.CPP`; `MIXFILE.H` | remove (patch) |
| writing members in `const` functions | `OBJECT.CPP`, `ANIM.CPP` | `mutable` (patch) |
| more Windows API names | `RegEnumKeyEx`, `VkKeyScan`, `SOCKET`, `HSZ` | stubs, or leave the file out |
| DOS extender types in the movie player | `REALPTR` (12 files) | stub type (movies are L6) |

Also found: the C library's `BIG_ENDIAN` macro would have switched the game's bit fields to big-endian
layout (`DEFINES.H`), and Westwood's `random()` clashes with the C library's; both handled in
`watcom_gcc.h`. The 1996 `typedef int bool` is skipped (C++ has `bool`), and `char` is signed as in Watcom
(`-fsigned-char`; RISC-V GCC defaults to unsigned). Corrected in M2: `bool` must stay an `int` (see below).

## M2: host build to the title screen (2026-12-10)

- **All 254 kept files compile** (German, English, RV32) with patches 0005–0016; 81 objects left out
  (`src/build/omit.txt`: network, Westwood Online, modem, DDE, MCI/MPEG, the DOS movie player for now).
- **`bool` is an `int`**: making the 1996 typedef a real `bool` broke `--` on flags and made declarations of
  the same function disagree (`Take_Damage`); keeping it an int (`#define bool int`) fixed all of them at once.
- **Packing (D7) works**: 0 system headers under the pragma; file headers have their 1996 sizes.
- **Linking like 1996**: the Westwood library must be a static library. The game replaces some library
  parts with its own (keyboard class, `Load_Picture`, `Read_PCX_File`); Watcom's linker took the game's
  copy, so the library goes into `win32lib.a`. Both define a global `TickCount` of different types (the
  library's was silently overridden in 1996); the library's is renamed.
- **47 assembly files → C++** (`src/asm/`): checked against the original by reassembling the TASM source
  with yasm and comparing outputs on random inputs (LCW, audio decoders, random numbers, bit helpers:
  0 differences). Drawing routines (blits, shapes, fonts, lines, mouse) are translated; known places where
  the original read garbage registers or past tables are documented in the files.
- **Runtime fixes on the way to the title screen**:
  - Watcom kept string literals writable; the game uppercases file names in place (`MIXFILE.CPP`). On the
    board all RAM is writable; the host makes its read-only data writable at start.
  - The game waits for `WM_ACTIVATEAPP` before it draws: `ShowWindow` sends it.
  - Three `timeSetEvent` timers at once (clock, mouse, sound): a single-timer imitation silently stopped
    the game clock, and the palette fade waited forever.
  - The CD check: the game's own developer switch `-CD<path>` ("all files local") is passed by default,
    since the data folder holds the CD files.
  - The MPEG movie path (`MPEGMOVIE`, needs a DLL not in the release) is switched off (patch 0016).
- **Result**: title screen and main menu in German (640×400) and English (640×480, from its
  `REDALERT.INI`); keyboard and mouse reach the menu. Sound and movies are off (later milestones).
