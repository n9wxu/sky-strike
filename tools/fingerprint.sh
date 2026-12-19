#!/bin/sh
# Prove a change left the game's behaviour alone: run host/fingerprint.c's scenarios and keep
# one line per tick (frame hash + sound hash); compare two such runs.
#   tools/fingerprint.sh OUTDIR [BINARY]      run every scenario (BINARY defaults to build/fingerprint)
#   tools/fingerprint.sh --compare A B        report scenarios whose lines differ, and the first tick that does
# To check a refactor: build the previous commit's fingerprint (git archive HEAD into a scratch
# folder, make build/fingerprint there), run both, compare: "0 differ" means the same pictures and sounds.
set -e
if [ "$1" = --compare ]; then
    n=0
    for f in "$2"/*.txt; do
        b="$3/$(basename "$f")"
        if ! cmp -s "$f" "$b"; then
            n=$((n + 1))
            echo "DIFFERS $(basename "$f" .txt): first at tick $(diff "$f" "$b" | sed -n 's/^< \([0-9]*\) .*/\1/p' | head -1)"
        fi
    done
    echo "$(ls "$2"/*.txt | wc -l | tr -d ' ') scenarios, $n differ"
    [ $n = 0 ]
    exit
fi
OUT=${1:?usage: tools/fingerprint.sh OUTDIR [BINARY]}
BIN=${2:-build/fingerprint}
mkdir -p "$OUT"
run() { "$BIN" "$1" "$2" "$3" "$4" > "$OUT/$1-$2-$3.txt" & }
# every scenario twice: the 240x135 framebuffer (1) and the full-resolution canvas calls (hd)
for d in 1 hd; do
    for s in 1 2; do run attract $s $d 8000; done
    for s in 0 1 2 3 4 5 6 7 8 9; do run god $s $d 6000; done
    for s in 1 2 3 4; do run mortal $s $d 6000; done
    for s in 0 1 2 3 4; do run sim $s $d 3000; done
    wait
done
echo "$(ls "$OUT"/*.txt | wc -l | tr -d ' ') scenarios in $OUT"
