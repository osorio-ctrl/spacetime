#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
build=${1:-build/cosmos}
modules=${2:-$build/spv}
mkdir -p "$build/metrics"
for id in 15 6 7 8 9 10 11 12 13 14 sky1 sky4 sky5; do
    mode=28
    if [[ $id = sky* ]]; then mode=23; fi
    "$build/render" --shaders "$modules" --gesture "$mode" "${id#sky}" 0 --width 360 --height 640 \
        --quality 2 --warmup 10 --frames 24 --dt .05 --out "$build/metrics/$id.png"
done | tee "$build/metrics/timings.txt"
