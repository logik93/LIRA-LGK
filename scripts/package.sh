#!/bin/bash
set -euo pipefail
umask 022
cd "$(dirname "$0")/.."
version=${1:?version}
grep -Fq "d_version(${version//./,})" Plugin.cpp
mkdir -p bin/mac bin/packages
for ext in vst3 clap; do
    bundle=LYRA-LGK.$ext
    exe=$bundle/Contents/MacOS/LYRA-LGK
    cp -R "bin/mac-x86_64/$bundle" bin/mac/
    llvm-lipo -create bin/mac-{x86_64,arm64}/"$exe" -output "bin/mac/$exe"
    llvm-lipo "bin/mac/$exe" -verify_arch x86_64 arm64
    python3 - "bin/mac/$bundle/Contents/Info.plist" "$ext" "$version" <<'PY'
import plistlib, sys
from pathlib import Path
path = Path(sys.argv[1])
info = plistlib.loads(path.read_bytes())
info.update(CFBundleIdentifier='com.wavelogik.lyra-lgk.' + sys.argv[2],
            CFBundleVersion=sys.argv[3], CFBundleShortVersionString=sys.argv[3])
path.write_bytes(plistlib.dumps(info))
PY
    rcodesign sign "bin/mac/$bundle"
done
python3 scripts/check-mac.py
package() {
    local out="$PWD/bin/packages/LYRA-LGK-$version-$2.zip"
    local stage
    stage=$(mktemp -d "$PWD/build/package.XXXXXXXX")
    cp -R "bin/$1"/LYRA-LGK.{vst3,clap} LICENSE README.md BUILD.md docs licenses original "$stage/"
    chmod -R a+rX "$stage"
    (cd "$stage" && zip -qr package.zip LYRA-LGK.* LICENSE README.md BUILD.md docs licenses original)
    mv "$stage/package.zip" "$out"
    unzip -tq "$out"
}
package . Linux-x64
package linarm Linux-ARM64
package win Windows-x64
package winarm Windows-ARM64
package mac macOS-universal
(cd bin/packages && sha256sum LYRA-LGK-"$version"-*.zip > SHA256SUMS.txt && sha256sum -c SHA256SUMS.txt)
