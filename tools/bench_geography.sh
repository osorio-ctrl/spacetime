#!/usr/bin/env bash
# Offscreen native renderer. Timings include host readback, excluding PNG encoding.
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
current=${1:-build/earth}
out=${2:-build/geo-metrics}
base=${3:-}
mkdir -p "$out"
measure() {
    local build=$1 name=$2
    shift 2
    "$build/render" --shaders "$build/spv" --width 360 --height 640 --quality 2 \
        --warmup 10 --frames 24 --dt .05 --out "$out/$name.png" "$@"
}
{
    for scene in 1 2; do
        if [[ -n $base ]]; then
            measure "$base" "previous-$scene" --assets "$base/assets" --scene "$scene"
        fi
        measure "$current" "current-$scene" --scene "$scene"
    done
    for region in 1 2 3 5 6 10 11 12; do
        measure "$current" "land-$region" --gesture 27 "$region" 0
    done
    for scale in 1 2 3 4 5; do
        measure "$current" "sky-$scale" --gesture 23 "$scale" 0
    done
} | tee "$out/vulkan.log"
