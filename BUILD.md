# Building LYRA-LGK 2.0.1

Use a fresh source directory for each target. DPF caches platform-specific graphics objects in its own tree. Use paths without spaces. The build needs Python 3, Bash, Git, C++17, GNU Make, awk and od. Run commands from the repository root. The bootstrap script checks out pinned DPF, Pugl, libpd and Pure Data revisions.

## Linux

On Debian or Ubuntu:

```sh
sudo apt install git build-essential pkg-config libgl-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev
./bootstrap.sh
make -j4
make test
```

The VST3 and CLAP builds are in `bin/`. For ARM64 cross-compilation, provide an AArch64 GNU toolchain and a target sysroot containing the same graphics development libraries. Point pkg-config at the target sysroot.

```sh
export PKG_CONFIG_SYSROOT_DIR="$SYSROOT"
export PKG_CONFIG_LIBDIR="$SYSROOT/usr/lib/aarch64-linux-gnu/pkgconfig:$SYSROOT/usr/share/pkgconfig"
make -j4 CC=aarch64-linux-gnu-gcc CXX=aarch64-linux-gnu-g++ AR=aarch64-linux-gnu-ar LDFLAGS="--sysroot=$SYSROOT"
```

The Linux CLAP smoke test loads the shared object, checks sample-offset MIDI and renders stereo audio. The VST3 test requires Python with pedalboard, mido and numpy.

```sh
g++ -std=c++17 -Ivendor/DPF/distrho/src tests/clap.cpp -ldl -o build/clap-test
build/clap-test bin/LYRA-LGK.clap
python3 tests/host.py
```

The build embeds the original Pd patch and compiles libpd with multiple instances. Run the Linux CLAP comparison from the repository root after the native build.

```sh
g++ -std=c++17 -I. -Ivendor/DPF/distrho/src -Ivendor/libpd/libpd_wrapper -Ivendor/libpd/pure-data/src tests/reference.cpp build/pd-native/libs/libpd.a -ldl -pthread -o build/ref
for pair in "44100 64" "48000 128" "48000 257" "96000 511" "192000 512"; do
    build/ref bin/LYRA-LGK.clap $pair classic || exit 1
    build/ref bin/LYRA-LGK.clap $pair smooth || exit 1
done
```

## Windows

Cross-compile for x64 with MinGW-w64 POSIX on Debian:

```sh
sudo apt install git make g++-mingw-w64-x86-64-posix
./bootstrap.sh
make -j4 CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar PKG_CONFIG=false
```

For ARM64, put the UCRT LLVM-MinGW toolchain on PATH in a separate source directory:

```sh
./bootstrap.sh
./scripts/windows-arm64.sh
```

## macOS

With Xcode command line tools installed, run `./scripts/macos.sh`. This builds x86_64 and arm64 separately, combines the binaries with lipo and ad hoc signs both bundles. The Universal ZIP is written to bin.

## Release verification

Linux x64 VST3 and CLAP were exercised in test hosts. The DSP tests cover 44.1, 48, 96 and 192 kHz, pitch smoothing, phase continuity, all 64 factory sounds, MIDI Unison, note priority, quantization and feedback. Pedalboard emitted DPF lifecycle warnings during the VST3 test. The Linux editor was checked separately using JACK and a virtual X display. Windows, Linux ARM64 and macOS were cross-compiled. Binary architectures and entry points were inspected without running those builds in a native DAW.

Release macOS binaries were built from Linux using Clang 19, LLD and a macOS 14.5 SDK, merged with llvm-lipo and ad hoc signed with apple-codesign. No Developer ID or notarization is included.

## Oscillator 1 pitch test

Run the following commands at the repository root. The VST3 test requires pedalboard and NumPy. Both tests compare the same 110 Hz target in Smooth and Classic with the left bank pitch at 64.

```sh
g++ -O2 -std=c++17 -I. -Ivendor/libpd/libpd_wrapper -Ivendor/libpd/pure-data/src tests/tuning.cpp build/pd-native/libs/libpd.a -ldl -pthread -o build/tuning
build/tuning
python3 tests/pitch110.py
```
