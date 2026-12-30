#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The engine alone (tuning, stuck notes, a long random beating; the tape), then the whole app in the simulator
set -e
cd "$(dirname "$0")/.."
OUT=$(mktemp -d)
for t in engine tape; do
    cc -O2 -w -o "$OUT/$t" "tests/$t.c" -lm
    "$OUT/$t" > "$OUT/$t.txt"
done
grep -q 'pallissa: mostres dolentes 0, veus penjades 0' "$OUT/engine.txt"
! grep -E 'penjades [1-9]' "$OUT/engine.txt"
grep -q 'dolentes 0 pallissa' "$OUT/tape.txt"
python3 base/tools/build.py app --host
app/build/host/porxo_host tests/song.txt "$OUT"
app/build/host/porxo_host tests/english.txt "$OUT"
echo "all tests passed"
