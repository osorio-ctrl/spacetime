#!/usr/bin/env bash
# Rotate the camera only. The two meshes are static.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=build/v27
export LP_NUM_THREADS=${LP_NUM_THREADS:-4}
for i in 3 4;do
    for frame in 0 1;do
        if ((frame));then dims=(640 1120); yaw=.16; pitch=.04; target=body
        else dims=(520 520); yaw=.735; pitch=.086; target=head; fi
        "$d/render" --shaders "$d/spv" --width "${dims[0]}" --height "${dims[1]}" \
          --gesture 34 1 "$i" --gesture 34 7 "$frame" --gesture 1 "$yaw" "$pitch" \
          --warmup 1 --orbit -6.283185 0 0 --frames 12 --sequence "$d/$target$i"
    done
    "$d/render" --shaders "$d/spv" --width 640 --height 1120 --gesture 34 1 "$i" \
        --gesture 34 6 1 --warmup 1 --frames 2 --out "$d/malla$i.png"
done
