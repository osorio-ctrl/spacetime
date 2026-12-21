#!/usr/bin/env bash
# Reproduce the film with the native renderer and a fixed 1/18 s step.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/cosmos}
modules=${2:-$build/spv}
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
out="$build/tour"
mkdir -p "$out"
: > "$out/list.txt"
capture(){
    "$build/render" --shaders "$modules" --width 360 --height 640 --quality 2 \
        --dt .05555555556 --warmup 3 "$@"
}
clip(){
    local seq="$out/$1"
    mkdir -p "$seq"
    capture --gesture "$2" "$3" 0 --orbit "$4" "$5" "$6" --frames "$7" --sequence "$seq"
    ffmpeg -loglevel error -y -framerate 18 -i "$seq/%06d.png" -frames:v "$7" \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 16 "$seq.mp4"
    echo "file '$1.mp4'" >> "$out/list.txt"
}
clip hand 28 15 -.26 .09 .18 54
clip pillars 28 6 .27 -.11 .16 54
clip orion 28 7 -.33 .21 .22 54
clip ink 28 8 .26 -.08 -.09 36
clip carina 28 9 -.23 .11 .12 36
clip lagoon 28 10 .38 .14 .09 36
clip rose 28 11 -.42 -.18 .12 36
clip tarantula 28 12 .26 -.14 .14 36
clip cloud 28 13 -.42 .27 .12 36
clip nucleus 28 14 .46 .24 -.11 36
clip web 23 4 .24 -.17 .29 54
clip flight 23 6 .1 -.16 3.27 162
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/cosmos.mp4"
