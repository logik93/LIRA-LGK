#!/bin/sh
set -eu
cd "$(dirname "$0")"
rev=b2db699be0a10fb06690313ac5e097bfb4fe5d66
if [ ! -d vendor/DPF ]; then
    git clone --no-checkout https://github.com/DISTRHO/DPF.git vendor/DPF
    git -C vendor/DPF checkout --detach "$rev"
fi
test "$(git -C vendor/DPF rev-parse HEAD)" = "$rev" || {
    echo "Expected DPF $rev in vendor/DPF" >&2
    exit 1
}
git -C vendor/DPF submodule update --init --recursive
pdrev=ba0dc63262901d658af8bbda5e619a60fa975e78
if [ ! -d vendor/libpd ]; then
    git clone --no-checkout https://github.com/libpd/libpd.git vendor/libpd
    git -C vendor/libpd checkout --detach "$pdrev"
fi
test "$(git -C vendor/libpd rev-parse HEAD)" = "$pdrev"
git -C vendor/libpd submodule update --init pure-data
