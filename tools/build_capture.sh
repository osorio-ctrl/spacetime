#!/usr/bin/env bash
# Linux dependencies: C++20, Vulkan 1.1 loader + ICD, glslangValidator, zlib.
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:-build/capture}"
mkdir -p "$out/spv"
for file in shaders/*.{vert,frag,comp}; do
    glslangValidator -V "$file" -o "$out/spv/${file##*/}.spv"
done
"${CXX:-g++}" -std=c++20 -O2 -Inative tests/render.cpp native/{renderer,world,catalog,physics}.cpp -o "$out/render" -lvulkan -lz -pthread
echo "$out/render --shaders $out/spv --scene 0 --out capture.png"
