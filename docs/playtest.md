# Playtest checklist

What to check when playing the port via VNC (and on the host build). Every new feature, bug fix or changed
control gets an entry right away (short, checkable, with the commit hash or "not committed yet").

## Setup

- [ ] `scripts/setup-game.sh <RA CD image or folder>` copies `REDALERT.MIX` and `MAIN.MIX` into `data/ra/` and prints their SHA-256 — not committed yet
- [ ] `make vp` applies patches 0001–0005 and builds `linux32-sc-vp` — not committed yet
- [ ] `make run-hello` shows the colour bars on VNC and echoes keys/mouse on the UART — not committed yet
- [ ] `make run-cxxtest` prints `cxxtest: PASS` and powers off — not committed yet

## Host build (reference)

## VP build
