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

Red Alert has been freeware since 2008 (EA released the Allied and Soviet CD images); it is also part of
the C&C Ultimate Collection. Needed: `REDALERT.MIX` (CD: `INSTALL/`) and `MAIN.MIX` (CD root: maps,
sounds, music, movies), about 400–500 MB per CD with movies. `scripts/setup-game.sh` copies them from a CD
image or folder into `data/ra/`. **Not yet on this machine** — to be supplied (M1).

The MIX files are larger than the UW1 data (12 MB) and close to the Unreal intro (84 MiB) only without
movies. The MRAM image holds what is needed; movies may be streamed from a separate image (as the Quake
CD music) or dropped for the first milestones.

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
