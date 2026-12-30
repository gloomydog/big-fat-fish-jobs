#!/bin/sh
# 4人の相手ごとの検証を手分けして走らせ、1つでも失敗したら失敗で終わる。一度に走らせる数は JOBS (既定は CPU の数 - 2)
cd "$(dirname "$0")" || exit 1
n=$(nproc); j=${JOBS:-$((n>3?n-2:1))}; d=$(mktemp -d) || exit 1
for f in 0 1 2 3; do for a in "fuzz3 moves 0" "fuzz3 moves 1" "fuzz3 moves 2" "fuzz3 fuzz $((f+1))" "bot3 0" "bot3 1" "bot3 2" "bot3 3" "bot3 rules" "bot3 roam"; do echo "$f $a"; done; done | { echo "0 fuzz3 run"; cat; } |
  D=$d xargs -P "$j" -L1 sh -c 'o="$D/$0_$1_$2$3"; { echo "== 相手$0 $1 $2 $3"; FOE=$0 ./$1 $2 $3; } >"$o" 2>&1'
r=$?; cat "$d"/*; rm -r "$d"; exit $r
