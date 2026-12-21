#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/tests
flags=(-O2 -std=c++20 -Wall -Wextra -Werror -Inative)
for unit in physics catalog world; do
    "${CXX:-g++}" "${flags[@]}" -c "native/$unit.cpp" -o "build/tests/$unit.o"
done
core=(build/tests/{physics,catalog,world}.o)
compile() {
    suite=$1
    shift
    "${CXX:-g++}" "${flags[@]}" "tests/$suite.cpp" "$@" -lz -o "build/tests/$suite"
    "build/tests/$suite"
}
compile physics build/tests/physics.o
compile catalog build/tests/catalog.o
compile rotation build/tests/catalog.o
compile airfields
compile civic
compile civic_arch
compile cardstock
compile transit
compile camera "${core[@]}"
compile illumination "${core[@]}"
compile aggregate build/tests/physics.o
compile binaries
compile evolution "${core[@]}"
compile entry
compile gas_world "${core[@]}"
compile frontier
compile landscape
compile destinations "${core[@]}"
compile coast "${core[@]}"
compile journey "${core[@]}"
compile face25
compile body25
compile rig25
compile studio25
compile ellen25
compile wardrobe26
compile lowpoly27
compile paper "${core[@]}"
compile papertown "${core[@]}"
