#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
build=${1:-build/city}
modules=${2:-$build/spv}
mkdir -p "$build/metrics"
measure(){
    local name="$1" id="$2"
    shift 2
    "$build/render" --shaders "$modules" --width 360 --height 640 --quality 2 \
        --gesture 30 "$id" 0 "$@" --dt .05 --warmup 10 --frames 24 --out "$build/metrics/$name.png"
}
{
    measure manzana 100008
    measure fachada 100007 --gesture 30 -1 0
    measure alaska 100001
    measure avenida 100003
    measure torre 100005
    measure flatiron 200001
    measure montgomery 200002 --gesture 30 -1 0
    measure centro 5
    measure obras 5 --gesture 30 -1 0
    measure baldosas 5 --gesture 30 -5 0
    measure bosque 2045 --gesture 30 -6 0
} | tee "$build/metrics/timings.txt"
