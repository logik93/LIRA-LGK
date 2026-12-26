#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $(uname -s) == Darwin ]] || { echo "Run on macOS with Xcode tools" >&2; exit 1; }
./bootstrap.sh
export MACOSX_DEPLOYMENT_TARGET=11.0
stage=$(mktemp -d "$PWD/build-mac.XXXXXX")
for arch in x86_64 arm64; do
    mkdir -p "$stage/$arch"
    # Isolate DGL object files and dependency files for each architecture.
    git -C vendor/DPF archive HEAD | tar -xf - -C "$stage/$arch"
    git -C vendor/DPF/dgl/src/pugl-upstream archive HEAD | tar -xf - -C "$stage/$arch/dgl/src/pugl-upstream"
    make -j3 TARGET_MACHINE="$arch-apple-darwin" NOOPT=true DPF_PATH="$stage/$arch" DPF_BUILD_DIR="$stage/objects-$arch" \
         DPF_TARGET_DIR="$stage/bin-$arch" CC=clang CXX=clang++ PKG_CONFIG=false \
         CFLAGS="-arch $arch" CXXFLAGS="-std=c++17 -arch $arch" LDFLAGS="-arch $arch"
done
out="$PWD/bin/mac"
mkdir -p "$out"
for ext in vst3 clap; do
    bundle="LYRA-LGK.$ext"
    exe="$bundle/Contents/MacOS/LYRA-LGK"
    ditto "$stage/bin-x86_64/$bundle" "$out/$bundle"
    lipo -create "$stage/bin-x86_64/$exe" "$stage/bin-arm64/$exe" -output "$out/$exe"
    lipo -verify_arch x86_64 arm64 "$out/$exe"
    plist="$out/$bundle/Contents/Info.plist"
    plutil -replace CFBundleIdentifier -string "com.wavelogik.lyra-lgk.$ext" "$plist"
    plutil -replace CFBundleVersion -string 1.6.0 "$plist"
    codesign --force --sign - "$out/$bundle"
    codesign --verify --strict "$out/$bundle"
    file "$out/$exe"
done
cp -R LICENSE README.md BUILD.md docs licenses original "$out/"
(cd "$out" && zip -qr ../LYRA-LGK-v1.6.0-macOS-universal.zip LYRA-LGK.* LICENSE README.md BUILD.md docs licenses original)
