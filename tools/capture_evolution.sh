#!/usr/bin/env bash
# Reproducible Saturn flyby and selected experiments on the Linux Vulkan backend.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${1:-build/capture}"
out=build/evolution
mkdir -p "$out"
: > "$out/clips.txt"
clip(){
    local scene="$1" label="$2" duration="$3"
    shift 3
    tools/capture_sequence.sh --render "$engine/render" --shaders "$engine/spv" \
        --scene "$scene" --width 360 --height 640 --duration "$duration" --dt 0.05 \
        --out "$out/$label.mp4" "$@"
    printf "file '%s.mp4'\n" "$label" >> "$out/clips.txt"
}
tour=()
for i in {1..5}; do tour+=(--gesture 10 0 0); done
clip 1 saturn 3 "${tour[@]}" --gesture 6 0 0
clip 1 ring 3 "${tour[@]}" --gesture 10 .72 0 --gesture 6 0 0
clip 11 rain 8 --gesture 6 0 0
clip 12 shield 4 --gesture 6 0 0
clip 13 collapse 9 --gesture 8 .6 0
clip 14 transfer 5
clip 15 inspiral 12
clip 16 pulsar 3
clip 17 triple 4
clip 18 nova 7 --gesture 8 .63 0
clip 19 giant 6 --gesture 8 1.06 0 --gesture 6 0 0
clip 20 dwarf 6 --gesture 8 1.06 0 --gesture 6 0 0
ffmpeg -loglevel error -y -f concat -safe 0 -i "$out/clips.txt" -c copy -movflags +faststart "$out/evolution.mp4"
ffmpeg -loglevel error -i "$out/evolution.mp4" -f null -
