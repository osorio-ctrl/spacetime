#!/usr/bin/env bash
# A scripted route using the native camera, not baked into the app.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build/city}
modules=${2:-$build/spv}
export LP_NUM_THREADS=${LP_NUM_THREADS:-3}
out="$build/route"
mkdir -p "$out"
: > "$out/list.txt"
clip(){
    local seq="$out/$1"
    mkdir -p "$seq"
    local actions=(--gesture 30 "$2" 0)
    if [[ $3 != start ]]; then actions+=(--gesture 30 "$3" 0); fi
    "$build/render" --shaders "$modules" --width 640 --height 400 --quality 2 \
        --dt .05555555556 --warmup 4 "${actions[@]}" --orbit "$4" "$5" "$6" \
        --frames 36 --sequence "$seq"
    ffmpeg -loglevel error -y -framerate 18 -i "$seq/%06d.png" -frames:v 36 \
        -c:v libx264 -pix_fmt yuv420p -preset fast -crf 16 "$seq.mp4"
    echo "file '$1.mp4'" >> "$out/list.txt"
}
clip manzana 100008 start .28 .06 .08
clip fachada 100007 -1 .18 .09 .13
clip alaska 100001 start .41 .13 .18
clip calle 100002 start -.34 .10 .19
clip avenida 100003 start -.23 .06 .09
clip mina 100004 start .21 .17 .21
clip torre 100005 start -.44 -.08 .21
clip castillo 100006 start .32 .11 .18
clip flatiron 200001 start -.38 .14 .12
clip madison 200001 -1 .12 -.16 .68
clip distrito 200002 start .33 .09 .08
clip montgomery 200002 -1 -.27 -.12 .33
clip plaza 200003 start -.31 .13 .27
clip centro 5 start .42 .12 .18
clip obras 5 -1 .89 -.31 .40
clip baldosas 5 -5 .62 .02 .19
clip dunas 3083 -6 -.74 .057 .54
clip bosque 2045 -6 .74 .16 .29
ffmpeg -loglevel error -y -f concat -safe 1 -i "$out/list.txt" -c copy -movflags +faststart "$build/ciudades.mp4"
