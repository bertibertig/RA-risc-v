#!/bin/sh
# Compile one of the port's own source files (src/...) exactly as the build does, without ninja:
#   tools/cc-own.sh src/asm/win32lib/clear.cpp [host|rv32] [de|en]
# Object goes to build/cc-own/. Handy when several people (or agents) work in parallel.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SRC=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
T=${2:-host}; L=${3:-de}
python3 -I "$ROOT/tools/ra-build.py" --target "$T" --lang "$L" >/dev/null
REL=${SRC#$ROOT/src/}
CXX=$(sed -n 's/^cxx = //p' "$ROOT/build/$T-$L/build.ninja")
OPT=$(sed -n 's/^opt = //p' "$ROOT/build/$T-$L/build.ninja")
OWN=$(sed -n 's/^ownflags = //p' "$ROOT/build/$T-$L/build.ninja")
INC=$(python3 -I -c "import sys; sys.path.insert(0, '$ROOT/tools'); import importlib.util as u; s=u.spec_from_file_location('rb', '$ROOT/tools/ra-build.py'); m=u.module_from_spec(s); s.loader.exec_module(m); print(m.own_include_flags('$REL'))")
mkdir -p "$ROOT/build/cc-own"
LC_ALL=C $CXX $OPT $OWN $INC -c "$SRC" -o "$ROOT/build/cc-own/$(echo "$REL" | tr / _).$T.o"
