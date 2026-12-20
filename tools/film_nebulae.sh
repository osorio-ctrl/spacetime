#!/usr/bin/env bash
# Linux Vulkan readback. The movie uses a fixed simulation step, independent of device FPS.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/neb}
out="$build/film"
mkdir -p "$out"
: > "$out/list.txt"
shot(){
    local id=$1
    "$build/render" --shaders "$build/spv" --gesture 28 "$id" 0 --dt .05555555556 \
        --orbit "$2" "$3" "$4" --warmup 3 --width 360 --height 640 --frames 72 \
        --quality 2 --sequence "$out/$id"
    ffmpeg -loglevel error -y -framerate 18 -i "$out/$id/%06d.png" -frames:v 72 \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 16 "$out/$id.mp4"
    echo "file '$id.mp4'" >> "$out/list.txt"
}
shot 1 .89 -.24 .17
shot 2 -.92 .34 .27
shot 3 .45 .44 .13
shot 4 -.87 .25 .11
shot 5 1.12 .14 .33
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/nebulosas.mp4"
