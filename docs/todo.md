# Todo

## Done (M1)

- [x] German game data in `data/ra-de/`, checked (tools/check-data.py)
- [x] English game data in `data/ra-en/`, checked
- [ ] Data image (`mkimage.py`): which MIX files and loose files per language; movies separate (L6)
- [ ] Confirm the frame-rate targets (plan.md: 20 / 30 / 60 FPS)
- [x] Files of the Win95 build (tools/inventory.py, docs/results/m1-inventory.md)
- [x] Every asm routine and its Remastered counterpart (48 of 212 by name)
- [x] Windows / DirectX use per file
- [x] `src/compat/watcom_gcc.h`, stub headers, source preparation (tools/ci-mirror.py), patch flow (tools/ra-patch.sh)
- [x] Compile trial: 208/317 (tools/trial-compile.py)

## Next (M2: host build, title screen)

- [ ] Decide which objects the port leaves out (network, Westwood Online, DDE, MCI, DOS video) and which get link stubs
- [ ] Patches for the Watcom habits (FINDINGS.md table): old for-scope, bool `--`, temporaries to non-const refs, signature mismatches, `virtual` outside class, const members
- [ ] Structure packing (D7): pre-include system headers, wrap RA files in `#pragma pack(1)`; `sizeof` checks of file headers
- [ ] All 317 (minus left-out) files compile; then link on the host (`-m32`)
- [ ] C versions of the assembly routines (start with the 48 that have a Remastered counterpart; JSHELL.H pragmas)
- [ ] Platform layer (D8): DirectDraw/DirectSound facade, keyboard/mouse, 60 Hz timer; host backend (SDL2 or X11) for the title screen

- [ ] Every milestone from M2 on: check German and English build (playtest.md "Languages")

## Later

- [ ] Host build (SDL2 or headless), `-m32` first
- [ ] Input recording and frame hashes (Quake's `-qgcrc` method)
- [ ] Movies (VQA) — optional
- [ ] Saves: write back to the host (they live in RAM only)
