#!/usr/bin/env bash
# Builds both variants: 120hz-force.elf (release) and 120hz-force-debug.elf (debug).
#
# Requirements:
#   - PS5 payload SDK   (env PS5_PAYLOAD_SDK)   https://github.com/ps5-payload-dev/pacbrew-repo
#   - PS4 payload SDK   (env PS4_PAYLOAD_SDK)   https://github.com/ps4-payload-dev/pacbrew
#       (only needed by the shellcode step, because the payload itself is PS5-only)
#   - keystone + zydis installed, so that host/shellcode_gen.cpp can link -lkeystone -lZydis
#
# .github/workflows/build.yml reproduces the build automatically.
set -euo pipefail

: "${PS5_PAYLOAD_SDK:?set PS5_PAYLOAD_SDK to your ps5-payload-sdk install}"
: "${PS4_PAYLOAD_SDK:?set PS4_PAYLOAD_SDK (needed by the shellcode generator)}"

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$here"
jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || nproc 2>/dev/null || echo 1)"

echo ">> generating shellcode"
bash host/shellcode_build.sh

echo ">> building PS5 payload (release)"
b="$here/build_ps5"
"$PS5_PAYLOAD_SDK/bin/prospero-cmake" -B "$b" -DCMAKE_VERBOSE_MAKEFILE=OFF --fresh
"$PS5_PAYLOAD_SDK/bin/prospero-cmake" --build "$b" -j "$jobs"

echo ">> building PS5 payload (debug)"
bd="$here/build_ps5_debug"
"$PS5_PAYLOAD_SDK/bin/prospero-cmake" -B "$bd" -DFORCE120HZ_DEBUG=ON -DCMAKE_VERBOSE_MAKEFILE=OFF --fresh
"$PS5_PAYLOAD_SDK/bin/prospero-cmake" --build "$bd" -j "$jobs"

echo ">> done:"
echo "   $b/120hz-force/120hz-force.elf"
echo "   $bd/120hz-force/120hz-force-debug.elf"
