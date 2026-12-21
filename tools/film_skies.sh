#!/usr/bin/env bash
# Each shot uses the camera gestures and the normal SPIR-V render path.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/skies}
modules=${2:-$build/spv}
export LP_NUM_THREADS=${LP_NUM_THREADS:-2}
out="$build/tour"
mkdir -p "$out"
: > "$out/list.txt"
clip(){
    local seq="$out/$1"
    mkdir -p "$seq"
    "$build/render" --shaders "$modules" --width 576 --height 360 --quality 2 \
        --dt .05555555556 --warmup 3 --gesture 29 "$2" "$3" --gesture 8 1.18 0 \
        --orbit "$4" "$5" "$6" --frames "$7" --sequence "$seq"
    ffmpeg -loglevel error -y -framerate 18 -i "$seq/%06d.png" -frames:v "$7" \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 16 "$seq.mp4"
    echo "file '$1.mp4'" >> "$out/list.txt"
}
clip azul 1 4 .21 -.13 .14 54
clip violeta 2 4 -.17 .04 .03 54
clip oro 3 4 -.29 .12 .07 54
clip frente 4 4 .32 -.05 .11 54
clip cumulos 5 4 -.24 .07 .04 54
clip marte 3 5 -.25 .16 .05 36
clip venus 3 3 .23 .18 .11 36
clip jupiter 4 6 .23 .13 .03 36
clip exoplaneta 5 -1 .27 .18 .04 36
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/viaje.mp4"
