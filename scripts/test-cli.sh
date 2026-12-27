#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
run="$root/scripts/run.sh"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# Discovery is part of the contract. Test every advertised command.
bash "$run" --list > "$tmp/list"
sort "$tmp/list" > "$tmp/commands"
for f in "$root"/examples/*.in; do
  basename "$f" .in
done | sort > "$tmp/inputs"
for f in "$root"/examples/*.out; do
  basename "$f" .out
done | sort > "$tmp/outputs"
diff -u "$tmp/commands" "$tmp/inputs"
diff -u "$tmp/commands" "$tmp/outputs"
if [[ "$(sort -u "$tmp/list" | wc -l | tr -d ' ')" != "$(wc -l < "$tmp/list" | tr -d ' ')" ]]; then
  echo "Duplicate command names" >&2
  exit 1
fi

count=0
while IFS= read -r name; do
  bash "$run" --help "$name" > "$tmp/help"
  grep -q '^Input:' "$tmp/help"
  grep -q '^Output:' "$tmp/help"
  bash "$run" "$name" --help > "$tmp/help2"
  diff -u "$tmp/help" "$tmp/help2"
  bash "$run" "$name" < "$root/examples/$name.in" > "$tmp/actual" 2> "$tmp/stderr"
  test ! -s "$tmp/stderr"
  diff -u "$root/examples/$name.out" "$tmp/actual"
  count=$((count+1))
done < "$tmp/list"

positive=0
check() {
  local input="$1" expected="$2"
  shift 2
  printf '%s' "$input" | bash "$run" "$@" > "$tmp/actual" 2> "$tmp/stderr"
  test ! -s "$tmp/stderr"
  printf '%s' "$expected" > "$tmp/expected"
  diff -u "$tmp/expected" "$tmp/actual"
  positive=$((positive+1))
}
check $'2 1 2\n1 2 5\n' $'INF 0\n' dijkstra --directed
check $'2 1 2\n1 2 5\n' $'5 0\n' dijkstra --undirected
check $'3 2\n2 1\n3 2\n' $'YES\n3 3 2 1\n2 1 0\n' hierholzer --directed
check $'3 3\n1 2\n2 3\n3 1\n' $'NO\n' topological-sort
check $'3 3\n1 2\n2 3\n3 1\n' $'NO\n' bipartite
check $'3 1\n1 2\n' $'NO\n' minimum-edge-cover
check $'3 2\n1 2\n2 3\n' $'NO\n' strong-orientation
check $'4 2\n1 2 1\n3 4 1\n' $'NO\n' chinese-postman
check $'5 10\n1 2\n1 3\n1 4\n1 5\n2 3\n2 4\n2 5\n3 4\n3 5\n4 5\n' $'NO\n' dmp
check $'3 2 1\n2 3 -3\n3 2 1\n' $'0 INF INF\n' bellman-ford
check $'2 2 1\n1 2 -3\n2 1 1\n' $'NEGATIVE_CYCLE\n' bellman-ford
for name in floyd-warshall johnson repeated-squaring; do
  check $'2 2\n1 2 -3\n2 1 1\n' $'NEGATIVE_CYCLE\n' "$name"
done
check $'0 0\n' $'0\n' connected-components
check $'0 0\n' $'YES\n0\n0\n' hierholzer
check $'0 0 1\n' $'0\n0\n' christofides

errors=0
reject() {
  local input="$1"
  shift
  set +e
  printf '%s' "$input" | bash "$run" "$@" > "$tmp/actual" 2> "$tmp/stderr"
  local rc=$?
  set -e
  if [[ "$rc" != 2 || -s "$tmp/actual" ]] || ! grep -q '^ERROR:' "$tmp/stderr"; then
    echo "Expected input error (status 2, empty stdout): $*" >&2
    cat "$tmp/actual" "$tmp/stderr" >&2
    exit 1
  fi
  errors=$((errors+1))
}
reject '' unknown-graph-algorithm
reject '' --list extra
reject $'3 1 1\n1 2\n' dijkstra
reject $'3 1 1\n1 4 7\n' dijkstra
reject $'3x 0 1\n' dijkstra
reject $'3 -1 1\n' dijkstra
reject $'3 1 1\n1 2 9223372036854775808\n' dijkstra
reject $'3 1 0\n1 2 1\n' dijkstra
reject $'3 1 1\n1 2 -1\n' dijkstra
reject $'3 0 1\ntrailing\n' dijkstra
reject $'3 0\n' prim --directed
reject $'3 0\n' tarjan --undirected
reject $'3 3 1\n1 2 1\n2 3 1\n3 1 1\n' dag-shortest-paths
reject $'3 3\n1 2\n2 3\n3 1\n' hopcroft-karp
reject $'2 1 1 2\n1 2 -1\n' edmonds-karp
reject $'2 0 1 1\n' ford-fulkerson
reject $'3 3\n1 2 1\n2 3 2\n1 3 3\n' weighted-matching-dp
reject $'22 0\n' weighted-matching-dp
reject $'3 3 1\n1 2 1\n2 3 2\n1 3 4\n' christofides
reject $'3 2\ncounts\ncomplement 9\n' graph-pair
reject $'3 2\nfind 1\nfind 4\n' dsu
reject $'2 2\n1 2\n1 2\n' misra-gries
reject $'2 1\n1 1\n' minimum-edge-cover
reject $'3 2 1\n1 2 9223372036854775806\n2 3 5\n' dijkstra
# Verify 22 odd vertices in the 22-vertex star.
{
  printf '22 21\n'
  for ((v=2;v<=22;v++)); do printf '1 %s 1\n' "$v"; done
} > "$tmp/star"
reject "$(cat "$tmp/star")" chinese-postman

# No dependence on the working directory.
(
  cd "$tmp"
  bash "$run" dijkstra < "$root/examples/dijkstra.in" > "$tmp/actual"
)
diff -u "$root/examples/dijkstra.out" "$tmp/actual"

echo "CLI tests passed: $count commands, $positive extra outcomes, $errors rejected inputs"
