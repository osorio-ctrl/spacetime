#!/usr/bin/env bash
# Linux, Python 3, Vulkan and FFmpeg with libx264. Run tools/build_capture.sh first.
# Example: tools/capture_sequence.sh --scene 0 --duration 9 --out build/marea.mp4
set -euo pipefail
cd "$(dirname "$0")/.."
render=build/capture/render
assets=app/src/main/assets
shaders=build/capture/spv
output=build/sequence.mp4
sequence=
scene=0
width=540
height=960
duration=9
dt=0.05
stride=1
warmup=0
extra=()
usage() {
    cat <<'USAGE'
tools/capture_sequence.sh [--out VIDEO.mp4] [--sequence PNG_DIR]
  [--render FILE] [--assets DIR] [--shaders DIR]
  [--scene N] [--width PX] [--height PX] [--duration SECONDS]
  [--dt STEP] [--stride N] [--warmup N] [--quality N] [--particles N]
  [--scale FACTOR] [--gesture TYPE X Y ...]
Paths are relative to the repository root. Default: 540x960, 9 s, dt=0.05.
The PNGs are kept in VIDEO.frames by default. No interpolation or overlays.
USAGE
}
while (($#)); do
    case "$1" in
        --help|-h) usage; exit ;;
        --gesture)
            (($# >= 4)) || { usage >&2; exit 2; }
            extra+=("$1" "$2" "$3" "$4")
            shift 4 ;;
        --quality|--particles|--scale)
            (($# >= 2)) || { usage >&2; exit 2; }
            extra+=("$1" "$2")
            shift 2 ;;
        --scene|--width|--height|--duration|--dt|--stride|--warmup|--assets|--shaders|--render|--out|--sequence)
            (($# >= 2)) || { usage >&2; exit 2; }
            key=${1#--}
            if [[ $key == out ]]; then output=$2; else printf -v "$key" '%s' "$2"; fi
            shift 2 ;;
        *) usage >&2; exit 2 ;;
    esac
done
[[ -x $render ]] || { echo "Missing $render. Build with tools/build_capture.sh first." >&2; exit 2; }
[[ -n $sequence ]] || sequence="${output%.mp4}.frames"
# Retain the simulated cadence exactly, rounding duration up to a complete
# output frame. The engine clamps dt to 0.1 s, so reject larger steps.
read -r frames count fps < <(python3 - "$duration" "$dt" "$stride" "$width" "$height" <<'PY'
import math, sys
from fractions import Fraction
duration, dt = (Fraction(x) for x in sys.argv[1:3])
stride, width, height = map(int, sys.argv[3:])
if duration <= 0 or not 0 < dt <= Fraction(1, 10) or stride < 1:
    raise SystemExit("Require duration > 0, 0 < dt <= 0.1 and stride >= 1")
if width % 2 or height % 2:
    raise SystemExit("H.264 yuv420p requires even dimensions")
frames = math.ceil(duration / dt)
print(frames, (frames + stride - 1) // stride, 1 / (dt * stride))
PY
)
mkdir -p "$(dirname "$output")" "$sequence"
"$render" --assets "$assets" --shaders "$shaders" --scene "$scene" \
    --width "$width" --height "$height" --frames "$frames" --dt "$dt" \
    --warmup "$warmup" --stride "$stride" --sequence "$sequence" --out - "${extra[@]}"
ffmpeg -hide_banner -loglevel error -nostdin -y -framerate "$fps" -start_number 0 \
    -i "$sequence/%06d.png" -frames:v "$count" -an -c:v libx264 -preset medium \
    -crf 17 -pix_fmt yuv420p -movflags +faststart "$output"
printf 'MP4 %s (%s frames, %s fps)\n' "$output" "$count" "$fps"
