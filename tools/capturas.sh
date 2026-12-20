#!/usr/bin/env bash
# Run from Linux with a Vulkan ICD. Both scripts use the same World and Renderer as Android.
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:-build/screens}"
mkdir -p "$out" build/capture
tools/build_capture.sh
unzip -qo dist/Spacetime.apk 'assets/*' -d build/capture/
capture_scene() {
    local name="$1" mode="$2" frames="$3"
    shift 3
    build/capture/render --shaders build/capture/assets --assets build/capture/assets \
        --scene "$mode" --frames "$frames" --warmup 0 --dt 0.05 --width 540 --height 960 \
        --out "$out/$name.png" "$@"
}
capture_scene encuentro 0 4
capture_scene marea 0 132
capture_scene sistema 1 4
capture_scene tierra 1 45 --gesture 10 0 0
capture_scene luna 1 45 --gesture 10 0 0 --gesture 10 0 0 --gesture 6 0 0
capture_scene via-lactea 2 4
capture_scene sagitario 2 66 --gesture 10 0 0
capture_scene andromeda 2 36 --gesture 10 0 0 --gesture 10 0 0 --gesture 10 0 0 --gesture 10 0 0 --gesture 6 0 0
