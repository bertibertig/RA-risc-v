# Todo

## Next (M1)

- [ ] Game data into `data/ra/` (freeware CD image or Ultimate Collection — source to be named)
- [ ] Confirm the frame-rate targets (plan.md: 20 / 30 / 60 FPS)
- [ ] List the files of the Win95 build (`CODE/MAKEFILE`, `WIN32LIB` makefiles) and what each needs
- [ ] List every asm routine used by those files; find the Remastered C++ counterpart for each
- [ ] List every DirectX / Windows API call; design the platform layer interface
- [ ] `src/compat/watcom.h`: Watcom → GCC (pragmas, calling conventions, `_min`/`_max`, `stricmp`, …)

## Later

- [ ] Host build (SDL2 or headless), `-m32` first
- [ ] Input recording and frame hashes (Quake's `-qgcrc` method)
- [ ] Movies (VQA) — optional
- [ ] Saves: write back to the host (they live in RAM only)
