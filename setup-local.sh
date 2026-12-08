#!/usr/bin/env bash
# Builds the local toolchain for build.sh inside .local/ (git-ignored) and
# writes .local/env.sh. Nothing is installed outside the repo.
#
#   bash setup-local.sh
#   source .local/env.sh && bash build.sh
#
# Needs on the host: bash, git, curl, tar, xz, make, python3 (with venv) and a
# C/C++ compiler reachable as clang/clang++ (host/shellcode_build.sh calls clang++).
# Hosts: macOS arm64 and Linux x86_64.
#
# Versions are pinned so two machines get the same toolchain. The CI
# (.github/workflows/build.yml) runs this same script, so its cache key is the
# hash of this file: changing a version here is what updates the CI toolchain.
# shortcut: downloads are pinned by tag/commit only, no checksums; add sha256
# checks if a release asset is ever replaced upstream.
set -euo pipefail

# LLVM 20+ takes another path in prospero-clang++ (SCE_PROSPERO_SDK_DIR); the
# releases tested on a PS5 were built with clang 21, so stay on 21.
LLVM_VER=21.1.8
CMAKE_VER=3.31.10        # cmake 4 rejects keystone's CMakeLists
NINJA_VER=1.13.2
PYELFTOOLS_VER=0.33
GAWK_VER=5.4.2           # host/shellcode_build.sh uses gawk's 3-argument match()
PS4_PACBREW_TAG=v0.3.2
PS5_PACBREW_TAG=v0.41.1
PS4_SDK_SHA=ec404898c2829712d9b774cbf5ee6ad5c388a949
PS5_SDK_SHA=6dfb63e80473652badecb1bbe56897a884fd0733
KEYSTONE_SHA=caaef8266e67e949b72ae8cbe48735a8247e2adb  # same fork as the CI
ZYDIS_SHA=4b31c345c9ada8c34d0a7a1d789c0f08f844d851

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
L="$here/.local"
mkdir -p "$L/bin" "$L/dl" "$L/src"
jobs="$(getconf _NPROCESSORS_ONLN)"

case "$(uname -s)-$(uname -m)" in
    Darwin-arm64) llvm_pkg="LLVM-$LLVM_VER-macOS-ARM64" ;;
    Linux-x86_64) llvm_pkg="LLVM-$LLVM_VER-Linux-X64" ;;
    *)
        echo "unsupported host $(uname -s)-$(uname -m)" >&2
        exit 1
        ;;
esac

# A step runs once per version: its stamp is written only after it succeeds.
done_() { [ -e "$L/.stamp-$1" ]; }
mark() { touch "$L/.stamp-$1"; }

# fetch <url> <commit> <dir>: shallow checkout of one commit
fetch() {
    rm -rf "$3"
    git init -q "$3"
    git -C "$3" fetch -q --depth 1 "$1" "$2"
    git -C "$3" checkout -q FETCH_HEAD
}

# download <url> <dir>: each download in its own directory, prints the file path
download() {
    rm -rf "$2"
    mkdir -p "$2"
    curl -fsSL -o "$2/${1##*/}" "$1"
    echo "$2/${1##*/}"
}

export PATH="$L/bin:$L/venv/bin:$PATH"
export LLVM_CONFIG="$L/llvm/bin/llvm-config"

# Checked by version, not by stamp: the CI cache leaves llvm/ out (8 GB
# unpacked), and a linked host LLVM may change version under us.
if [ "$("$LLVM_CONFIG" --version 2>/dev/null)" != "$LLVM_VER" ]; then
    rm -rf "$L/llvm"
    host_llvm_config="$(command -v "llvm-config-${LLVM_VER%%.*}" || true)"
    if [ -n "$host_llvm_config" ] && [ "$("$host_llvm_config" --version)" = "$LLVM_VER" ]; then
        # same version already on the host (the CI image has it): link it. The
        # llvm.org Linux package's ld.lld needs libxml2.so.2, missing on Ubuntu 26.04.
        echo ">> LLVM $LLVM_VER from the host ($("$host_llvm_config" --prefix))"
        ln -s "$("$host_llvm_config" --prefix)" "$L/llvm"
    else
        echo ">> LLVM $LLVM_VER"
        f="$(download "https://github.com/llvm/llvm-project/releases/download/llvmorg-$LLVM_VER/$llvm_pkg.tar.xz" "$L/dl/llvm")"
        mkdir -p "$L/llvm"
        tar xJf "$f" -C "$L/llvm" --strip-components 1
    fi
fi

if ! done_ "venv-$CMAKE_VER-$NINJA_VER-$PYELFTOOLS_VER"; then
    echo ">> cmake $CMAKE_VER, ninja $NINJA_VER, pyelftools $PYELFTOOLS_VER"
    rm -rf "$L/venv"
    python3 -m venv "$L/venv"
    "$L/venv/bin/pip" install -q --disable-pip-version-check \
        "cmake==$CMAKE_VER" "ninja==$NINJA_VER" "pyelftools==$PYELFTOOLS_VER"
    mark "venv-$CMAKE_VER-$NINJA_VER-$PYELFTOOLS_VER"
fi

if ! awk --version 2>/dev/null | grep -q 'GNU Awk'; then
    echo ">> gawk $GAWK_VER"
    f="$(download "https://ftp.gnu.org/gnu/gawk/gawk-$GAWK_VER.tar.xz" "$L/dl/gawk")"
    rm -rf "$L/src/gawk-$GAWK_VER"
    tar xJf "$f" -C "$L/src"
    (cd "$L/src/gawk-$GAWK_VER" && ./configure -q --prefix="$L" --disable-nls >/dev/null &&
        make -s -j"$jobs" >/dev/null && make -s install >/dev/null)  # installs bin/awk too
fi

if ! command -v nproc >/dev/null; then
    printf '#!/bin/sh\ngetconf _NPROCESSORS_ONLN\n' >"$L/bin/nproc"  # build.sh calls nproc
    chmod +x "$L/bin/nproc"
fi

# cmake_install <src> <build>: Release build installed into .local
cmake_install() {
    cmake -S "$1" -B "$2" -G Ninja -Wno-dev -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$L" -DCMAKE_INSTALL_LIBDIR=lib "${@:3}" >/dev/null
    cmake --build "$2" -j"$jobs" >/dev/null
    cmake --install "$2" >/dev/null
}

if ! done_ "keystone-$KEYSTONE_SHA"; then
    echo ">> keystone ${KEYSTONE_SHA:0:7}"
    fetch https://github.com/imheresamir/keystone "$KEYSTONE_SHA" "$L/src/keystone"
    cmake_install "$L/src/keystone" "$L/src/keystone/build" -DBUILD_SHARED_LIBS=OFF -DLLVM_TARGETS_TO_BUILD=X86
    mark "keystone-$KEYSTONE_SHA"
fi

if ! done_ "zydis-$ZYDIS_SHA"; then
    echo ">> zydis ${ZYDIS_SHA:0:7} and zycore"
    fetch https://github.com/zyantific/zydis.git "$ZYDIS_SHA" "$L/src/zydis"
    git -C "$L/src/zydis" submodule update -q --init --depth 1
    cmake_install "$L/src/zydis" "$L/src/zydis/build" \
        -DZYDIS_BUILD_TOOLS=OFF -DZYDIS_BUILD_EXAMPLES=OFF -DZYDIS_BUILD_MAN=OFF
    cmake_install "$L/src/zydis/dependencies/zycore" "$L/src/zydis/zycore-build"
    mark "zydis-$ZYDIS_SHA"
fi

# sdk <ps4|ps5> <pacbrew repo> <pacbrew tag> <sdk commit>: same steps as the CI
sdk() {
    local dest="$L/opt/$1-payload-sdk"
    echo ">> $1 SDK (pacbrew $3, sdk ${4:0:7})"
    local f
    f="$(download "https://github.com/$2/releases/download/$3/$1-payload-dev.tar.gz" "$L/dl/$1")"
    rm -rf "$dest"
    tar xzf "$f" -C "$L"  # the tarball holds opt/<console>-payload-sdk/
    fetch "https://github.com/$1-payload-dev/sdk.git" "$4" "$L/src/$1-sdk"
    make -C "$L/src/$1-sdk" DESTDIR="$dest" clean install -j"$jobs" >/dev/null
}

# the SDK libs are compiled with LLVM, so a new LLVM rebuilds them too
if ! done_ "ps4-sdk-$PS4_PACBREW_TAG-$PS4_SDK_SHA-llvm-$LLVM_VER"; then
    sdk ps4 ps4-payload-dev/pacbrew "$PS4_PACBREW_TAG" "$PS4_SDK_SHA"
    mark "ps4-sdk-$PS4_PACBREW_TAG-$PS4_SDK_SHA-llvm-$LLVM_VER"
fi

if ! done_ "ps5-sdk-$PS5_PACBREW_TAG-$PS5_SDK_SHA-llvm-$LLVM_VER"; then
    sdk ps5 ps5-payload-dev/pacbrew-repo "$PS5_PACBREW_TAG" "$PS5_SDK_SHA"
    mark "ps5-sdk-$PS5_PACBREW_TAG-$PS5_SDK_SHA-llvm-$LLVM_VER"
fi

cat >"$L/env.sh" <<'EOF'
# Written by setup-local.sh. Usage, from anywhere in the repo:
#   source .local/env.sh && bash build.sh
L="$(git rev-parse --show-toplevel)/.local"
# bin/ first: gawk as awk and the nproc shim, when the host lacks them
export PATH="$L/bin:$L/venv/bin:$PATH"
export LLVM_CONFIG="$L/llvm/bin/llvm-config"
export PS4_PAYLOAD_SDK="$L/opt/ps4-payload-sdk"
export PS5_PAYLOAD_SDK="$L/opt/ps5-payload-sdk"
# keystone + zydis for host/shellcode_gen.cpp
export CPATH="$L/include${CPATH:+:$CPATH}"
export LIBRARY_PATH="$L/lib${LIBRARY_PATH:+:$LIBRARY_PATH}"
EOF

echo ">> done. Next: source .local/env.sh && bash build.sh"
