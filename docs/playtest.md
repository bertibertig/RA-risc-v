# Playtest checklist

What to check when playing the port via VNC (and on the host build). Every new feature, bug fix or changed
control gets an entry right away (short, checkable, with the commit hash or "not committed yet").

## Setup

- [ ] `scripts/setup-game.sh --lang de` copies the Bottles install to `data/ra-de/` (1.2 GB) and ends with `language: de` and `data OK` — 8a88f53
- [ ] `scripts/setup-game.sh --lang en` copies the second Bottles install to `data/ra-en/` (2.4 GB) and ends with `language: en`, `loose 17 .AUD, 96 .VQA …` and `data OK` — 8a88f53
- [ ] `make check-data RA_LANG=de` passes; `make check-data RA_LANG=en` passes (without `data/ra-en` it says how to set it up); `RA_LANG=fr` is refused — 8a88f53
- [ ] `git status` stays clean after setup (`data/` ignored) — 8a88f53
- [ ] `tools/mix.py tree data/ra-de/REDALERT.MIX` lists LOCAL, NCHIRES, SPEECH, HIRES, LORES — 8a88f53
- [ ] `make vp` applies patches 0001–0005 and builds `linux32-sc-vp` — 04c013f
- [ ] `make run-hello` shows the colour bars on VNC and echoes keys/mouse on the UART — 04c013f
- [ ] `make run-cxxtest` prints `cxxtest: PASS` and powers off — 04c013f

- [ ] `make check-data RA_LANG=de` and `RA_LANG=en` both list `MAIN.MIX/MOVIES2.MIX` and the loose files — 0cef151

## Build checks

- [ ] `make trial RA_LANG=de` and `make trial RA_LANG=en` both report `208/317 pass` (or more), `build/ra-src` is rebuilt without "patch FAILED" — 5f69f6b
- [ ] `make inventory` reports 383 objects, 65 asm files, 1 object without source (PASSEDIT, Westwood Online only) — 5f69f6b

## Languages (from M2 on: check every item in both)

- [ ] German build (`RA_LANG=de`): menus, mission briefings, EVA speech and movies in German; dialogs not cut off
- [ ] English build (`RA_LANG=en`): the same in English
- [ ] English: Counterstrike/Aftermath music plays (17 loose `.AUD` files, not in `SCORES.MIX`)

## Host build (reference)

- [ ] `make host RA_LANG=de` and `make host RA_LANG=en` build `build/host-<lang>/ra` without errors or warnings — not committed yet
- [ ] `make run-host RA_LANG=de RA_SHOTS=15000 RA_QUIT_MS=16000`: log shows "display mode 640x400", "movie ENGLISH.VQA skipped", a screenshot in `build/shots-de/` shows the German main menu ("Neues Spiel starten" …, V3.03) — not committed yet
- [ ] Same with `RA_LANG=en`: "display mode 640x480", English main menu ("Start New Game" …) — not committed yet
- [ ] No CD prompt ("Bitte legen Sie eine 'Alarmstufe Rot'-CD …"): the port passes `-CD.` — not committed yet
- [ ] `RA_INPUT="8000 key 40; 9000 move 420 330" RA_SHOTS=11000`: the highlight moves to the second entry ("Einsatz laden" / "Load Mission"), the cursor is at the bottom right — not committed yet
- [ ] Dialog text is drawn (fonts: `Buffer_Print`, `Set_Font_Palette_Range`) and the menu buttons have their shading — not committed yet
- [ ] `RA_LOG_FRAMES=1` prints one hash per changed frame; two runs of the menu without input give the same hashes — not committed yet
- [ ] Drawing routines (src/asm, from M3 on): unit and building shapes, shadows, cloaked units (predator effect), fading, text, mouse cursor, radar icons, sidebar icons — not committed yet

## VP build
