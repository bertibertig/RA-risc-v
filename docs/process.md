# Process log

Short log of how the port was approached, for the presentation (decisions, dead ends, surprises).

## 2026-12-09 – Setup

- Fourth port after Quake, Unreal and Ultima Underworld. Unlike UW1 (a decompilation with a ready portable
  port) the source here is the **original 1996 code** as EA released it: Watcom C++ plus TASM assembly,
  DirectX 5, and a note from EA that it "does not fully compile". The porting work is larger, the CPU cost
  per frame smaller (2D sprites, no 3D).
- Four missing libraries (DirectX, DirectX Media, Greenleaf comms, HMI SOS): none is needed on the board,
  they all sit in the layer we replace anyway.
- EA's later Remastered Collection source contains the same game as a Windows DLL with many assembly
  routines already turned into C++ — a guide to what each routine does.
- The game paces itself to 60 Hz ticks (`GameSpeed` ticks per frame, 20 FPS at normal speed), and draws
  the map once per game frame: the frame-rate targets follow from the game speed settings.
- The BSP needed one change for C++: `extern "C"` in its headers. A small C++ test (constructors,
  new/delete, virtual calls) passed on the VP first time.

## 2026-12-09 – Two languages

- The user wants the German and the English version working. A look at the data showed the German text
  table is still called `CONQUER.ENG` — the language is not in the file names but in the contents, and
  also in the code: Westwood built one EXE per language. So: one switch (`RA_LANG`) that picks both the
  build and the data folder.
- To look inside the data we needed a MIX reader: the archives hide their tables behind RSA + Blowfish.
  The public key is in the released source, so a 200-line Python tool reads them.
- English data arrived the next day. Same check, one surprise: the two releases are packed differently.
  The English one has the expansion music and most movies as loose files next to the archives. Because the
  game searches the archives first and the disk second, both layouts work — but our data image must carry
  the loose files too.

## 2026-12-10 – M1: what does it take to compile?

- Instead of guessing, a tool read Westwood's own makefiles: 383 files, 65 of them assembly. Another
  tool tried to compile every file with today's GCC and counted the errors.
- First run: 52 of 316 files. Most failures were not real problems but 1996 habits: file names in the
  wrong case, a DOS end-of-file byte, `#include <windows.h>`. Each fixed once for all files → 100.
- Surprises: EA's release is missing four files (one of them the game's whole palette class); the
  Remastered source from 2020 has them. And a quiet trap: Linux's C library defines `BIG_ENDIAN`, which
  would have made the game lay out its map cells for a big-endian CPU.
- Four small patches to shared headers (templates written before C++ was standardised) → 208 of 317.
  The rest is a list of the same few Watcom habits; that is M2's work.
- Rule kept from day one: the original files are never edited; fixes are numbered patches applied to a
  prepared copy, so the presentation can show exactly what had to change.
