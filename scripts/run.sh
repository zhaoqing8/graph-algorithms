#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exe="$root/build/graph-cli"
rebuild=false
if [[ ! -x "$exe" ]]; then
  rebuild=true
else
  if [[ "$root/scripts/build.sh" -nt "$exe" ]]; then rebuild=true; fi
  for f in "$root"/src/*.cpp "$root"/include/graph/*.hpp "$root"/app/*.cpp; do
    if [[ "$f" -nt "$exe" ]]; then rebuild=true; break; fi
  done
fi
if [[ "$rebuild" == true ]]; then
  bash "$root/scripts/build.sh" >&2
fi
exec "$exe" "$@"
