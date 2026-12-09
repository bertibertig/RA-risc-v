#!/bin/sh
# Copy the Red Alert (1996) game data into data/ra (ignored by git).
#
#   scripts/setup-game.sh [source] [dest]
#
# source: a Red Alert CD image (.iso, Allied or Soviet disc of the 2008 freeware release), a mounted or
#         copied CD, or an installed game folder (e.g. from the C&C Ultimate Collection). Default: $RA_DATA.
# The game needs REDALERT.MIX (CD: INSTALL/REDALERT.MIX, installed: next to the EXE) and MAIN.MIX
# (CD root: maps, movies, music). Expansion MIX files (Counterstrike/Aftermath) are copied when present.
# Names are matched case-insensitively and stored upper case, as on the DOS CD.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SRC=${1:-$RA_DATA}
DEST=${2:-$ROOT/data/ra}
[ -n "$SRC" ] || { echo "usage: scripts/setup-game.sh <RA CD image, CD folder or install folder> (or set RA_DATA)" >&2; exit 1; }
[ -e "$SRC" ] || { echo "not found: $SRC" >&2; exit 1; }

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
if [ -f "$SRC" ]; then
	command -v 7z >/dev/null || { echo "7z (p7zip) is needed to read the CD image" >&2; exit 1; }
	7z x -y -o"$TMP/cd" "$SRC" >/dev/null
	SRC="$TMP/cd"
fi

mkdir -p "$DEST"
found=0
for name in REDALERT.MIX MAIN.MIX EXPAND.MIX EXPAND2.MIX HIRES1.MIX LORES1.MIX; do
	f=$(find "$SRC" -type f -iname "$name" | head -n 1)
	[ -n "$f" ] || continue
	cp "$f" "$DEST/$name"
	chmod u+w "$DEST/$name"
	found=$((found + 1))
done
for need in REDALERT.MIX MAIN.MIX; do
	[ -f "$DEST/$need" ] || { echo "missing $need in the source" >&2; exit 1; }
done
echo "Red Alert data: $DEST ($(du -sh "$DEST" | cut -f1), $found files)"
(cd "$DEST" && sha256sum REDALERT.MIX MAIN.MIX)
