#!/bin/bash
set -eu
# DPF assumes GCC and an x86 stack on Windows. Keep its graphics and
# format flags but remove options unsupported by LLVM-MinGW on ARM64.
if [[ ${1:-} == clang || ${1:-} == clang++ ]]; then
    compiler=aarch64-w64-mingw32-$1
    shift
    args=()
    for flag in "$@"; do
        case "$flag" in
            -posix|-mstackrealign|-static-libgcc|-static-libstdc++) ;;
            *) args+=("$flag") ;;
        esac
    done
    exec "$compiler" "${args[@]}"
fi
cd "$(dirname "$0")/.."
driver="$PWD/scripts/windows-arm64.sh"
exec make -j3 WINDOWS=true VST3_BINARY_DIR=Contents/arm64-win \
    CC="$driver clang" CXX="$driver clang++" DPF_BUILD_DIR="$PWD/build/arm64-windows" \
    AR=aarch64-w64-mingw32-ar PKG_CONFIG=false "$@"
