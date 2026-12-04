#!/bin/sh
set -e
cd "$(dirname "$0")/.."
CC=${CC:-gcc}
RAYLIB_SRC=${RAYLIB_SRC:-$(pwd)/rl-trim/src}
OUT=${TMPDIR:-/tmp/opencode}/classics-tests
mkdir -p "$OUT"
rc=0
for f in tests/test_*.c; do
    n=$(basename "$f" .c)
    if "$CC" -std=c11 -O0 -ffunction-sections -fdata-sections \
        -I"$RAYLIB_SRC" -Isrc "$f" -Wl,--gc-sections -lm -o "$OUT/$n"; then
        "$OUT/$n" || rc=1
    else
        rc=1
    fi
done
exit $rc
