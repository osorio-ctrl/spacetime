#!/usr/bin/env bash
# Native Vulkan readback. 20 samples/s, simulation time.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/living}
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
clip descenso 170 --gesture 30 5 0 --gesture 30 -14 0
clip plaza 55 --gesture 30 5 0 --gesture 30 -7 0 --orbit -.19 .03 .22
clip galeria 48 --gesture 30 5 0 --gesture 30 -8 0 --orbit .19 -.02 .15
clip casa 48 --gesture 30 5 0 --gesture 30 -9 0 --orbit -.35 .03 .14
clip canal 60 --gesture 30 5 0 --gesture 30 -10 0 --orbit -.21 -.02 .14
clip pista 65 --gesture 30 300689 0 --gesture 30 -13 0
clip calle 56 --gesture 30 5 0 --gesture 30 -1 0 --orbit .1 .02 .14
clip lluvia 58 --gesture 30 5 0 --gesture 30 -1 0 --gesture 32 1 0
clip tornado 130 --gesture 30 5 0 --gesture 30 -1 0 --gesture 32 2 0 --advance 14
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/viaje.mp4"
