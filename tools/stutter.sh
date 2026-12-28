#!/bin/bash
# Frame times as the player has them: borderless, vsync, HDR, 16x, with the PC's own load beside it.
# usage: tools/stutter.sh <name> <fps cap> [level] [script] [end s]   (SLOT=n; MORE=a=1,b=2 adds settings; one run at a time, the screen is shared)
cd "$(dirname "$0")/.." || exit 1
end=${5:-46}
export XBE_PERF=1 DISPLAY_MODE=borderless NOBUILD=1 SLOT=${SLOT:-0} LINES_OUT=1
export SETTINGS="hdr_output=true,vsync=true,anisotropic_filtering=16,console_contrast=true,fps_counter=true,fps_cap=$2${MORE:+,$MORE}"
mkdir -p analysis/stutter
powershell -NoProfile -Command "Start-Sleep 14; (Get-Counter '\\Processor(_Total)\\% Processor Time' -SampleInterval $((end-16)) -MaxSamples 1).CounterSamples[0].CookedValue" > "analysis/stutter/$1.load" &
bash tools/test.sh "st_$1" "$end" "${3:-MB P_REMY}" "${4:-tools/scripts/speed.txt}" > /dev/null
wait
mv analysis/st_$1.log "analysis/stutter/$1.log"; rm -f analysis/st_$1*
python -P tools/stutter.py "analysis/stutter/$1.log" 14 $((end-1))
echo "  processor $(tr -d '\r\n' < "analysis/stutter/$1.load" | cut -c1-4)% busy"
