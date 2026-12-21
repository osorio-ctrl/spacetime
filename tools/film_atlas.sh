#!/usr/bin/env bash
# Native Vulkan readback. 20 samples/s, simulation time.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/v24}
modules=${2:-$build/spv}
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
out="$build/film"
mkdir -p "$out"
: > "$out/list.txt"
clip(){
    local name="$1" count="$2" seq="$out/$1"
    shift 2
    mkdir -p "$seq"
    "$build/render" --shaders "$modules" --width 360 --height 504 --quality 2 \
        --dt .05 --warmup 2 "$@" --frames "$count" --sequence "$seq"
    ffmpeg -loglevel error -y -framerate 20 -i "$seq/%06d.png" -frames:v "$count" \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 16 "$seq.mp4"
    echo "file '$name.mp4'" >> "$out/list.txt"
}
clip tierra 196 --gesture 33 0 0 --at 15 3 5 0 --at 84 3 -6 0
clip saturno 44 --gesture 33 2 0 --orbit .31 .04 .14
clip andromeda 135 --gesture 33 3 0 --at 20 3 6 0 --at 83 3 1.4 0
clip orion 134 --gesture 33 4 0 --at 20 3 6 0 --at 82 3 1.4 0
clip choque 98 --gesture 14 6 0
clip fusion 128 --gesture 14 15 0 --advance 172
clip lluvia 45 --gesture 30 1 0 --gesture 30 -1 0 --gesture 32 1 0 --orbit -.10 .05 .2
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/viaje.mp4"
