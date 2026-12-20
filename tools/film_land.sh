#!/usr/bin/env bash
# Deterministic simulation steps; video playback rate is independent of GPU speed.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/earth}
out="$build/film"
mkdir -p "$out"
: > "$out/list.txt"
shot(){
    local region=$1 skip=$2 count=$3
    "$build/render" --shaders "$build/spv" --gesture 27 "$region" 0 --dt .0833333333 \
        --advance "$skip" --warmup 2 --width 288 --height 512 --frames "$count" \
        --quality 2 --sequence "$out/$region"
    ffmpeg -loglevel error -y -framerate 12 -i "$out/$region/%06d.png" -frames:v "$count" \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 17 "$out/$region.mp4"
    echo "file '$region.mp4'" >> "$out/list.txt"
}
shot 1 25 30
shot 2 56 30
shot 3 0 104
shot 4 0 64
shot 6 0 36
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/tierra.mp4"
