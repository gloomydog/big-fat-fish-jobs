#!/bin/bash
# 紹介動画のカットを撮る。  tools/trailer/make.sh 作業場所 [カットの名前...]   (表示の言葉は L=0 英語 / 1 中国語 / 2 日本語)
set -e; cd "$(dirname "$0")"; T=$PWD; O=$1; shift; mkdir -p "$O"; make -s
b=0; while read -r n k a; do [[ -z $n || $n = \#* ]] && continue
  len=$(awk "BEGIN{printf \"%d\", int(($b+$k)*60*240/162+.5)-int($b*60*240/162+.5)}"); b=$((b+k))
  [ $# -eq 0 ] || [[ " $* " = *" $n "* ]] || continue
  echo "$n len=$len lang=${L:-0} $a"; done < shots.txt | (cd "$O" && xargs -P 3 -L1 "$T/shoot")
