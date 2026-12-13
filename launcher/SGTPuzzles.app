#!/bin/sh

# PocketBook firmware 6.11.1480+ refuses to load system libraries that request
# an executable stack (libinkview.so does). Same workaround as KOReader:
# https://github.com/koreader/koreader/pull/15730
export GLIBC_TUNABLES="${GLIBC_TUNABLES}${GLIBC_TUNABLES:+:}glibc.rtld.execstack=2"

DIR="$(dirname "$0")/sgtpuzzles"
[ -x "$DIR/SGTPuzzles.bin" ] || DIR=/mnt/ext1/applications/sgtpuzzles

# Loader errors (if any) end up here, since the device shows none.
exec "$DIR/SGTPuzzles.bin" "$@" 2>"$DIR/stderr.log"
