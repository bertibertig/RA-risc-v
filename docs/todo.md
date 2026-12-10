# Todo

## Done (M1)

- [x] German game data in `data/ra-de/`, checked (tools/check-data.py)
- [x] English game data in `data/ra-en/`, checked
- [x] Files of the Win95 build (tools/inventory.py, docs/results/m1-inventory.md)
- [x] Every asm routine and its Remastered counterpart (48 of 212 by name)
- [x] Windows / DirectX use per file
- [x] `src/compat/watcom_gcc.h`, stub headers, source preparation (tools/ci-mirror.py), patch flow (tools/ra-patch.sh)
- [x] Compile trial: 208/317 (tools/trial-compile.py)

## Done (M2)

- [x] Objects left out (`src/build/omit.txt`) and link stubs (`src/plat/stubs.cpp`)
- [x] Patches 0005–0016 for the Watcom habits; `bool` stays an int
- [x] Structure packing (D7) + `tools/check-packing.py` + `sizeof` checks (`src/plat/layout_check.cpp`)
- [x] All 254 kept files compile and link on the host (`-m32`), German and English
- [x] C++ versions of the 47 assembly files (`src/asm/`)
- [x] Platform layer (D8) and headless host backend: title screen and menu in both languages

## Next (M3: host build playable)

- [ ] Start a mission from the menu by scripted input; check the map, units, sidebar, cloaking, shadows, text
- [ ] Pixel comparison of the drawing routines against the original assembly (as done for LCW/audio)
- [ ] Sound: DirectSound buffer imitation → host audio (ALSA/Pulse, or a WAV file first)
- [ ] Input recording and frame hashes (`RA_LOG_FRAMES` exists); instructions per frame
- [ ] A host viewer (64-bit process reading the frame from shared memory) for playing on the host
- [ ] Saves: where they go on the host and on the VP
- [ ] Startup takes 1 s for the game's own timer test (`Sleep(1000)` in WinMain): fine on the host, check on the VP
- [ ] RV32: `files.cpp` uses `dirent.h`/`fnmatch` (not in newlib) → BSP's `posix.c` / mramfs listing (M4)
- [ ] Confirm the frame-rate targets (plan.md: 20 / 30 / 60 FPS)
- [ ] Data image (`mkimage.py`): which MIX files and loose files per language; movies separate (L6)

- [ ] Every milestone: check German and English build (playtest.md "Languages")

## Later

- [ ] Movies (VQA) — optional
- [ ] Saves: write back to the host (they live in RAM only)
