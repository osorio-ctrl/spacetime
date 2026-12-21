#!/usr/bin/env bash
# Native Vulkan readback. 20 samples/s, accelerated time for the last three shots.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/days}
modules=${2:-$build/spv}
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
out="$build/film"
mkdir -p "$out"
: > "$out/list.txt"
clip(){
    local name="$1" count="$2" seq="$out/$1"
    shift 2
    mkdir -p "$seq"
    "$build/render" --shaders "$modules" --width 432 --height 600 --quality 2 \
        --dt .05 --warmup 2 "$@" --frames "$count" --sequence "$seq"
    ffmpeg -loglevel error -y -framerate 20 -i "$seq/%06d.png" -frames:v "$count" \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 16 "$seq.mp4"
    echo "file '$name.mp4'" >> "$out/list.txt"
}
clip parque 50 --gesture 29 6 4 --orbit .18 .03 .04
clip claro 50 --gesture 29 7 4 --orbit -.105 -.02 .45
clip farola 50 --gesture 29 8 4 --orbit .095 -.03 .06
clip rio 50 --gesture 29 9 4 --orbit -.26 .03 .01
clip avenida 50 --gesture 29 10 4 --orbit .01 -.05 .14
clip vuelta 120 --gesture 30 5 0 --gesture 30 -1 0 --gesture 31 1 0 --gesture 8 2.302585 0
clip tierra 100 --gesture 15 4 0 --gesture 31 1 0 --gesture 8 2.484907 0
clip luna 160 --gesture 31 2 0 --gesture 31 1 0 --gesture 8 2.014903 0
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/viaje.mp4"
