#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
bash "$root/scripts/build.sh"
for test in "$root"/tests/test_*.cpp; do
  name="$(basename "$test" .cpp)"
  "${CXX:-g++}" -std=c++17 -Wall -Wextra -Wpedantic -O2 -I"$root/include" \
    "$test" "$root/build/libgraph.a" -o "$root/build/$name"
  "$root/build/$name"
done
bash "$root/scripts/test-cli.sh"
