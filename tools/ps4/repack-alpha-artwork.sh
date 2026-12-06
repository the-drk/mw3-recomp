#!/usr/bin/env bash
# Local packaging only; existing private alpha runtime is reused unchanged.
set -euo pipefail
src="$(cd "$(dirname "$0")/../.." && pwd)"
build_root="${MW3_PS4_BUILD_ROOT:-/root/ps4kit-build}"
kit="${PS4_KIT:-/root/ps4-kit}"
stage="$build_root/build/mw3-boot/stage"
out="$build_root/out/mw3-alpha-artwork"
mkdir -p "$out"
test -f "$stage/eboot.bin"
test -f "$src/docs/media/ps4/icon0.png"
cp "$src/docs/media/ps4/icon0.png" "$stage/sce_sys/icon0.png"
export NO_RIGHT_SPRX=1
bash "$kit/scripts/make-pkg.sh" "$stage" MWBT00001 "COD MW3" 00.15 MW3BOOT "$out"
cp "$out/IV0000-MWBT00001_00-MW3BOOT000000000.pkg" "$out/MW3-PS4-Alpha-1-00.15.pkg"
(cd "$out" && sha256sum MW3-PS4-Alpha-1-00.15.pkg > MW3-PS4-Alpha-1-00.15.pkg.sha256)
