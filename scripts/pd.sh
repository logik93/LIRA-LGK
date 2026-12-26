#!/bin/bash
set -eu
dest=$1
mkdir -p "$dest/libs" "$dest/pure-data"
if [[ ! -f $dest/Makefile ]]; then
    cp -R vendor/libpd/{Makefile,libpd_wrapper} "$dest/"
    cp -R vendor/libpd/pure-data/src "$dest/pure-data/"
    sed 's/^	ar rcs/	$(AR) rcs/' vendor/libpd/Makefile > "$dest/Makefile"
fi
shift
make -C "$dest" libs/libpd.a MULTI=true SETLOCALE=false UTIL=false EXTRA=false OPT_CFLAGS="-O2 -fvisibility=hidden" "$@"
