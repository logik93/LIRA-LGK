#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
make test
g++ -std=c++17 -Ivendor/DPF/distrho/src tests/clap.cpp -ldl -o build/clap-test
build/clap-test bin/LYRA-LGK.clap
python3 tests/host.py
g++ -std=c++17 -I. -Ivendor/DPF/distrho/src -Ivendor/libpd/libpd_wrapper -Ivendor/libpd/pure-data/src tests/reference.cpp build/pd-native/libs/libpd.a -ldl -pthread -o build/ref
for pair in "44100 64" "48000 128" "48000 257" "96000 511" "192000 512"; do
    build/ref bin/LYRA-LGK.clap $pair classic || exit 1
    build/ref bin/LYRA-LGK.clap $pair smooth || exit 1
done
g++ -O2 -std=c++17 -I. -Ivendor/libpd/libpd_wrapper -Ivendor/libpd/pure-data/src tests/tuning.cpp build/pd-native/libs/libpd.a -ldl -pthread -o build/tuning
build/tuning
python3 tests/pitch110.py
