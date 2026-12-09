# Playtest checklist

What to check when playing the port via VNC (and on the host build). Every new feature, bug fix or changed
control gets an entry right away (short, checkable, with the commit hash or "not committed yet").

## Setup

- [ ] `scripts/setup-game.sh --lang de` copies the Bottles install to `data/ra-de/` (1.2 GB) and ends with `language: de` and `data OK` — not committed yet
- [ ] `scripts/setup-game.sh --lang en <English game folder or CD image>` fills `data/ra-en/` and ends with `language: en` and `data OK` (when the English data is there) — not committed yet
- [ ] `make check-data RA_LANG=de` passes; `make check-data RA_LANG=en` without data says how to set it up; `RA_LANG=fr` is refused — not committed yet
- [ ] `git status` stays clean after setup (`data/` ignored) — not committed yet
- [ ] `tools/mix.py tree data/ra-de/REDALERT.MIX` lists LOCAL, NCHIRES, SPEECH, HIRES, LORES — not committed yet
- [ ] `make vp` applies patches 0001–0005 and builds `linux32-sc-vp` — 04c013f
- [ ] `make run-hello` shows the colour bars on VNC and echoes keys/mouse on the UART — 04c013f
- [ ] `make run-cxxtest` prints `cxxtest: PASS` and powers off — 04c013f

## Languages (from M2 on: check every item in both)

- [ ] German build (`RA_LANG=de`): menus, mission briefings, EVA speech and movies in German; dialogs not cut off
- [ ] English build (`RA_LANG=en`): the same in English

## Host build (reference)

## VP build
