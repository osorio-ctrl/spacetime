#!/usr/bin/env bash
# Native Vulkan captures. Select an outfit, inspect it and walk in wind.
set -euo pipefail
cd "$(dirname "$0")/.."
d=${1:-build/v26}
out=${2:-$d/wardrobe}
mkdir -p "$out"
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
"$d/render" --shaders "$d/spv" --width 540 --height 832 --dt .04166667 --warmup 2 \
    --gesture 34 1 2 --gesture 34 4 0 --gesture 34 9 0 \
    --at 1 34 9 1 --at 2 34 9 2 --at 3 34 9 3 --at 4 34 9 4 --at 5 34 9 5 \
    --frames 6 --sequence "$out/still"
: > "$out/playlist.txt"
for i in 0 1 2 3 4; do
    "$d/render" --shaders "$d/spv" --width 456 --height 720 --dt .04166667 --warmup 3 \
        --gesture 34 1 2 --gesture 34 4 0 --gesture 34 9 "$i" \
        --at 12 34 4 2 --at 14 34 5 1 --at 52 34 4 3 --at 75 34 5 2 \
        --frames 108 --sequence "$out/$i"
    ffmpeg -loglevel error -y -framerate 24 -i "$out/$i/%06d.png" -frames:v 108 \
        -c:v libx264 -pix_fmt yuv420p -crf 16 -preset fast -threads 3 "$out/$i.mp4"
    echo "file '$i.mp4'" >> "$out/playlist.txt"
done
"$d/render" --shaders "$d/spv" --width 456 --height 720 --dt .04166667 --warmup 2 \
    --gesture 34 1 2 --gesture 34 9 2 --gesture 34 4 1 --orbit -6.283185 .0 0 \
    --frames 144 --sequence "$out/rotate"
ffmpeg -loglevel error -y -framerate 24 -i "$out/rotate/%06d.png" -frames:v 144 \
    -c:v libx264 -pix_fmt yuv420p -crf 16 -preset fast -threads 3 "$out/rotate.mp4"
echo "file 'rotate.mp4'" >> "$out/playlist.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$out/playlist.txt" -c copy -movflags +faststart "$out/vestuario.mp4"
