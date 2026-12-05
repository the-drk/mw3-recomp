#!/usr/bin/env bash
# Local only: never upload this target's game-derived outputs as CI artifacts.
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
: "${PS4_KIT:?Set PS4_KIT to your pinned ps4-kit checkout}"
: "${MW3_PS4_PPC_DIR:?Set MW3_PS4_PPC_DIR to your private generated campaign tree}"
: "${MW3_PS4_XEX:?Set MW3_PS4_XEX to the XEX used to generate that tree}"
: "${MW3_PS4_SIMDE:?Set MW3_PS4_SIMDE to the recompiler thirdparty/simde directory}"
source "$PS4_KIT/toolchain/env.sh"
B="${MW3_PS4_BUILD_DIR:-$PSB/build/mw3-boot}"
ps4_cmake -S "$ROOT" -B "$B" -G Ninja \
    -DPS4_KIT="$PS4_KIT" -DPS4_KIT_NETFS=OFF -DMW3_PS4_BOOT=ON \
    -DMW3_PS4_PPC_DIR="$MW3_PS4_PPC_DIR" -DMW3_PS4_XEX="$MW3_PS4_XEX" \
    -DMW3_PS4_SIMDE="$MW3_PS4_SIMDE" "$@"
cmake --build "$B" --parallel "${MW3_PS4_JOBS:-2}"
echo "Private headless game build: $B/mw3_ps4_boot_eboot/eboot.bin"
echo 'No package was published. This build is not a validated game boot.'
