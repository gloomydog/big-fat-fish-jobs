#!/bin/sh
# 描画まで通す検証を、相手と種を変えて同時に走らせる。画面 (OpenGL 3.3) が要る
cd "$(dirname "$0")/.." || exit 1
d=$(mktemp -d) || exit 1; pids=
for f in 0 1 2 3; do mkdir "$d/$f"; ASAN_OPTIONS=detect_leaks=0 FOE=$f SLANG=$((f%3)) ./tests/fuzzgl "$d/$f" fuzz $((f+1)) "${FRAMES:-6000}" >"$d/$f.txt" 2>&1 & pids="$pids $!"; done
r=0; for p in $pids; do wait "$p" || r=1; done
cat "$d"/*.txt; rm -r "$d"; exit $r
