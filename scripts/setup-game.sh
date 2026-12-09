#!/bin/sh
# Copy a Red Alert (1996) game folder into data/ra-<lang> (ignored by git) and check it.
#
#   scripts/setup-game.sh --lang de|en [source]
#
# Two language versions are supported; each has its own data folder and its own build (RA_LANG=de|en):
#   de  German "Alarmstufe Rot". Default source: the Bottles install
#       ~/.local/share/bottles/bottles/Command-and-Conquer---Alarmstufe-Rot/drive_c/Games/Command and Conquer Red Alert
#   en  English "Red Alert". Default source: the second Bottles install
#       ~/.local/share/bottles/bottles/Command-and-Conquer---Alarmstufe-Rot/drive_c/Games/Command and Conquer Red Alert-english
#   Any language also works from another installed game folder, a CD folder or a CD image (.iso, e.g. EA's
#   2008 freeware Allied/Soviet disc).
# Override the source with the argument or $RA_DATA_DE / $RA_DATA_EN.
#
# Folders are copied whole (reflink copy where the file system allows). From a CD only the MIX files are
# taken (CD: MAIN.MIX in the root, INSTALL/REDALERT.MIX). tools/check-data.py then checks every archive
# the game opens and that the text table really is in the expected language.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
LANG_RA=
while [ $# -gt 0 ]; do
	case "$1" in
	--lang) LANG_RA=$2; shift 2 ;;
	*) break ;;
	esac
done
case "$LANG_RA" in
de) SRC=${1:-${RA_DATA_DE:-$HOME/.local/share/bottles/bottles/Command-and-Conquer---Alarmstufe-Rot/drive_c/Games/Command and Conquer Red Alert}} ;;
en) SRC=${1:-${RA_DATA_EN:-$HOME/.local/share/bottles/bottles/Command-and-Conquer---Alarmstufe-Rot/drive_c/Games/Command and Conquer Red Alert-english}} ;;
*) echo "usage: scripts/setup-game.sh --lang de|en [source]" >&2; exit 1 ;;
esac
DEST=$ROOT/data/ra-$LANG_RA
[ -n "$SRC" ] || { echo "no source for '$LANG_RA': give a game folder or CD image (or set RA_DATA_EN)" >&2; exit 1; }
[ -e "$SRC" ] || { echo "not found: $SRC" >&2; exit 1; }

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
rm -rf "$DEST"
mkdir -p "$DEST"
if [ -f "$SRC" ] || [ -d "$SRC/INSTALL" ] || [ -d "$SRC/install" ]; then
	# CD image or CD folder: the MIX files only
	if [ -f "$SRC" ]; then
		command -v 7z >/dev/null || { echo "7z (p7zip) is needed to read the CD image" >&2; exit 1; }
		7z x -y -o"$TMP/cd" "$SRC" >/dev/null
		SRC="$TMP/cd"
	fi
	for name in REDALERT.MIX MAIN.MIX EXPAND.MIX EXPAND2.MIX HIRES1.MIX LORES1.MIX; do
		f=$(find "$SRC" -type f -iname "$name" | head -n 1)
		[ -n "$f" ] && cp "$f" "$DEST/$name"
	done
else
	cp -a --reflink=auto "$SRC/." "$DEST/"
fi
chmod -R u+w "$DEST"
echo "Red Alert ($LANG_RA): $DEST ($(du -sh "$DEST" | cut -f1))"
python3 -I "$ROOT/tools/check-data.py" "$DEST" --lang "$LANG_RA"
