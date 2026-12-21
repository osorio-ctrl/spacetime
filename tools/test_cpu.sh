#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/tests
compile() {
    suite=$1
    shift
    "${CXX:-g++}" -O2 -std=c++20 -Wall -Wextra -Werror -Inative "tests/$suite.cpp" "$@" -lz -o "build/tests/$suite"
    "build/tests/$suite"
}
compile physics native/physics.cpp
compile catalog native/catalog.cpp
compile rotation native/catalog.cpp
compile airfields
compile civic
compile civic_arch
compile transit
compile camera native/{physics,catalog,world}.cpp
compile illumination native/{physics,catalog,world}.cpp
compile aggregate native/physics.cpp
compile binaries
compile evolution native/{physics,catalog,world}.cpp
compile entry
compile gas_world native/{physics,catalog,world}.cpp
compile frontier
compile landscape
compile destinations native/{physics,catalog,world}.cpp
