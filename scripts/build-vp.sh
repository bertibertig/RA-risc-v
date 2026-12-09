#!/usr/bin/env bash
# Build RISC-V VP++ (release build, vendored SystemC).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VP_DIR="$ROOT/third_party/riscv-vp-plusplus"

git -C "$ROOT" submodule update --init third_party/riscv-vp-plusplus
cd "$VP_DIR"

# Project patches for VP++ (patches/riscv-vp-plusplus/*.patch), applied once to the submodule:
#   0001: region profiler in the RV32 ISS (env VP_PROFILE, see scripts/profile-run.sh)
#   0002: palette blitter (DMA device at 0x13000000: 8-bit indexed frame + palette -> RGB565, 2x scale);
#         RA draws 640x480 (menus) / 640x400 (game) in 256 colours: SCALE 1 onto the 800x480 VNC frame
#   0003: PCM audio device (0x14000000: ring-buffer DMA, WAV/SDL2 output, host wall clock) for sound
#   0004: blitter 16-bit mode (FORMAT register: RGB565 source, 2x scaled)
#   0005: blitter: no "bus error" warning for INCOMPLETE responses (VP++ memories never set OK; 720 lines/frame)
for p in "$ROOT"/patches/riscv-vp-plusplus/*.patch; do
	[[ -e "$p" ]] || continue
	if git apply --reverse --check "$p" 2>/dev/null; then
		echo "patch already applied: $(basename "$p")"
	else
		git apply "$p"
		echo "applied patch: $(basename "$p")"
	fi
done

RELEASE_BUILD=ON make vps MAKEFLAGS="-j$(nproc)"

echo
echo "VP binaries: $VP_DIR/vp/build/bin"
ls "$VP_DIR/vp/build/bin" | grep -E 'linux(32|64)-sc-vp' || true
