#!/usr/bin/env bash
# Read back the same Vulkan pipelines used by the app, at fixed simulation times.
set -euo pipefail
cd "$(dirname "$0")/.."
d=${1:-build/v25}
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
render=("$d/render" --shaders "${2:-$d/spv}" --quality 2 --dt .041666667 --warmup 2 --gesture 34 0 0)
for sex in 0 1; do
    events=()
    for i in {0..21}; do events+=(--at "$((2*i))" 34 3 "$i"); done
    "${render[@]}" --gesture 34 1 "$sex" "${events[@]}" --width 270 --height 480 \
        --frames 44 --sequence "$d/looks$sex"
    montage "$d/looks$sex"/0000[0-3][13579].png "$d/looks$sex"/00004[13].png \
        -tile 11x2 -geometry 135x240+1+1 -background '#17212e' "$d/looks$sex.jpg"
done
clip(){
    local name=$1 count=$2
    shift 2
    "${render[@]}" --width 432 --height 660 --frames "$count" --sequence "$d/$name" "$@"
    ffmpeg -loglevel error -y -framerate 24 -i "$d/$name/%06d.png" -frames:v "$count" \
        -c:v libx264 -pix_fmt yuv420p -crf 16 -preset fast -threads 3 "$d/$name.mp4"
}
clip portrait 88 --gesture 1 .735 .086 --orbit -1.57 0 0
clip studio 304 --at 0 34 6 1 --at 24 34 6 0 --at 25 34 7 2 \
    --at 54 34 4 2 --at 78 34 5 1 --at 108 34 3 11 --at 109 34 5 2 \
    --at 160 34 1 1 --at 161 34 5 0 --at 164 34 4 3 --at 208 34 6 2 \
    --at 252 34 6 0 --at 253 34 4 1 --at 254 34 7 0
printf "file 'portrait.mp4'\nfile 'studio.mp4'\n" > "$d/actors.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$d/actors.txt" -c copy -movflags +faststart "$d/personajes.mp4"
