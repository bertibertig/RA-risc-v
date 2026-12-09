# Milestones

Progress log for the presentation. Each milestone has a date, what was achieved, how it was verified,
measurements (if any), screenshots (`docs/screenshots/`) and videos (`docs/videos/`).

| # | Milestone | Status | Date |
|---|---|---|---|
| M0 | Repo, submodules, plan, docs, `hello` and C++ test run | done | 2026-12-09 |
| M1 | Game data (German and English done); inventory of files, asm routines, DirectX calls; Watcom → GCC header | in progress | |
| M2 | Host build: title screen and menu | open | |
| M3 | Host build playable, sound, input recording + frame hashes, instructions/frame | open | |
| M4 | RV32 bare-metal build links | open | |
| M5 | Boots on the VP (UART log, MIX files) | open | |
| M6 | Title screen and menu on the VNC framebuffer | open | |
| M7 | Playable via VNC | open | |
| A1 | Sound on the VP (PCM device), videos with sound | open | |
| M8 | Same frame hashes on host and VP | open | |
| M9 | Profile, optimisations, accelerators | open | |
| P1/P2/P3 | Frame-rate targets (20 / 30 / 60 FPS, proposal) | open | |
| V | Videos, presentation, comparison Quake / Unreal / UW1 / RA | open | |
| L6 | VQA movies (optional) | open | |

---

## M0 – Setup (2026-12-09)

- Feasibility study: [FINDINGS.md](../FINDINGS.md). Source: EA CnC_Red_Alert `0dc09bb`, the original 1996
  Watcom/TASM source: ~298k lines of game C++, ~49k lines of library C++, ~70 assembly files to replace.
- Submodules: RISC-V VP++ (`89f0c8e2`, same commit as the other ports) and CnC_Red_Alert (`0dc09bb`).
- BSP and VP++ patches 0001–0005 copied from the UW1 port; `bsp.h` / `mramfs.h` now usable from C++.
  `make vp` applies all five and builds.
- `make hello` runs on `linux32-sc-vp` (UART greeting, test pattern on VNC); new `apps/cxxtest`
  (global constructors, new/delete, virtual calls, libstdc++ for `rv32imafc/ilp32f`) prints PASS on the VP.
- Decisions D1–D4 in [plan.md](../plan.md): original source with a new platform layer and asm as C; host
  build first; single thread with the 60 Hz clock from the CLINT; palette blitter and PCM device.

## M1 – Game data, German and English (2026-12-09, in progress)

- Goal from the user: the German **and** the English version must both work. Both are needed: the
  language sits in the data (text table, speech, movies) and in the code (44 `#ifdef GERMAN` places, the
  original made one EXE per language). Decision D5 in [plan.md](../plan.md): `RA_LANG=de|en`, own build
  and own data folder per language.
- German data: the user's Bottles install copied to `data/ra-de/` (ignored by git) by
  `scripts/setup-game.sh --lang de`; `tools/check-data.py`: all 19 archives readable, text table German.
- English data (2026-12-10): the user's second Bottles install copied to `data/ra-en/` by
  `scripts/setup-game.sh --lang en` (now the default source); check: all archives readable, text table
  English. Difference found: the English version keeps the expansion music (17 tracks) and 96 movies as
  loose files next to the archives; the game finds them after searching the MIX files, so the VP data
  image must include them.
- New `tools/mix.py` reads the game's MIX archives, including the encrypted headers (RSA key from the
  source + Blowfish) and archives inside archives.
