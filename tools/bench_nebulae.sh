#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
build=${1:-build/neb}
modules=${2:-$build/spv}
mkdir -p "$build/metrics"
for id in 1 2 3 4 5; do
    "$build/render" --shaders "$modules" --gesture 28 "$id" 0 --width 360 --height 640 \
        --quality 2 --warmup 10 --frames 24 --dt .05 --out "$build/metrics/$id.png"
done | tee "$build/metrics/timings.txt"
