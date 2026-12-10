# Milestones

Progress log for the presentation. Each milestone has a date, what was achieved, how it was verified,
measurements (if any), screenshots (`docs/screenshots/`) and videos (`docs/videos/`).

| # | Milestone | Status | Date |
|---|---|---|---|
| M0 | Repo, submodules, plan, docs, `hello` and C++ test run | done | 2026-12-09 |
| M1 | Game data (German, English); inventory of files, asm routines, DirectX calls; Watcom → GCC layer; compile trial | done (208/317 files compile) | 2026-12-10 |
| M2 | Host build: title screen and menu | done (German + English, keyboard + mouse) | 2026-12-10 |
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

## M1 – Game data, inventory, compile trial (2026-12-09 – 2026-12-10)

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

Inventory and compile trial (2026-12-10):

- `tools/inventory.py` reads the original Watcom makefiles: 383 objects, 65 assembly files with 212
  routines (48 with a Remastered C++ counterpart), Windows/DirectX use per file →
  [results/m1-inventory.md](results/m1-inventory.md).
- Source preparation (decision D6 in [plan.md](../plan.md)): `tools/ci-mirror.py` → `build/ra-src`
  (case-insensitive names, DOS EOF bytes removed, restored files, patches), `src/compat/watcom_gcc.h`,
  stub headers for Windows/DOS/DirectX/Greenleaf, Watcom include search rules.
- Four files missing from the EA release restored in `src/ra-missing/CODE` (`PALETTE.H/.CPP`, `PHONE.H`
  from the Remastered source, `PCX.H` from its use).
- First 4 patches (`patches/CnC_Red_Alert/`): `extern "C" extern`, placement new, pre-standard templates,
  `this->` for template base members.
- `tools/trial-compile.py` (`make trial`): **52 → 208 of 317** C/C++ files pass `-fsyntax-only`, same for
  German and English; 210/317 with `riscv64-elf-g++` for RV32 →
  [results/m1-compile-trial.md](results/m1-compile-trial.md). The remaining failures and their fixes are
  listed in [FINDINGS.md](../FINDINGS.md#m1-inventory-and-compile-trial-2026-12-10).

## M2 – Host build to the title screen (2026-12-10)

- All 254 C/C++ files the port keeps compile (German, English, RV32): patches 0005–0016 for the Watcom
  habits, `bool` kept an `int`, structure packing (D7) with a check that no system header is packed and
  size checks of the file headers. 81 objects left out, each with a reason (`src/build/omit.txt`).
- The 47 assembly files are C++ now (`src/asm/`); the non-drawing ones were compared against the original
  assembly (reassembled with yasm) on random inputs: 0 differences.
- Platform layer (`src/plat/`, D8): Windows message queue around the game's own window procedure,
  keyboard/mouse state, three `timeSetEvent` timers, files without drive letters and case, DirectDraw over
  RAM surfaces, DirectSound "no driver", stubs for modem/Internet/IPX/movies. Host backend without a
  window: screenshots (`RA_SHOTS`), scripted input (`RA_INPUT`), frame hashes (`RA_LOG_FRAMES`).
- `make run-host RA_LANG=de|en` reaches the main menu in both languages; a scripted down-arrow moves the
  menu highlight and the mouse cursor follows a scripted move.

| German (640×400) | English (640×480) |
|---|---|
| ![German main menu](screenshots/m2-host-title-de.png) | ![English main menu](screenshots/m2-host-title-en.png) |

Input check (down arrow, mouse moved): [m2-host-input-de.png](screenshots/m2-host-input-de.png).

Problems found on the way (details in [FINDINGS.md](../FINDINGS.md#m2-host-build-to-the-title-screen-2026-12-10)):
writable string literals, the focus message the game waits for, three timers instead of one, the CD check
(the game's own `-CD.` switch), two libraries defining the same names.
