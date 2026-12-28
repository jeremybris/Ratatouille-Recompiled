#!/bin/bash
# Starts levels one after another in one test copy and pictures each, walking a little first.
# usage: SLOT=n tools/levels.sh <seconds,...> "<LEVEL CHARACTER>"... ; pictures in analysis/lv_<LEVEL>.png
cd "$(dirname "$0")/.." || exit 1
mkdir -p analysis
at=$1; shift
for l in "$@"; do
  w=${l#PlayLevel* }; n=lv_${w%% *}
  NOBUILD=1 LINES_OUT=400 bash tools/test.sh "$n" "$at" "$l" "${SCRIPT:-tools/scripts/walk.txt}" > analysis/$n.out 2>&1
  f=$(ls analysis/$n-*.png 2>/dev/null | wc -l); bad=$(grep -ci "crash\|access violation\|trap\|not running\|no frame\|\[error\]" analysis/$n.out)
  echo "$l: $f pictures, $bad bad lines"; grep -i "crash\|access violation\|trap\|not running\|no frame\|\[error\]" analysis/$n.out | head -4
done
