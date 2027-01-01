# Source from Bash on the prepared Linux build machine.
root=${LYRA_TOOLS:-/workspace}
export ARMROOT="$root/pkg/arm/root" SDKROOT="$root/osx/MacOSX14.5.sdk"
export PKG_CONFIG_SYSROOT_DIR="$root/pkg/root"
export PKG_CONFIG_LIBDIR="$PKG_CONFIG_SYSROOT_DIR/usr/lib/x86_64-linux-gnu/pkgconfig:$PKG_CONFIG_SYSROOT_DIR/usr/share/pkgconfig"
export PYTHONPATH="$root/libs${PYTHONPATH:+:$PYTHONPATH}"
export LD_LIBRARY_PATH="$root/osx/root/usr/lib/x86_64-linux-gnu:$ARMROOT/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PATH="$root/pkg/root/usr/bin:$ARMROOT/usr/bin:$root/osx/root/usr/lib/llvm-19/bin:$root/llvm/bin:$root/osx/apple-codesign-0.29.0-x86_64-unknown-linux-musl:$PATH"
