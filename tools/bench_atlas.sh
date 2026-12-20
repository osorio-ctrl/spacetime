#!/usr/bin/env bash
# Same gesture, time step, warm-up, resolution, particles and quality per build.
# Supply two built Linux capture directories. Paths to assets default to this checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
base=${1:?specify previous capture build}
now=${2:-build/atlas}
out=${3:-build/performance-atlas}
mkdir -p "$out"
run() {
    local build=$1 label=$2 name=$3
    shift 3
    "$build/render" --shaders "$build/spv" --width 360 --height 640 --quality 2 \
        --warmup 25 --frames 36 --dt .05 --out "$out/$label-$name.png" "$@"
}
{
    for pass in 1 2 3; do
        for scene in 0 1; do
            if [[ $pass == 2 ]]; then order="current base"; else order="base current"; fi
            for label in $order; do
                if [[ $label == base ]]; then build=$base; else build=$now; fi
                run "$build" "$label-$pass" "$scene" --scene "$scene" --gesture 10 0 0
            done
        done
    done
    run "$now" current modis --gesture 26 0 0
    run "$now" current storm --gesture 21 0 0
    run "$now" current frontier --gesture 17 1 0
    run "$now" current horizon --gesture 15 4 0 --gesture 25 0 0
} | tee "$out/vulkan.log"
