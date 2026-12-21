#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
build=${1:-build/skies}
modules=${2:-$build/spv}
mkdir -p "$build/metrics"
for q in 0 2; do
    for profile in 1 2 3 4 5; do
        "$build/render" --shaders "$modules" --gesture 29 "$profile" 4 --width 360 --height 640 \
            --quality "$q" --warmup 10 --frames 24 --dt .05 --out "$build/metrics/$q-$profile.png"
    done
done | tee "$build/metrics/timings.txt"
