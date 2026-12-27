#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mkdir -p "$root/build"
objects=()
for src in "$root"/src/*.cpp; do
  unit="$(basename "$src" .cpp)"
  obj="$root/build/$unit.o"
  "${CXX:-g++}" -std=c++17 -Wall -Wextra -Wpedantic -O2 -I"$root/include" -c "$src" -o "$obj"
  objects+=("$obj")
done
rm -f "$root/build/libgraph.a"
ar rcs "$root/build/libgraph.a" "${objects[@]}"
echo "Built build/libgraph.a"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Wpedantic -O2 -I"$root/include" \
  "$root/app/main.cpp" "$root/build/libgraph.a" -o "$root/build/graph-cli"
echo "Built build/graph-cli"
