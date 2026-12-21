#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
build=${1:-build/days}
modules=${2:-$build/spv}
mkdir -p "$build/metrics"
measure(){
    local name="$1"
    shift
    "$build/render" --shaders "$modules" --width 360 --height 640 --quality 2 \
        "$@" --dt .05 --warmup 10 --frames 24 --out "$build/metrics/$name.png"
}
{
    for n in 6 7 8 9 10; do measure "sky$n" --gesture 29 "$n" 4; done
    measure ciudad --gesture 30 5 0 --gesture 30 -1 0 --gesture 31 1 0 --advance 420
    measure tierra --gesture 15 4 0 --gesture 31 1 0
    measure luna --gesture 31 2 0 --gesture 31 1 0
} | tee "$build/metrics/timings.txt"
