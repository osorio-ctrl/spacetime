#!/usr/bin/env bash
# Three runs of the same engine. Synthetic input uses the Android gesture codes.
set -euo pipefail
cd "$(dirname "$0")/.."
engine=${1:-build/capture}
out=build/gas
mkdir -p "$out"
shot() {
    local scene="$1" label="$2" length="$3"
    shift 3
    tools/capture_sequence.sh --render "$engine/render" --shaders "$engine/spv" \
        --scene "$scene" --width 360 --height 640 --duration "$length" --dt .05 \
        --out "$out/$label.mp4" "$@"
}
shot 21 entry 10
shot 21 close 9 --gesture 3 .39 0 --gesture 6 0 0 --gesture 8 -.30 0
tour=()
for i in {1..7}; do tour+=(--gesture 10 0 0); done
shot 1 neptune 8 "${tour[@]}" --gesture 10 -.6 0 --gesture 6 0 0
printf "file 'entry.mp4'\nfile 'close.mp4'\nfile 'neptune.mp4'\n" > "$out/entry-clips.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$out/entry-clips.txt" -c copy -movflags +faststart "$out/gas.mp4"
ffmpeg -loglevel error -i "$out/gas.mp4" -f null -
