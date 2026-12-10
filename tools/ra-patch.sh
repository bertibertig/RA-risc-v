#!/bin/sh
# Save edits made in build/ra-src as a new numbered patch for the Red Alert source.
#
#   tools/ra-patch.sh NAME FILE...      e.g. tools/ra-patch.sh extern-c WIN32LIB/INCLUDE/PALETTE.H
#
# FILE: paths inside the source tree with their real (original) spelling. The diff is taken against a
# fresh mirror with all existing patches applied (build/ra-src.ref), so each patch holds only the new
# change. Result: patches/CnC_Red_Alert/NNNN-NAME.patch (paths a/... b/..., applied by tools/ci-mirror.py).
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
NAME=$1; shift
[ -n "$NAME" ] && [ $# -gt 0 ] || { echo "usage: tools/ra-patch.sh NAME FILE..." >&2; exit 1; }
DIR=$ROOT/patches/CnC_Red_Alert
mkdir -p "$DIR"
N=$(ls "$DIR"/*.patch 2>/dev/null | wc -l)
OUT=$(printf '%s/%04d-%s.patch' "$DIR" $((N + 1)) "$NAME")
python3 -I "$ROOT/tools/ci-mirror.py" "$ROOT/third_party/CnC_Red_Alert" "$ROOT/build/ra-src.ref" >/dev/null
: > "$OUT"
for f in $(printf "%s\n" "$@" | sort -u); do
	(cd "$ROOT/build" && diff -u --label "a/$f" --label "b/$f" "ra-src.ref/$f" "ra-src/$f") >> "$OUT" || true
done
[ -s "$OUT" ] || { rm -f "$OUT"; echo "no changes in: $*" >&2; exit 1; }
echo "$(basename "$OUT"): $(grep -c '^@@' "$OUT") hunks in $# files"
