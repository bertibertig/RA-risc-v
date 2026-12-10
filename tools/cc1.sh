#!/bin/sh
# Re-run the trial compile of one file with all errors shown: tools/cc1.sh CODE/MAP.CPP [lang]
# (uses the command recorded by tools/trial-compile.py in build/trial/<lang>/)
LANG_RA=${2:-de}
LOG=$(dirname "$0")/../build/trial/$LANG_RA/$(echo "$1" | tr / _).log
[ -f "$LOG" ] || { echo "no trial log for $1 (run make trial)" >&2; exit 1; }
CMD=$(head -n 1 "$LOG" | sed 's/-fmax-errors=50/-fmax-errors=0/')
cd "$(dirname "$0")/../build/ra-src/$(dirname "$1")" && LC_ALL=C eval "$CMD"
