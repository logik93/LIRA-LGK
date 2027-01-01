#!/bin/bash
# Linux cross builds. Use a fresh build directory after changing toolchains.
set -euo pipefail
cd "$(dirname "$0")/.."
jobs=${JOBS:-4}
if (( !$# )); then set -- win winarm linarm arm64 x86_64; fi
for target; do
(
    export DPF_PATH="$PWD/build/$target-dpf" DPF_TARGET_DIR="$PWD/bin/$target"
    mkdir -p "$DPF_PATH"
    git -C vendor/DPF archive HEAD | tar xf - -C "$DPF_PATH"
    git -C vendor/DPF/dgl/src/pugl-upstream archive HEAD | tar xf - -C "$DPF_PATH/dgl/src/pugl-upstream"
    case "$target" in
    win)
        make -j"$jobs" CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar PKG_CONFIG=false ;;
    winarm)
        scripts/windows-arm64.sh ;;
    linarm)
        make -j"$jobs" CC=aarch64-linux-gnu-gcc CXX=aarch64-linux-gnu-g++ AR=aarch64-linux-gnu-ar \
            LDFLAGS="--sysroot=${ARMROOT:?} -L$ARMROOT/usr/lib/aarch64-linux-gnu" ;;
    arm64|x86_64)
        arch=$target
        flags="--target=$arch-apple-macos11 -isysroot ${SDKROOT:?} -mmacosx-version-min=11.0"
        make -j"$jobs" TARGET_MACHINE="$arch-apple-darwin" NOOPT=true DPF_BUILD_DIR="$PWD/build/mac-$arch" DPF_TARGET_DIR="$PWD/bin/mac-$arch" MACOS=true CC=clang CXX=clang++ AR=llvm-ar PKG_CONFIG=false CFLAGS="$flags" CXXFLAGS="-std=c++17 $flags" LDFLAGS="-fuse-ld=lld $flags"
        ;;
    *) echo "Unknown target $target" >&2; exit 1 ;;
    esac
)
done
