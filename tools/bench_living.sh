#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
build=${1:-build/living}
modules=${2:-$build/spv}
mkdir -p "$build/metrics"
measure(){
    local name="$1"
    shift
    "$build/render" --shaders "$modules" --width 360 --height 640 --quality 2 \
        "$@" --dt .05 --warmup 10 --frames 24 --out "$build/metrics/$name.png"
}
{
    measure descenso --gesture 30 5 0 --gesture 30 -14 0 --advance 66
    for n in 1 7 8 9 10; do measure "visita$n" --gesture 30 5 0 --gesture 30 "-$n" 0; done
    measure pista --gesture 30 300689 0 --gesture 30 -13 0
    for w in 1 2 3 4; do
        measure "clima$w" --gesture 30 5 0 --gesture 30 -1 0 --gesture 32 "$w" 0 --advance 33
    done
} | tee "$build/metrics/timings.txt"
