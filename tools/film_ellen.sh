#!/usr/bin/env bash
# Inspect the native GLB mesh at rest and driven by the studio's motion controller.
set -euo pipefail
cd "$(dirname "$0")/.."
d=${1:-build/v25}
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
clip(){
    local name=$1 count=$2
    shift 2
    "$d/render" --shaders "${ST_SHADERS:-$d/spv}" --gesture 34 1 2 --gesture 34 4 0 \
        --dt .041666667 --quality 2 --warmup 2 --width 504 --height 736 --frames "$count" \
        --sequence "$d/$name" "$@"
    ffmpeg -loglevel error -y -framerate 24 -i "$d/$name/%06d.png" -frames:v "$count" \
        -c:v libx264 -pix_fmt yuv420p -crf 16 -preset fast -threads 3 "$d/$name.mp4"
}
clip v2-face 104 --gesture 1 .735 .086 --orbit -1.57 0 0
clip v2-suit 92 --gesture 34 7 1 --orbit -3.0 .035 0
clip v2-poses 184 --gesture 34 7 1 --at 0 34 4 1 --at 32 34 4 2 \
    --at 84 34 5 1 --at 100 34 4 3 --at 149 34 4 1 --at 150 34 7 0
printf "file 'v2-face.mp4'\nfile 'v2-suit.mp4'\nfile 'v2-poses.mp4'\n" > "$d/ellen.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$d/ellen.txt" -c copy -movflags +faststart "$d/ellen.mp4"
