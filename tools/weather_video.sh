#!/usr/bin/env bash
# Render the Vulkan views offline. Encoding cadence is independent of device FPS.
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:-build/atlas}
mkdir -p "$out/weather" docs/capturas/atlas
args=()
for n in 1 2 3 4; do
    args+=(--gesture 21 0 0)
    "$out/render" --shaders "$out/spv" "${args[@]}" --width 360 --height 640 --quality 2 \
        --warmup 2 --frames 48 --dt .0833333333 --sequence "$out/weather/$n"
done
for n in 1 2 3 4; do
    for file in "$out/weather/$n"/0000{00..47}.png; do
        printf "file '%s'\nduration 0.0833333333\n" "$(realpath "$file")"
    done
done > "$out/weather/list.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$out/weather/list.txt" -r 12 -c:v libx264 -threads 2 \
    -crf 17 -pix_fmt yuv420p -movflags +faststart docs/capturas/atlas/clima.mp4
